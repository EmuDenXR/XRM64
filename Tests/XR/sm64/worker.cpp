#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "m64p_frontend.h"
#include "m64p_config.h"
#include "m64p_debugger.h"
#include "m64p_plugin.h"
#include "m64p_common.h"
#include "eye_bridge.hpp"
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
    if(name)*name="SM64 scripted controller";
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
static int level, tick=-1, selected=-1;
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
    if(priority<=2 || std::strstr(message,"SM64")) std::fprintf(stderr,"%s\n",message);
}
static void stateChange(void*,m64p_core_param,int){}

// Only the US retail image is supported. Core RDRAM uses native 32-bit words.
template<class T> static T readRam(unsigned offset){
    T v;
    std::memcpy(&v,ram+(offset^(4-sizeof(T))),sizeof(v));
    return v;
}
static bool pointer(unsigned p){return p>=0x80000000 && p<0x80400000;}
static void frame(unsigned vi){
    sm64::eyeSerial=vi+2;
    if(vi==0){
        int off=0;
        check(command(M64CMD_CORE_STATE_SET,M64CORE_SPEED_LIMITER,&off),"disable limiter");
        ram=static_cast<unsigned char*>(memory(M64P_DBG_PTR_RDRAM));
        if(!ram)fail("no RDRAM");
    }
    buttons.Value=0;
    if(sm64::eyeError)fail("GL targets");
    if(vi>3000 || tick>=340){command(M64CMD_STOP,0,nullptr);return;}
    if(readRam<unsigned>(0x32d93c)!=0x8033b170 || readRam<unsigned>(0x32d5e4)!=0x8033af90) return;
    const auto area=readRam<unsigned>(0x32ddcc);
    const auto action=readRam<unsigned>(0x33b17c);
    const auto id=readRam<unsigned short>(0x32ddf8);
    const auto slot=readRam<unsigned short>(0x32ddf4);
    const auto act=readRam<unsigned short>(0x33bac8);
    if(tick<0){
        ram[0x32d58c^3]=1;
        if(vi%60==0)std::fprintf(stderr,"VI %u id %u slot %u act %u area %08x action %08x\n",vi,id,slot,act,area,action);
        if(selected<0 && slot==4 && act==6)selected=int(vi);
        if(selected<0){
            buttons.START_BUTTON=vi>140 && (vi%40)<6;
        }else {
            int age=int(vi)-selected;
            if(age<32){
                unsigned short destination=level;
                std::memcpy(ram+(0x32ddf8^2),&destination,2);
                buttons.START_BUTTON=age>=22 && age<30;
            }
            if(age>=32 && id==level && action && pointer(area) && area==readRam<unsigned>(0x33b200)
                && pointer(readRam<unsigned>(0x33b1f8)) && (readRam<unsigned char>((area&0xffffff)+1)&1)){
                tick=0;
                std::fprintf(stderr,"Stage %d active at VI %u\n",level,vi);
            }
        }
        if(tick<0)return;
    }
    // The three Bowser arenas start with a dialogue cutscene. Advance it
    // with the controller, holding the sampling clock until control returns.
    if((level==30||level==33||level==34) && tick<80 && action==0x20001306){
        buttons.A_BUTTON=vi%12<6;
        return;
    }
    if(tick>=80 && tick<160)buttons.X_AXIS=65;
    if(tick>=160 && tick<260)buttons.X_AXIS=-70;
    if(tick>=260 && tick<320)buttons.Y_AXIS=65;
    if(tick>=124 && tick<136)buttons.L_CBUTTON=1;
    if(tick>=230 && tick<242)buttons.R_CBUTTON=1;
    if(tick%24<6)buttons.A_BUTTON=1;
    std::uint64_t serial=0,pairs=0,hud=0;
    stats(&serial,&pairs,&hud);
    float c[16]{},r[16]{};
    int ready=locked(c,r);
    std::fprintf(trace,"%u,%d,%u,%u,%u,%u,%u,%.9g,%.9g,%.9g,%llu,%llu,%d",vi,tick,id,act,
        pointer(area)?unsigned(readRam<unsigned char>(area&0xffffff)):0u,action,
        unsigned(readRam<unsigned short>(0x33b238)),readRam<float>(0x33b1ac),readRam<float>(0x33b1b0),
        readRam<float>(0x33b1b4),serial,pairs,ready);
    for(float f:c)std::fprintf(trace,",%.9g",f);
    for(float f:r)std::fprintf(trace,",%.9g",f);
    // Independent in-game Lakitu focus/position and roll, sampled at VI.
    for(unsigned i=0;i<6;++i)std::fprintf(trace,",%.9g",readRam<float>(0x33c718+i*4));
    std::fprintf(trace,",%d,%u,%u",int(readRam<short>(0x33c712)),
                 unsigned(readRam<unsigned short>(0x33bac6)),buttons.Value);
    for(unsigned eye=0;eye<2;++eye){
        std::uint64_t hash=0;
        unsigned edges=0;
        if(tick>=80 && serial==vi+1 && pairs && !sm64::fingerprint(eye,hash,edges))fail("eye readback");
        std::fprintf(trace,",%016llx,%u",hash,edges);
    }
    std::fputc('\n',trace);
    ++tick;
}

int main(int argc,char** argv){
    if(argc!=5)fail("worker <runtime> <US z64> <level ID> <lock mode>");
    sm64::lockMode=std::stoul(argv[4]);
    if(sm64::lockMode>2 && sm64::lockMode!=rmgxr::camera_lock::FollowYaw)fail("lock mode");
    const auto runtime=fs::absolute(argv[1]);
    level=std::stoi(argv[3]);
    if(!((level>=4 && level<=24)||(level>=26 && level<=31)||level==33||level==34||level==36))fail("invalid level");
    std::ifstream rom(argv[2],std::ios::binary);
    std::vector<char> image(8*1024*1024);
    if(!rom.read(image.data(),image.size())||rom.peek()!=EOF||
       std::memcmp(image.data()+16,"\x63\x5a\x2b\xff\x8b\x02\x23\x26",8))fail("wrong ROM");
    if(!fs::create_directory("Config")||!fs::create_directory("Save")||!fs::create_directory("Cache"))fail("need fresh working directory");
    trace=std::fopen("frames.csv","w");
    if(!trace)fail("frames.csv");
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
    for(auto type:{M64PLUGIN_RSP,M64PLUGIN_INPUT,M64PLUGIN_GFX})check(CORE(CoreDetachPlugin)(type),"detach");
    for(auto plugin:{rsp,gfx})check(symbol<ptr_PluginShutdown>(plugin,"PluginShutdown")(),"shutdown");
    check(command(M64CMD_ROM_CLOSE,0,nullptr),"ROM close");
    check(CORE(CoreShutdown)(),"core shutdown");
    return tick>=340?0:3;
}
