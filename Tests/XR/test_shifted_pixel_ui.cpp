#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements;unsigned elementsCount;unsigned elementsType=0x1403;};
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=0x300000;gDP.depthImageAddress=0x350000;
 gDP.otherMode._u64=0x80c3f00504240ULL;gSP.geometryMode=516;gSP.texture.on=1;
 float m[16]={1.60501099f,0,0,0,0,-2.14225769f,0,0,0,0,-1,0,39.322876f,-1.07112122f,0,256};std::copy(m,m+16,&gSP.matrix.projection[0][0]);
 SPVertex v[4]{};for(unsigned i=0;i<4;++i){v[i].x=(i&1)?-129.203278f:-230.31897f;v[i].y=(i&2)?58.9120941f:-7.49789429f;v[i].z=10;v[i].w=256;v[i].a=0;}
 u16 ix[]={0,1,2,2,1,3};Params p{v,4,ix,6};
 o::gSharedPhase.Reset();assert(!o::HudTriangles(p));o::gSharedPhase.World();assert(o::HudTriangles(p));
 gSP.texture.on=0;assert(o::HudTriangles(p));gSP.texture.on=1;
 // Captured shade-alpha feathered plate: transparency is authored, not invalid
 // geometry. Keep camera/finite/target guards, preserve the source alpha.
 gDP.combine.mux=0x38fffffffffe793cULL;gDP.otherMode._u64=0x82c3f00504340ULL;assert(o::CanvasAlphaUsesShade());
 for(unsigned i=0;i<4;++i)v[i].a=(i&1)?.627451003f:0;gSP.texture.on=0;assert(o::HudTriangles(p));v[0].a=-.1f;assert(!o::HudTriangles(p));v[0].a=0;v[1].a=NAN;assert(!o::HudTriangles(p));v[1].a=.627451003f;

 gDP.otherMode.depthCompare=1;assert(!o::HudTriangles(p));gDP.otherMode.depthCompare=0;
 gDP.otherMode.depthUpdate=1;assert(!o::HudTriangles(p));gDP.otherMode.depthUpdate=0;
 auto*projection=&gSP.matrix.projection[0][0];projection[11]=-1;assert(!o::HudTriangles(p));projection[11]=0;
 projection[0]*=1.2f;assert(!o::HudTriangles(p));projection[0]=m[0];
 v[0].w=128;assert(!o::HudTriangles(p));v[0].w=256;
 v[0].modify=MODIFY_XY;assert(!o::HudTriangles(p));v[0].modify=0;
 v[0].x=NAN;assert(!o::HudTriangles(p));v[0].x=-230.31897f;
 ix[5]=4;assert(!o::HudTriangles(p));ix[5]=3;
 gDP.colorImage.address=gDP.depthImageAddress;assert(!o::HudTriangles(p));gDP.colorImage.address=0x300000;
 gDP.colorImage.width=64;assert(!o::HudTriangles(p));gDP.colorImage.width=320;
 std::cout<<"Shifted pixel UI PASS: captured W256 font camera, shifted origin, textured/untextured late UI; early/depth/perspective/FOV/W/modified/index/target guards\n";
}
