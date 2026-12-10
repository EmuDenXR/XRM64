#include <cassert>
#include <iostream>
#include "RMGXRNativeOverlayPolicy.h"
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements;unsigned elementsCount;unsigned elementsType=0x1403;};
int main(){
 _putenv_s("RMG_XR_LEGACY_2D","0");_putenv_s("RMG_XR_SHARED_2D","1");VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=0x36a780;gDP.depthImageAddress=0x2f9f80;
 auto*p=&gSP.matrix.projection[0][0];std::fill(p,p+16,0);p[0]=.0062408447f;p[5]=.0083312988f;p[10]=-.3999939f;p[12]=p[13]=p[14]=-1;p[15]=1;
 SPVertex v[4]{};const float xs[]={.9970703f,.9970703f,-1,-1},ys[]={.9995117f,.2163696f,.2163696f,.9995117f};for(int i=0;i<4;++i){v[i].x=xs[i];v[i].y=ys[i];v[i].z=-.6000061f;v[i].w=1;}
 uint16_t idx[]={0,1,2,0,2,3};Params a{v,4,idx,6};unsigned checks=0;
 assert(o::SharedBackdropTriangles(a));++checks; // observed quantized top sky band
 for(auto&vtx:v){vtx.x=.6f+(vtx.x+1)*.15f;vtx.y=.5f+(vtx.y+.6f)*.15f;vtx.z=0;}
 assert(!o::SharedBackdropTriangles(a));o::gSharedPhase.Backdrop();assert(o::SharedBackdropTriangles(a));checks+=2;
 o::gSharedPhase.World();assert(!o::SharedBackdropTriangles(a));o::gSharedPhase.Reset();++checks;
 // Full-width menu rows start a background even under a pixel projection.
 p[5]=-.0083618164f;p[13]=1;p[14]=0;assert(o::SharedBackdrop(0,0,320,2,true,false,false));assert(!o::SharedBackdrop(10,10,30,30,true,false,false));o::gSharedPhase.Backdrop();assert(o::SharedBackdrop(10,10,30,30,true,false,false));checks+=3;
 o::gSharedPhase.World();assert(!o::SharedBackdrop(0,0,320,2,true,false,false));++checks;
 gDP.otherMode.cycleType=G_CYC_COPY;assert(o::HudRect(20,20,52,52,true,false,false));assert(!o::HudRect(20,20,52,52,true,false,true));assert(!o::HudRect(0,0,320,240,true,false,false));checks+=3;
 gDP.otherMode.depthCompare=1;assert(!o::HudRect(20,20,52,52,true,false,false));gDP.otherMode.depthCompare=0;o::gSharedPhase.Reset();assert(o::HudRect(20,20,52,52,true,false,false));gDP.otherMode.cycleType=G_CYC_FILL;o::gSharedPhase.World();assert(!o::HudRect(20,20,52,52,true,false,false));checks+=3;
 std::cout<<checks<<" shared backdrop phase checks PASS: observed split sky band; early clouds follow backdrop; world ends phase; full-width original menu rows; original COPY source sprites admitted before/after world; feedback/fullscreen/depth/FILL rejected\n";
}
