#include "RMGXRTriangleClassification.h"
#include "Graphics/Context.h"
#include <cassert>
#include <iostream>
#include <limits>

gSPInfo gSP{};
gDPInfo gDP{};
VIInfo VI;
u8 *HEADER=nullptr, *RDRAM=nullptr;
u32 RDRAMSize=0;

int main() {
    namespace o=rmgxr::overlay;
    _putenv_s("RMG_XR_SHARED_2D","1");
    u32 header[]={0,0,0,0,0xc2e9aa9aU,0x475d70aaU};
    HEADER=reinterpret_cast<u8*>(header);
    VI.width=gDP.colorImage.width=304;
    VI.height=228;
    gDP.colorImage.address=4055616;
    gDP.depthImageAddress=1275968;
    gSP.geometryMode=0x200405;
    gSP.texture.on=1;
    gDP.textureImage.format=G_IM_FMT_RGBA;
    gDP.textureImage.size=G_IM_SIZ_32b;
    gDP.textureImage.width=1;
    gDP.otherMode._u64=0x982c3f0c184250ULL;
    gDP.combine.mux=0x1298043f15ffffULL;
    gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=152;
    gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=114;
    o::gSharedPhase.World();
    // Title capture 5041, pre-shader combiner and clip coordinates. The
    // high byte in the inspector's shader key contains extra renderer flags.
    const float projection[]={.00163269043f,0,0,0,0,.00218200684f,0,0,0,0,-.0199890137f,0,0,0,0,1};
    const float combined[]={.000914302655f,0,0,0,0,.0012219185f,0,0,0,0,-.0111937989f,0,0,.174560547f,.199890137f,1};
    auto* m=&gSP.matrix.combined[0][0];
    std::copy_n(projection,16,&gSP.matrix.projection[0][0]);
    std::copy_n(combined,16,m);
    SPVertex v[6]{};
    const float xy[][2]={{.685727f,-.115034133f},{.914302647f,.190445483f},{.685727f,.190445483f},
        {-.914302647f,-.115034133f},{-.685727f,-.115034133f},{-.685727f,.190445483f}};
    for(unsigned i=0;i<6;++i){
        v[i].x=xy[i][0];v[i].y=xy[i][1];v[i].z=.199890137f;v[i].w=v[i].a=1;
    }
    graphics::Context::DrawTriangleParameters p{};
    p.vertices=v;p.verticesCount=3;
    auto accepted=[&]{return o::TooieTitleEdge(p,false);};
    auto checkHud=[&]{
        assert(accepted());
        assert(!o::LateOrthoPanelUI(p));
        const auto result=o::ClassifyTriangles(p,false,[](const auto&){return false;});
        assert(result.role==o::TriangleRole::Hud && result.family==o::TriangleFamily::HudTriangles);
    };
    checkHud();
    p.vertices=v+3;checkHud();
    u16 left[]={5,3,4};
    p.vertices=v;p.verticesCount=6;p.elements=left;p.elementsCount=3;p.elementsType=0x1403U;
    checkHud();
    left[0]=6;assert(!accepted());
    left[0]=3;assert(!accepted());
    u8 right[]={1,2,0};
    p.elements=right;p.elementsType=0x1401U;checkHud();
    right[0]=4;assert(!accepted());right[0]=1;
    p.elementsType=0x1405U;assert(!accepted());p.elementsType=0x1401U;
    assert(!o::TooieTitleEdge(p,true));
    p.rmgxrRoute=2;assert(!accepted());p.rmgxrRoute=0;
    p.rmgxrScreenSpace=true;assert(!accepted());p.rmgxrScreenSpace=false;
    gDP.colorImage.address=gDP.depthImageAddress;assert(!accepted());gDP.colorImage.address=4055616;
    gDP.otherMode.depthUpdate=1;assert(!accepted());gDP.otherMode.depthUpdate=0;
    header[4]^=1;assert(!accepted());header[4]^=1;
    v[0].modify=1;assert(!accepted());v[0].modify=0;
    v[0].z=0;assert(!accepted());v[0].z=m[14];
    v[1].x=std::numeric_limits<float>::quiet_NaN();assert(!accepted());v[1].x=xy[1][0];
    for(unsigned i=0;i<3;i++){v[i].x=v[i].x*.72f-.05f;v[i].y+=.08f;}
    assert(!accepted());
    m[0]*=.72f;m[12]=-.05f;m[13]+=.08f;
    checkHud();
    o::gSharedPhase={};assert(!accepted());
    std::cout<<"Tooie title dash and TM route to HUD, negative controls remain excluded\n";
}
