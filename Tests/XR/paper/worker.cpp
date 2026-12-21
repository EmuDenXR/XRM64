#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "m64p_frontend.h"
#include "m64p_config.h"
#include "m64p_debugger.h"
#include "m64p_plugin.h"
#include "m64p_common.h"
#include "../sm64/eye_bridge.hpp"
#include "RMGXRPaperRoomCamera.h"
#include "RMGXRCameraModes.h"
#include <filesystem>
#include <fstream>
#include <vector>
#include <cstring>
#include <cstdlib>
#include <cstdio>

namespace fs = std::filesystem;
static BUTTONS buttons{};
extern "C" {
EXPORT m64p_error PluginGetVersion(m64p_plugin_type* type,int* version,int* api,const char** name,int* caps) {
    if(type)*type=M64PLUGIN_INPUT;
    if(version)*version=0x10000;
    if(api)*api=0x20101;
    if(name)*name="Paper Mario scripted controller";
    if(caps)*caps=0;
    return M64ERR_SUCCESS;
}
EXPORT void InitiateControllers(CONTROL_INFO info) {
    for(int i=0;i<4;++i) info.Controls[i]={i==0,0,PLUGIN_NONE,CONT_TYPE_STANDARD};
}
EXPORT void GetKeys(int index,BUTTONS* out){out->Value=index==0?buttons.Value:0;}
EXPORT void ControllerCommand(int,unsigned char*){}
EXPORT void ReadController(int,unsigned char*){}
EXPORT void SDL_KeyDown(int,int){}
EXPORT void SDL_KeyUp(int,int){}
EXPORT int RomOpen(){return 1;}
EXPORT void RomClosed(){}
}

static ptr_CoreDoCommand command;
static ptr_DebugMemGetPointer memory;
static RMGXRGetDirectEyeStats stats;
static int (*locked)(float*,float*);
static unsigned char* ram;
static int tick=-1;
static bool saving=false,complete=false,leftEarly=false;
static std::string seed;
static int area,mapId,entry,story,length;
static std::string mapName;
static FILE* trace;

[[noreturn]] static void fail(const char* message,int code=1){
    std::fprintf(stderr,"ERROR %s (%d)\n",message,code);
    std::exit(2);
}
static void check(m64p_error e,const char* op){if(e)fail(op,int(e));}
template<class T> static T symbol(HMODULE lib,const char* name){
    auto ptr=GetProcAddress(lib,name);
    if(!ptr)fail(name,GetLastError());
    return reinterpret_cast<T>(ptr);
}
static void logMessage(void*,int priority,const char* message){
    if(priority<=2 || std::strstr(message,"Hybrid") || std::strstr(message,"Paper Mario")) std::fprintf(stderr,"%s\n",message);
}
static void stateChange(void*,m64p_core_param param,int value){
    if(param==M64CORE_STATE_SAVECOMPLETE || param==M64CORE_STATE_LOADCOMPLETE){
        if(!value)fail("savestate");
        if(param==M64CORE_STATE_SAVECOMPLETE)complete=true;
    }
}


using namespace rmgxr::paper_dialogue;
using Room = rmgxr::paper_tabletop::RoomCamera;
constexpr auto status = Room::GameStatus;

#include "actor_scan.hpp"
#include <map>
#include <tuple>

// This test never writes the supplied ROM, existing saves or live player data.
// It starts a fresh file in a private working directory. All child runs restore
// that same disposable checkpoint before selecting their destination.
static paper::ActorScan actors;
struct Draw { float x,y,z; int shadow,hidden,eyes; };
static std::vector<Draw> draws;
extern "C" EXPORT void PaperDraw(const float* v,int shadow,int hidden,int eyes){
    if(draws.size()<8192)draws.push_back({v[0],v[1],v[2],shadow,hidden,eyes});
}
using Key = std::tuple<int,int,std::string,int,int,int>;
struct Count {unsigned first=0,last=0,frames=0,count=0;float x=0,y=0,z=0;};
static std::map<Key,Count> counts;
static unsigned observed=0,hiddenCount=0;
static void correlate(unsigned vi){
    for(const auto& d:draws){
        ++observed;
        hiddenCount+=d.hidden;
        const paper::ActorScan::Actor* hit=nullptr;
        float best=1e9f;
        for(const auto& a:actors.slots){
            if(!a.live)continue;
            if(d.shadow && !std::strcmp(a.reason,"disposed") && std::abs(d.y-a.pos[1])>40)continue;
            float dx=d.x-a.pos[0],dy=d.y-a.pos[1],dz=d.z-a.pos[2];
            const float r=d.shadow?1.f:22.f;
            if(std::abs(dx)>r || std::abs(dz)>r || (!d.shadow && std::abs(dy)>40)) continue;
            const float cost=dx*dx+dz*dz+(d.shadow?0:.1f*dy*dy)+(a.sprite||d.shadow?0:300.f);
            if(cost<best){best=cost;hit=&a;}
        }
        // Also record unmatched far below-map geometry and motion, including
        // NPCs that bob at y=-1000 rather than waiting at an exact position.
        const char* why=hit?hit->reason:"";
        if(!*why && d.y < -900 && d.y < Memory{ram,0x400000}.Float(PlayerStatus+0x2c)-400)why="deep";
        if(!d.hidden && !*why)continue;
        auto& c=counts[{hit?int(hit->slot):-1,hit?hit->id:-1,why,
                        d.shadow,d.hidden,d.eyes}];
        if(!c.count++){c.first=vi;c.x=d.x;c.y=d.y;c.z=d.z;}
        if(c.last!=vi)++c.frames;
        c.last=vi;
    }
}

static void saveActors(){
    auto csv=std::fopen("actors.csv","w");
    if(!csv)fail("actors.csv");
    actors.writeCsv(csv);
    std::fclose(csv);
    csv=std::fopen("draws.csv","w");
    if(!csv)fail("draws.csv");
    std::fputs("slot,id,reason,shadow,hidden,eyes,first,last,frames,draws,x,y,z\n",csv);
    for(const auto& [key,c]:counts){
        const auto& [slot,id,why,shadow,hidden,eyes]=key;
        std::fprintf(csv,"%d,%d,%s,%d,%d,%d,%u,%u,%u,%u,%.2f,%.2f,%.2f\n",slot,id,
                     why.c_str(),shadow,hidden,eyes,c.first,c.last,c.frames,c.count,c.x,c.y,c.z);
    }
    std::fclose(csv);
    std::fprintf(stderr,"Observed %u sprite/shadow calls, %u hidden\n",observed,hiddenCount);
}

static void putHalf(unsigned addr,int n){
    std::uint16_t v=std::uint16_t(n);
    std::memcpy(ram+((addr-0x80000000)^2),&v,2);
}
static void destination(){
    // pmret/papermario: EnterWorld, GameStatus, gLoadedFromFileSelect and
    // gCurrentSaveFile.globalBytes[0]. Run the game's normal map scripts.
    putHalf(status+0x86,area);
    putHalf(status+0x8c,mapId);
    putHalf(status+0x8e,entry);
    putHalf(0x800a0948,0);
    ram[0xdbd70^3]=std::uint8_t(story);
    if(std::getenv("PAPER_QA_PARTNER")){
        // Fixture for scripts which expect an existing Goombario NPC.
        ram[0x10f2a2^3]=1;
        ram[0x10f2ac^3]=1;
    }
}
static void snapshot(unsigned vi){
    auto bind=reinterpret_cast<PFNGLBINDFRAMEBUFFERPROC>(SDL_GL_GetProcAddress("glBindFramebuffer"));
    auto buf=reinterpret_cast<PFNGLBINDBUFFERPROC>(SDL_GL_GetProcAddress("glBindBuffer"));
    if(!bind || !buf || sm64::targets.width!=320 || sm64::targets.height!=240)fail("image target");
    GLint fb,pack,rows,len,skip;
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&fb);
    glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&pack);
    glGetIntegerv(GL_PACK_SKIP_ROWS,&rows);
    glGetIntegerv(GL_PACK_ROW_LENGTH,&len);
    glGetIntegerv(GL_PACK_SKIP_PIXELS,&skip);
    bind(GL_READ_FRAMEBUFFER,sm64::targets.framebuffer[0]);
    buf(GL_PIXEL_PACK_BUFFER,0);
    glPixelStorei(GL_PACK_SKIP_ROWS,0);glPixelStorei(GL_PACK_ROW_LENGTH,0);glPixelStorei(GL_PACK_SKIP_PIXELS,0);
    std::vector<unsigned char> p(320*240*4);
    glReadPixels(0,0,320,240,GL_RGBA,GL_UNSIGNED_BYTE,p.data());
    bind(GL_READ_FRAMEBUFFER,fb);buf(GL_PIXEL_PACK_BUFFER,pack);
    glPixelStorei(GL_PACK_SKIP_ROWS,rows);glPixelStorei(GL_PACK_ROW_LENGTH,len);glPixelStorei(GL_PACK_SKIP_PIXELS,skip);
    auto f=std::fopen(("eye-"+std::to_string(vi)+".rgba").c_str(),"wb");
    if(!f || std::fwrite(p.data(),1,p.size(),f)!=p.size())fail("image");
    std::fclose(f);
}

static void frame(unsigned vi){
    sm64::eyeSerial=vi+2;
    if(vi==0){
        int off=0;
        check(command(M64CMD_CORE_STATE_SET,M64CORE_SPEED_LIMITER,&off),"disable limiter");
        ram=static_cast<unsigned char*>(memory(M64P_DBG_PTR_RDRAM));
        if(!ram)fail("no RDRAM");
        if(!saving)check(command(M64CMD_STATE_LOAD,0,seed.data()),"load");
    }
    buttons.Value=0;
    if(sm64::eyeError)fail("GL targets");
    if(vi>(saving?4200u:unsigned(length+600)) || complete || tick>=length){
        command(M64CMD_STOP,0,nullptr);return;
    }
    Memory m{ram,0x400000};
    int mode=m.Half(CurrentGameMode),stage=m.Half(Room::TransitionStage);
    int a=m.Half(status+0x86),b=m.Half(status+0x8c),e=m.Half(status+0x8e);
    int delay=m.Half(Room::TransitionStage+2);
    static int last=-1;
    if(mode!=last || vi%60==0){
        std::fprintf(stderr,"vi=%u mode=%d stage=%d delay=%d dest=%d,%d,%d\n",vi,mode,stage,delay,a,b,e);
        last=mode;
    }
    if(saving){
        buttons.START_BUTTON=vi%70>=34 && vi%70<42;
        buttons.A_BUTTON=vi%18<6;
        if(tick<0 && mode==7 && stage==0 && delay>=2 && delay<=4 && a==0 && b==11 && e==0){
            tick=0;
            check(command(M64CMD_STATE_SAVE,1,seed.data()),"save");
        }
        return;
    }
    static bool requested=false;
    static int freeTicks=0,images=0;
    if(!requested && mode==7 && stage==0 && delay>0 && delay<=4 && a==0 && b==11 && e==0){
        destination();requested=true;
        std::fprintf(stderr,"Requested %s entry=%d story=%d health=%d/%d\n",mapName.c_str(),entry,story,
                     m.Byte(0x8010f292),m.Byte(0x8010f293));
    }
    if(!requested)return;
    // In the toy train an A/B press explicitly skips the whole trip.
    const bool advance=mapName!="omo_16";
    if(advance && mode==7 && stage==1)buttons.A_BUTTON=vi%18<6;
    std::string loaded;
    for(unsigned i=0;i<15 && m.Byte(0x800d91e0+i);++i)loaded+=char(m.Byte(0x800d91e0+i));
    // Several maps share collision geometry (e.g. dgb_00 loads arn_20_hit).
    // Require the target's own map record and loaded entry table if names differ.
    const auto table=0x800934f0+16u*area;
    const auto maps=m.Word(table+4);
    const auto rec=maps+32u*mapId;
    const auto settings=m.Word(rec+4);
    const auto name=m.Word(rec);
    bool exact=m.Contains(maps,32*(mapId+1)) && int(m.Word(table))>mapId &&
        m.Contains(settings,28) && m.Word(settings+20) && m.Word(settings+20)==m.Word(0x800a41e8+20) &&
        m.Word(settings+24)==m.Word(0x800a41e8+24) && m.Contains(name,mapName.size()+1);
    for(unsigned i=0;exact && i<=mapName.size();++i)exact=m.Byte(name+i)==unsigned(mapName[i]);
    if(mode==4 && tick<0 && vi%10==0)std::fprintf(stderr,"Loaded '%s' story=%d entry table=%d\n",loaded.c_str(),int(m.Byte(0x800dbd70)),int(exact));
    if(mode!=4 || area!=a || mapId!=b || entry!=e || (!exact && loaded!=mapName+"_hit")){
        draws.clear();
        if(tick>=0){
            leftEarly=true;
            std::fprintf(stderr,"Left target VI %u mode %d %s at tick %d\n",vi,mode,loaded.c_str(),tick);
            command(M64CMD_STOP,0,nullptr);
        }
        return;
    }
    if(tick<0){
        tick=0;
        std::fprintf(stderr,"Target %s confirmed via %s, geometry %s\n",mapName.c_str(),exact?"entry table":"hit name",loaded.c_str());
    }
    const bool script=(m.Word(PlayerStatus)&0x2000u)!=0;
    static int inward=1;
    if(!script){
        if(freeTicks==0)inward=m.Float(PlayerStatus+0x28)<=0?1:-1;
        if(freeTicks>=16 && freeTicks<62)buttons.X_AXIS=64*inward;
        if(freeTicks>=62 && freeTicks<98)buttons.X_AXIS=-64*inward;
        if(freeTicks>=98 && freeTicks<128)buttons.Y_AXIS=64;
        ++freeTicks;
    }else buttons.A_BUTTON=advance && tick%16<6;
    actors.sample(m,vi);
    correlate(vi);
    draws.clear();
    std::uint64_t serial=0,pairs=0,hud=0;
    stats(&serial,&pairs,&hud);
    float c[16]{},r[16]{};
    int ready=locked(c,r);
    unsigned left=0,right=0;
    std::uint64_t lh=0,rh=0;
    bool fresh=serial==vi+1 && pairs;
    const int wanted=length>420?8:3;
    if(fresh && images<wanted && tick>=12+images*(length-24)/(wanted-1)){
        if(!sm64::fingerprint(0,lh,left)||!sm64::fingerprint(1,rh,right))fail("fingerprints");
        snapshot(vi);++images;
    }
    std::fprintf(trace,"%u,%d,%d,%d,%d,%d,%llu,%d,%u,%u,%d,%d",vi,tick,script,freeTicks,ready,
                 int(fresh),pairs,int(m.Byte(0x800dbd70)),left,right,int(lh!=rh),int(buttons.X_AXIS));
    for(auto base:{PlayerStatus+0x28,Room::WorldCamera+0x4b0})
        for(unsigned i=0;i<3;++i)std::fprintf(trace,",%.6g",m.Float(base+i*4));
    for(float value:c)std::fprintf(trace,",%.8g",value);
    for(float value:r)std::fprintf(trace,",%.8g",value);
    std::fputc('\n',trace);
    if(!(tick%60))std::fflush(trace);
    ++tick;
}
int main(int argc,char** argv){
    SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
    if(argc!=4 && argc!=10)fail("worker <runtime> <US z64> <seed> [area map entry story name length]");
    sm64::lockMode=std::getenv("PAPER_QA_NORMAL")?0:rmgxr::paper_tabletop::Hybrid;
    const auto runtime=fs::absolute(argv[1]);
    saving=argc==4;
    seed=fs::absolute(argv[3]).string();
    if(saving==fs::exists(seed))fail("invalid seed file");
    if(!saving){
        area=std::stoi(argv[4]);mapId=std::stoi(argv[5]);entry=std::stoi(argv[6]);
        story=std::stoi(argv[7]);mapName=argv[8];length=std::stoi(argv[9]);
        if(area<0 || area>27 || mapId<0 || mapId>127 || entry<0 || entry>16 ||
           story< -128 || story>96 || length<48 || length>4000) fail("invalid route");
    }else length=60;
    std::ifstream rom(argv[2],std::ios::binary);
    std::vector<char> image(40*1024*1024);
    if(!rom.read(image.data(),image.size())||rom.peek()!=EOF||
       std::memcmp(image.data()+16,"\x65\xee\xe5\x3a\xed\x7d\x73\x3c",8))fail("wrong ROM");
    if(!fs::create_directory("Config")||!fs::create_directory("Save")||!fs::create_directory("Cache"))fail("need fresh working directory");
    trace=std::fopen("frames.csv","w");
    if(!trace)fail("frames.csv");
    std::fputs("vi,tick,script,free,ready,fresh,pairs,story,left,right,stereo,stick,x,y,z,tx,ty,tz",trace);
    for(char k:{'c','r'})for(int i=0;i<16;i++)std::fprintf(trace,",%c%d",k,i);
    std::fputc('\n',trace);
    auto load=[&](const char* p){
        auto lib=LoadLibraryW((runtime/p).c_str());
        if(!lib)fail(p,GetLastError());
        return lib;
    };
    auto core=load("Core/mupen64plus.dll");
#define CORE(name) symbol<ptr_##name>(core,#name)
    command=CORE(CoreDoCommand);
    memory=CORE(DebugMemGetPointer);
    auto path=[](const char* p){return fs::absolute(p).string();};
    check(CORE(CoreStartup)(0x020001,path("Config").c_str(),(runtime/"Data").string().c_str(),nullptr,
        logMessage,nullptr,stateChange),"CoreStartup");
    check(CORE(ConfigOverrideUserPaths)(path("Config").c_str(),path("Cache").c_str()),"override directories");
    m64p_handle section{};
    check(CORE(ConfigOpenSection)("Core",&section),"core config");
    auto set=CORE(ConfigSetParameter);
    auto save=path("Save");
    for(auto name:{"SaveSRAMPath","SaveStatePath","ScreenshotPath"})check(set(section,name,M64TYPE_STRING,save.c_str()),name);
    int dynarec=2;
    check(set(section,"R4300Emulator",M64TYPE_INT,&dynarec),"dynarec");
    check(command(M64CMD_ROM_OPEN,int(image.size()),image.data()),"ROM open");
    auto gfx=load("Plugin/GFX/mupen64plus-video-GLideN64.dll");
    auto rsp=load("Plugin/RSP/mupen64plus-rsp-hle.dll");
    for(auto plugin:{gfx,rsp})check(symbol<ptr_PluginStartup>(plugin,"PluginStartup")(core,nullptr,logMessage),"PluginStartup");
    auto attach=CORE(CoreAttachPlugin);
    check(attach(M64PLUGIN_GFX,gfx),"GFX");
    check(attach(M64PLUGIN_INPUT,GetModuleHandleW(nullptr)),"input");
    check(attach(M64PLUGIN_RSP,rsp),"RSP");
    stats=symbol<RMGXRGetDirectEyeStats>(gfx,"RMGXR_NativeStereo_GetDirectEyeStats");
    locked=symbol<decltype(locked)>(gfx,"RMGXR_NativeStereo_GetLockedInputFrame");
    auto bridge=symbol<RMGXRSetDirectEyeBridge>(gfx,"RMGXR_NativeStereo_SetDirectEyeBridge");
    if(!bridge(RMGXR_DIRECT_EYE_ABI,nullptr,sm64::beginEye))fail("eye ABI");
    SDL_AddEventWatch([](void*,SDL_Event* e){
        if(e->type==SDL_EVENT_WINDOW_SHOWN)SDL_HideWindow(SDL_GetWindowFromID(e->window.windowID));
        return true;
    },nullptr);
    check(command(M64CMD_SET_FRAME_CALLBACK,0,reinterpret_cast<void*>(frame)),"frame callback");
    check(command(M64CMD_EXECUTE,0,nullptr),"execute");
    std::fclose(trace);
    if(!saving)saveActors();
    for(auto type:{M64PLUGIN_RSP,M64PLUGIN_INPUT,M64PLUGIN_GFX})check(CORE(CoreDetachPlugin)(type),"detach");
    for(auto plugin:{rsp,gfx})check(symbol<ptr_PluginShutdown>(plugin,"PluginShutdown")(),"shutdown");
    check(command(M64CMD_ROM_CLOSE,0,nullptr),"ROM close");
    check(CORE(CoreShutdown)(),"core shutdown");
    return (saving?complete:tick>=length)?0:(leftEarly?4:3);
}
