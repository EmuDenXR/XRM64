#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
struct Params{bool rmgxrScreenSpace=true,rmgxrScreenBackdrop=false;SPVertex*vertices;unsigned verticesCount=4;void*elements=nullptr;};
namespace o=rmgxr::overlay;
int main(){_putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=1024;gDP.depthImageAddress=1048576;gDP.otherMode._u64=0x83c7f0055307dULL;gSP.geometryMode=516;gSP.textureTile[0]=&gDP.tiles[0];gDP.tiles[0].textureMode=TEXTUREMODE_BGIMAGE;o::gSharedPhase.World();
 SPVertex v[4]{};Params p{true,false,v};unsigned checks=0;
 for(auto b:{std::array<float,5>{32,32,288,158.030762f,.983642578f},std::array<float,5>{0,0,320,241.384903f,.999969482f}}){for(unsigned i=0;i<4;++i){v[i].x=(i&1)?b[2]:b[0];v[i].y=(i&2)?b[3]:b[1];v[i].z=b[4];v[i].w=1;v[i].a=0;v[i].modify=MODIFY_ALL;}assert(o::LateDepthScreenImage(p)==(b[0]>0?1:2));++checks;}
 const auto saved=o::gSharedPhase;o::gSharedPhase.Reset();assert(!o::LateDepthScreenImage(p));o::gSharedPhase=saved;++checks;
 gDP.depthImageAddress=1024;assert(!o::LateDepthScreenImage(p));gDP.depthImageAddress=1048576;++checks;
 gDP.otherMode.depthCompare=0;assert(!o::LateDepthScreenImage(p));gDP.otherMode.depthCompare=1;++checks;
 gDP.tiles[0].textureMode=TEXTUREMODE_NORMAL;assert(!o::LateDepthScreenImage(p));gDP.tiles[0].textureMode=TEXTUREMODE_BGIMAGE;++checks;
 v[0].z=.8f;assert(!o::LateDepthScreenImage(p));v[0].z=.999969482f;++checks;
 v[0].modify=0;assert(!o::LateDepthScreenImage(p));v[0].modify=MODIFY_ALL;++checks;
 v[0].w=2;assert(!o::LateDepthScreenImage(p));v[0].w=1;++checks;
 v[0].x=10;assert(!o::LateDepthScreenImage(p));v[0].x=0;++checks;
 gSP.geometryMode|=G_LIGHTING;assert(!o::LateDepthScreenImage(p));gSP.geometryMode&=~G_LIGHTING;++checks;
 std::cout<<checks<<" late depth screen image checks PASS: captured logo vs far background; world/depth/target/texture/vertex/corner/lighting guards\n";
}
