/* Numerical evidence from Dive Training, retail DK64. No game assets. */
#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRTriangleClassification.h"
#include "Graphics/Context.h"
#include <cassert>
#include <cstdio>
gSPInfo gSP{}; gDPInfo gDP{}; VIInfo VI; u8 *HEADER=nullptr,*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;
int main() {
    _putenv_s("RMG_XR_SHARED_2D","1");
    u32 header[6]={0,0,0,0,0xec58eabf,0xad7c7169};
    HEADER=reinterpret_cast<u8*>(header);
    VI.width=gDP.colorImage.width=320;VI.height=240;
    gDP.colorImage.address=0x400000;gDP.depthImageAddress=0x600000;
    gDP.otherMode._u64=0x00892c0f00504240ULL;
    gSP.geometryMode=0x200004;gSP.texture.on=1;
    gSP.viewport.vscale[0]=149.5f;gSP.viewport.vscale[1]=109.5f;
    gSP.viewport.vtrans[0]=159;gSP.viewport.vtrans[1]=119;
    gDP.scissor.ulx=gDP.scissor.uly=10;gDP.scissor.lrx=309;gDP.scissor.lry=229;
    const float proj[]={.00166320801f,0,0,0,0,-.00227355957f,0,0,0,0,-4.57763672e-5f,0,-1.06694031f,1.09141541f,0,1};
    const float model[]={1.45204163f,-.376205444f,0,0,.376205444f,1.45204163f,0,0,0,0,1.5f,0,1104,188,0,1};
    std::copy_n(proj,16,&gSP.matrix.projection[0][0]);
    auto m=&gSP.matrix.modelView[0][0][0];std::copy_n(model,16,m);
    const float xy[][2]={{.707229f,.420080f},{.907678f,.491072f},{.828213f,.910338f},{.627764f,.839346f}};
    SPVertex v[4]{};u16 index[]={0,1,2,0,2,3};
    graphics::Context::DrawTriangleParameters p{};p.vertices=v;p.verticesCount=4;
    p.elements=index;p.elementsCount=6;p.elementsType=static_cast<decltype(p.elementsType)>(0x1403);
    for(unsigned i=0;i<4;++i) {
        v[i].x=xy[i][0];v[i].y=xy[i][1];v[i].z=.000343322754f;v[i].w=v[i].a=1;
    }
    assert(!o::PixelUI());
    auto run=[&](){
        o::gSharedPhase={};o::gSharedPhase.World();
        return o::ClassifyTriangles(p,false,[](const auto&){return false;});
    };
    assert(o::DK64CounterUI(p,false) && run().hudDraw);
    m[0]=m[5]=1.40905762f;m[1]=-.514343262f;m[4]=-m[1];
    assert(run().hudDraw);
    assert(!o::DK64CounterUI(p,true));
    header[4]^=1;assert(!o::DK64CounterUI(p,false));header[4]^=1;
    v[2].w=2;assert(!o::DK64CounterUI(p,false));v[2].w=1;
    index[1]=4;assert(!o::DK64CounterUI(p,false));index[1]=1;
    m[3]=.1f;assert(!o::DK64CounterUI(p,false));m[3]=0;
    gDP.otherMode.depthUpdate=1;assert(!o::DK64CounterUI(p,false));gDP.otherMode.depthUpdate=0;
    gDP.scissor.ulx=0;assert(!o::DK64CounterUI(p,false));
    puts("DK64 countdown on inset camera, rotation and exclusion checks passed.");
}
