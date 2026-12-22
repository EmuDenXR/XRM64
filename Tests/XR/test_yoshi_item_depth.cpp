// Yoshi's Story, F8 frames 25995..26010. Replay source screen objects and
// native depth witnesses through the shared CPU classifier, without a ROM.
#include "RMGXRNativeOverlayPolicy.h"
#include <array>
#include <cassert>
#include <iostream>

gSPInfo gSP{}; gDPInfo gDP{}; VIInfo VI;
u8* HEADER=nullptr; u8* RDRAM=nullptr; u32 RDRAMSize=0;

namespace {
namespace o = rmgxr::overlay;
struct Params {
    bool rmgxrScreenSpace, rmgxrScreenBackdrop;
    SPVertex* vertices;
    unsigned verticesCount=4;
    void* elements=nullptr;
    unsigned elementsCount=0, elementsType=0x1403;
};
struct Band { float low, high; };
struct Box { float left, top, right, bottom; };
using Quad = std::array<float,8>;
struct Frame {
    unsigned pose;
    float prefixY;
    Box egg1, egg2;
    float fruitY1, fruitY2;
    Quad rotating;
    Band bubble1, bubble2;
};
// Only the changing screen coordinates and native clip Y extrema vary.
// The six character draws repeat five poses. Z and W are planar below.
constexpr Band actor[][6] = {
    {{-90.6660767f,-59.8949165f},{-103.853714f,-53.3010941f},{-92.8640137f,-57.6969757f},{-79.6763763f,-7.14435196f},{-112.645477f,-79.6763763f},{-86.270195f,-55.4990349f}},
    {{-88.4681396f,-64.2907944f},{-106.051659f,-59.8949165f},{-90.6660767f,-57.6969757f},{-77.4784393f,-9.34229279f},{-112.645477f,-79.6763763f},{-84.072258f,-62.0928574f}},
    {{-92.8640137f,-64.2907944f},{-110.44754f,-70.884613f},{-92.8640137f,-55.4990349f},{-77.4784393f,-9.34229279f},{-112.645477f,-79.6763763f},{-88.4681396f,-64.2907944f}},
    {{-99.45784f,-66.488739f},{-112.645477f,-70.884613f},{-97.2598953f,-55.4990349f},{-73.0825577f,-13.7381744f},{-112.645477f,-79.6763763f},{-95.0619583f,-64.2907944f}},
    {{-97.2598953f,-66.488739f},{-112.645477f,-77.4784393f},{-95.0619583f,-57.6969757f},{-70.884613f,-15.9361115f},{-112.645477f,-79.6763763f},{-97.2598953f,-64.2907944f}},
};
constexpr Frame burst[] = {
    {0, 143.5f, {83,143.5f,101.25f,158.75f}, {31.75f,148,52.75f,159.75f}, 99.25f, 113.25f, {53.25f,105.25f,84,102.25f,50.25f,74.5f,81,71.5f}, {-19.0572834f,80.0514221f}, {-56.5573387f,40.158062f}},
    {0, 143.5f, {83.5f,142.5f,100.75f,159.75f}, {31.75f,147,52.75f,158.75f}, 99.25f, 113.25f, {52.75f,104.75f,83.5f,102.5f,50.5f,74,81.25f,71.75f}, {-19.0586262f,80.3344879f}, {-56.4399567f,40.2700806f}},
    {0, 143.25f, {83.5f,141.5f,100.75f,158.75f}, {32.5f,146,52,159.5f}, 99.25f, 113.25f, {52.25f,104.25f,83,103,51,73.5f,81.75f,72.25f}, {-19.0411854f,80.6296234f}, {-56.4848976f,40.5310097f}},
    {1, 143.25f, {83,142.5f,101.25f,157.75f}, {32.5f,145.25f,52,158.75f}, 99, 113.25f, {51.75f,104,82.75f,104,51.75f,73,82.75f,73}, {-19.031374f,80.9104233f}, {-56.5284958f,40.7946167f}},
    {1, 143.25f, {83,143.5f,101.25f,158.75f}, {33.25f,144.5f,51.5f,159.75f}, 99, 113.25f, {51,103,81.75f,104.25f,52.25f,72.25f,83,73.5f}, {-19.0169525f,81.1904678f}, {-56.5573387f,41.0703011f}},
    {1, 143, {82.25f,144.25f,101.75f,157.75f}, {33.25f,143.5f,51.5f,158.75f}, 99, 113.25f, {50.5f,102.5f,81.25f,104.75f,52.75f,71.75f,83.5f,74}, {-18.9827442f,81.482254f}, {-56.5935593f,41.3372726f}},
    {1, 143, {82.25f,145.25f,101.75f,158.75f}, {33.75f,142.5f,51,159.75f}, 99, 113, {50,102,80.75f,105,53,71.25f,83.75f,74.25f}, {-18.9565811f,81.7579346f}, {-56.6150284f,41.6163101f}},
    {2, 142.75f, {81.5f,146.25f,102.5f,158}, {33.75f,141.5f,51,158.75f}, 99, 113, {49.5f,101.5f,80.25f,105.5f,53.5f,70.75f,84.25f,74.75f}, {-18.9102974f,82.0457001f}, {-56.6425285f,41.8852882f}},
    {2, 142.75f, {81.5f,147,102.5f,158.75f}, {33.25f,142.5f,51.5f,157.75f}, 98.75f, 113, {49.25f,101.25f,80,106,54,70.5f,84.75f,75.25f}, {-18.8713932f,82.3166885f}, {-56.6666718f,42.1549377f}},
    {2, 142.75f, {81,147.75f,103.25f,157.75f}, {33.25f,143.5f,51.5f,158.75f}, 98.75f, 113, {49,100.5f,79.25f,106,54.5f,70.25f,84.75f,75.75f}, {-18.8264561f,82.5843277f}, {-56.6733856f,42.435318f}},
    {3, 142.5f, {81,148.75f,103.25f,158.75f}, {32.5f,144.25f,52,157.75f}, 98.75f, 113, {48.5f,100,78.75f,106.5f,55,69.75f,85.25f,76.25f}, {-18.7603836f,82.8637009f}, {-56.6878052f,42.705307f}},
    {3, 142.5f, {81.5f,148,102.5f,159.75f}, {32.5f,145.25f,52,158.75f}, 98.75f, 112.75f, {48.25f,99.75f,78.5f,106.75f,55.25f,69.5f,85.5f,76.5f}, {-18.7016907f,83.1249619f}, {-56.6965256f,42.9742813f}},
    {3, 142.25f, {81.5f,147,102.5f,158.75f}, {31.75f,146.25f,52.75f,158}, 98.5f, 112.75f, {48,99.5f,78.25f,107,55.5f,69.25f,85.75f,76.75f}, {-18.6366272f,83.3832092f}, {-56.6878052f,43.2539902f}},
    {3, 142.25f, {82.25f,146,101.75f,159.5f}, {31.75f,147,52.75f,158.75f}, 98.5f, 112.75f, {47.75f,98.75f,77.5f,107.25f,56.25f,69,86,77.5f}, {-18.5500984f,83.6521912f}, {-56.685791f,43.5216293f}},
    {4, 142.25f, {82.25f,145.25f,101.75f,158.75f}, {31.25f,147.75f,53.5f,157.75f}, 98.5f, 112.75f, {47.5f,98.5f,77.25f,107.25f,56.25f,68.75f,86,77.5f}, {-18.4699402f,83.9013748f}, {-56.6653328f,43.7996635f}},
    {4, 142.5f, {83,144.5f,101.25f,159.75f}, {31.25f,148.75f,53.5f,158.75f}, 98.5f, 112.75f, {47.25f,98.25f,77,107.5f,56.5f,68.5f,86.25f,77.75f}, {-18.3683205f,84.1626434f}, {-56.6509094f,44.0636063f}},
};
static_assert(std::size(burst)==16);
constexpr u64 sprite=0x1830b2615566db6dULL, fruit=0x1832ba6511749249ULL, prop=0x18fffffffffcf279ULL;
constexpr u64 opaque=0xac3000504245ULL;

enum class Route { Deferred, World, Clipped, Hud };
struct Counts {
    unsigned fruitWorld=0, otherWorld=0, prefix=0, native=0, clipped=0, tracker=0, flower=0;
    unsigned matched=0;
};

void replay(const Frame& f, unsigned index, bool contaminate, Counts& counts) {
    o::gSharedPhase.Reset();
    o::gSharedPhase.Backdrop();
    gDP.colorImage.address=1+index%3; // three alternating targets, synthetic IDs
    auto& plane=o::gSharedPhase.screenObjects;
    int closed=-1;
    u64 eggStyle=0,fruitStyle=0;
    auto quad=[&](unsigned id, Route want, unsigned width, u64 mux, Quad xy) {
        SPVertex v[4]{};
        for(unsigned i=0;i<4;++i) {
            v[i].x=xy[2*i]; v[i].y=xy[2*i+1]; v[i].w=1; v[i].modify=~0U;
        }
        gSP.geometryMode=0; gDP.otherMode._u64=id==147 ? 0x2c3000504245ULL : opaque;
        gDP.textureImage.width=width; gDP.textureImage.format=0; gDP.combine.mux=mux;
        if(id==160) eggStyle=o::ScreenObjectStyle();
        if(id==162) fruitStyle=o::ScreenObjectStyle();
        Params p{true,false,v};
        o::ObserveScreenObjectNative(p);
        const bool world=o::ScreenObjectWorld(p), hud=!world && o::ScreenQuadUI(p);
        if(plane.closed && closed<0) closed=int(id);
        switch(want) {
        case Route::Deferred: assert(hud && !plane.drained); break;
        case Route::World:
            if(world) {
                assert(plane.active && plane.drained && !plane.closed);
                assert(std::abs(plane.depth-254.715164f/330.037292f)<1e-6f);
                ++(mux==fruit ? counts.fruitWorld : counts.otherWorld);
            }
            break;
        case Route::Clipped: counts.clipped+=!world && !hud; break;
        case Route::Hud: (id<=201 ? counts.tracker : counts.flower)+=hud; break;
        }
    };
    auto rect=[&](unsigned id, Route want, unsigned width, u64 mux, Box b) {
        quad(id,want,width,mux,{b.left,b.top,b.right,b.top,b.left,b.bottom,b.right,b.bottom});
    };
    // The native observer uses clip Y extrema and the common Z/W, not mesh topology.
    auto native=[&](Band band, bool bubble) {
        const float z=bubble ? 254.674515f : 254.715164f, w=bubble ? 329.997284f : 330.037292f;
        SPVertex v[4]{};
        for(unsigned i=0;i<4;++i) {
            v[i].x=float(i&1); v[i].y=i<2 ? band.low : band.high; v[i].z=z; v[i].w=w;
        }
        gSP.geometryMode=516; gDP.textureImage.width=1; gDP.textureImage.format=bubble ? 3 : 2;
        gDP.otherMode._u64=bubble ? 0x82c8000504340ULL : 0x8ac000f0a7008ULL;
        gDP.combine.mux=bubble ? 0x3830fe6144fe7339ULL : 0x38127e24fffff3f9ULL;
        Params p{false,false,v};
        o::ObserveScreenObjectNative(p);
        o::gSharedPhase.World();
        if(plane.active && !plane.drained) {
            assert(!bubble && plane.pending==4);
            counts.prefix+=plane.pending;
            plane.drained=true; // simulate the renderer draining the deferred prefix
        }
        counts.native+=plane.active && plane.drained && plane.planarWitness && !plane.planarInvalid
                       && std::abs(plane.depth-z/w)<.0001f;
    };

    for(unsigned i=144;i<=146;++i) {
        const float x=i==144 ? 189.f : 187.75f;
        rect(i,Route::Deferred,128,sprite,{x,f.prefixY,x+17.25f,f.prefixY+17.25f});
    }
    rect(147,Route::Deferred,64,sprite,{194.25f,157.5f,209.75f,165});
    for(auto band:actor[f.pose]) native(band,false);
    rect(160,Route::World,128,sprite,f.egg1);
    rect(161,Route::World,128,sprite,f.egg2);
    rect(162,Route::World,63,fruit,{248.5f,f.fruitY1,271.5f,f.fruitY1+20});
    rect(163,Route::World,63,fruit,{250.5f,f.fruitY2,273.5f,f.fruitY2+20});
    rect(164,Route::Clipped,32,prop,{331.5f,79.75f,346.75f,95});
    quad(165,Route::World,128,prop,f.rotating);
    native(f.bubble1,true); native(f.bubble2,true);
    rect(170,Route::World,32,prop,{299.5f,79.75f,314.75f,95});
    rect(171,Route::World,256,prop,{251.75f,140.75f,315,172});

    // Score cells are the same 23 x 20 size as the two world fruit.
    unsigned id=172;
    auto cell=[&](float x,float y) { rect(id++,Route::Hud,12,sprite,{x,y,x+23,y+20}); };
    constexpr float xs[]={18.75f,48.75f,77.75f,106.75f,135.75f,163.75f,192.75f,221.75f,250.75f,279.75f};
    for(float x:xs) cell(x,11.75f);
    for(float y:{44.75f,77.75f,110.75f,144.75f,177.75f}) cell(xs[9],y);
    for(int i=9;i>=0;--i) cell(xs[i],210.75f);
    for(float y:{177.75f,144.75f,111.75f,77.75f,44.75f}) cell(xs[0],y);
    assert(id==202);
    quad(202,Route::Hud,32,sprite,{61,37,71.5f,47.5f,71.5f,26.5f,82,37});
    quad(203,Route::Hud,32,sprite,{72.25f,51,61.75f,61.5f,82.75f,61.5f,72.25f,72});
    quad(204,Route::Hud,32,sprite,{58.25f,62.25f,47.75f,51.75f,47.75f,72.75f,37.25f,62.25f});
    rect(205,Route::Hud,32,sprite,{52,25,67,40});
    rect(206,Route::Hud,32,sprite,{70,42,85,57});
    rect(207,Route::Hud,32,sprite,{53,60,68,75});
    rect(208,Route::Hud,48,sprite,{44,39,75,62});
    counts.matched+=closed==172;

    if(contaminate) {
        // The capture does not record the prior HUD history. Inject only the
        // matching styles and sizes at unrelated positions after the proved row.
        plane.Record({10,10,27.25f,27.25f},eggStyle);
        plane.Record({10,10,29.5f,23.5f},eggStyle);
        plane.Record({10,10,33,30},fruitStyle);
    }
    o::FinishScreenObjectFrame();
}
}

int main() {
    _putenv_s("RMG_XR_SHARED_2D","1");
    VI.width=gDP.colorImage.width=320; VI.height=240; gDP.depthImageAddress=4;
    constexpr float lens[]={2.06060791f,0,0,0,0,2.74746704f,0,0,0,0,-1.01612854f,-1,0,0,-253.694595f,-170.302704f};
    std::copy(lens,lens+16,&gSP.matrix.projection[0][0]);
    gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;
    gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;
    gSP.viewport.vscale[2]=gSP.viewport.vtrans[2]=.499023438f;
    gSP.texture.on=1; gDP.textureImage.size=2;
    for(int i=0;i<2;++i) {
        gSP.textureTile[i]=&gDP.tiles[i]; gDP.tiles[i].textureMode=TEXTUREMODE_NORMAL;
    }
    bool passed=true;
    for(unsigned scenario=0;scenario<3;++scenario) {
        o::gScreenObjectRows={};
        Counts warmup, counts;
        replay(burst[0],0,scenario!=0,warmup);
        assert(o::gScreenObjectRows.known);
        for(unsigned i=0;i<std::size(burst);++i) replay(burst[i],i,scenario==2,counts);
        std::cout<<(scenario==0 ? "Clean" : scenario==1 ? "Transient" : "Repeated")
                 <<": world fruit "<<counts.fruitWorld<<"/32, other scene "<<counts.otherWorld
                 <<"/80, HUD "<<counts.tracker+counts.flower<<"/592, first HUD at 172 in "<<counts.matched<<"/16 frames\n";
        passed &= counts.matched==16 && counts.fruitWorld==32 && counts.otherWorld==80 &&
                  counts.prefix==64 && counts.native==128 && counts.clipped==16 &&
                  counts.tracker==480 && counts.flower==112;
    }
    return passed ? 0 : 1;
}
