#include <cassert>
#include <iostream>
#include "RMGXRNativeOverlayPolicy.h"
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;
u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements;unsigned elementsCount;unsigned elementsType=0x1403;};
int main(){
 _putenv_s("RMG_XR_LEGACY_2D","0");_putenv_s("RMG_XR_SHARED_2D","1");
 VI.width=320;VI.height=240;gDP.colorImage.width=320;
 gDP.colorImage.address=0x300000;gDP.depthImageAddress=0x350000;
 // Sanitized observed HUD projection, state and normalized portrait bounds.
 auto*p=&gSP.matrix.projection[0][0];p[0]=.00624084473f;p[5]=-.00833129883f;p[10]=-1;p[12]=-1;p[13]=1;p[15]=1;
 SPVertex v[4]{};for(unsigned i=0;i<4;++i){v[i].x=((i&1)?.17162323f:.07489014f)*2-1;v[i].y=((i&2)?.20828247f:.07914734f)*2-1;v[i].w=1;}
 u16 indices[]={0,1,2,2,1,3};Params a{v,4,indices,6};
 for(unsigned geometry:{0U,0x802205U})for(u64 mode:{0x888cff00504240ULL,0x888cff0f0a7008ULL,0x802cff00504340ULL}){
  gSP.geometryMode=geometry;gDP.otherMode._u64=mode;
  assert(o::PixelUI()&&o::HudTriangles(a));
  gDP.otherMode.depthCompare=1;assert(!o::HudTriangles(a));gDP.otherMode.depthCompare=0;
  gDP.otherMode.depthUpdate=1;assert(!o::HudTriangles(a));gDP.otherMode.depthUpdate=0;
 }
 p[11]=-1;p[15]=0;assert(!o::HudTriangles(a));p[11]=0;p[15]=1;
 gDP.colorImage.width=64;assert(!o::HudTriangles(a));gDP.colorImage.width=320;
 v[0].modify=MODIFY_XY;assert(!o::HudTriangles(a));v[0].modify=0;
 indices[5]=9;assert(!o::HudTriangles(a));indices[5]=3;
 // Late full-screen Pause shading is valid 1/2-cycle pixel UI. An early clear
 // or depth/COPY/FILL operation is not the same authored overlay.
 p[0]=.00625610352f;p[5]=-.00836181641f;p[10]=-.00999450684f;
 gDP.otherMode._u64=0x802cff00504240ULL;
 o::gSharedPhase.Reset();assert(!o::HudFillRect(0,0,320,240));
 o::gSharedPhase.World();assert(o::HudFillRect(0,0,320,240));
 assert(!o::HudFillRect(-20,0,320,240));assert(!o::HudFillRect(0,0,400,240));
 for(unsigned cycle:{G_CYC_COPY,G_CYC_FILL}){gDP.otherMode.cycleType=cycle;assert(!o::HudFillRect(0,0,320,240));}
 gDP.otherMode.cycleType=G_CYC_1CYCLE;gDP.otherMode.depthCompare=1;assert(!o::HudFillRect(0,0,320,240));
 std::cout<<"Pixel HUD mesh PASS: observed portrait/rank/Pause state admitted despite stale RSP ZBUFFER; actual RDP depth, perspective, target, vertex/index guards retained; late solid Pause plate vs early clear/COPY/FILL exclusions\n";
}
