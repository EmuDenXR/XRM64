#include <cassert>
#include <iostream>
#include <limits>
#include "RMGXRNativeOverlayPolicy.h"

gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;
u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;namespace d=rmgxr::two_d;
int main(){
 unsigned sourceCalls=0;auto draw=[&]{++sourceCalls;};
 assert(d::RouteSourceOnlyTarget(292,64,0,draw)&&sourceCalls==1);
 assert(d::RouteSourceOnlyTarget(292,64,1,draw)&&sourceCalls==1);
 assert(d::RouteSourceOnlyTarget(292,64,2,draw)&&sourceCalls==2);
 assert(!d::RouteSourceOnlyTarget(292,292,0,draw)&&sourceCalls==2);
 assert(d::SourceOnlyTarget(640,128)&&d::SourceOnlyTarget(320,512));
 assert(!d::SourceOnlyTarget(0,64)&&!d::SourceOnlyTarget(320,0));
 // Captured full-size depth producer: it is not a visible color draw despite
 // matching the VI width. Preclip plus desktop must still execute only once.
 assert(d::SourceOnlyTarget(320,320,4040704,4040704));
 assert(!d::SourceOnlyTarget(320,320,1048576,4040704));
 assert(!d::SourceOnlyTarget(320,320,0,0));
 const auto prior=sourceCalls;
 assert(d::RouteSourceOnlyTarget(320,320,1,draw,4040704,4040704)&&sourceCalls==prior);
 assert(d::RouteSourceOnlyTarget(320,320,2,draw,4040704,4040704)&&sourceCalls==prior+1);
 assert(d::RouteSourceOnlyTarget(320,320,0,draw,4040704,4040704)&&sourceCalls==prior+2);

 _putenv_s("RMG_XR_LEGACY_2D","0");_putenv_s("RMG_XR_SHARED_2D","1");
 VI.width=320;VI.height=240;gDP.colorImage.width=320;
 gDP.colorImage.address=0x300000;gDP.depthImageAddress=0x350000;
 // Real captured RDP COPY mode, with no ROM identity, texture or RAM data.
 gDP.otherMode._u64=0xa02cff0f0a4000ULL;
 assert(gDP.otherMode.cycleType==G_CYC_COPY);
 assert(o::GenericTargetGate()==d::UiGate::CopyOrFill);
 auto*p=&gSP.matrix.projection[0][0];
 for(int projection=0;projection<3;++projection){
  std::fill(p,p+16,0);p[0]=2.f/320;p[5]=-2.f/240;p[12]=-1;p[13]=1;p[15]=1;
  if(projection==1){p[0]=p[5]=2.4142f;p[11]=-1;p[15]=0;}
  if(projection==2)p[0]=std::numeric_limits<float>::quiet_NaN();
  assert(o::HudRect(20,20,100,40,true,false,false));
  assert(!o::HudRect(20,20,100,40,true,false,true));
  assert(!o::HudRect(20,20,100,40,true,true,false));
  assert(!o::HudRect(0,0,320,240,true,false,false));
  assert(!o::HudRect(-10,20,100,40,true,false,false));
  o::gSharedPhase.Reset();
  assert(o::SharedBackdrop(0,0,320,2,true,false,false));
  o::gSharedPhase.Backdrop();
  for(unsigned y=2;y<240;y+=2)assert(o::SharedBackdrop(0,y,320,y+2,true,false,false));
  assert(!o::SharedBackdrop(0,0,320,2,true,false,true));
  o::gSharedPhase.World();assert(!o::SharedBackdrop(0,0,320,2,true,false,false));
 }
 // A native internal resolve remains excluded even when its input claims all
 // available UI/background roles. Original source COPY is not that descriptor.
 assert(d::Resolve({0,true,false,false,true,true,false})==d::Role::Resolve);
 for(unsigned cycle:{G_CYC_1CYCLE,G_CYC_2CYCLE,G_CYC_COPY}){
  gDP.otherMode.cycleType=cycle;assert(o::HudRect(20,20,100,40,true,false,false));
  gDP.otherMode.depthCompare=1;assert(!o::HudRect(20,20,100,40,true,false,false));gDP.otherMode.depthCompare=0;
  gDP.otherMode.depthUpdate=1;assert(!o::HudRect(20,20,100,40,true,false,false));gDP.otherMode.depthUpdate=0;
 }
 gDP.otherMode.cycleType=G_CYC_FILL;assert(!o::HudRect(20,20,100,40,true,false,false));
 gDP.otherMode.cycleType=G_CYC_COPY;
 gDP.colorImage.address=gDP.depthImageAddress;assert(!o::HudRect(20,20,100,40,true,false,false));
 gDP.colorImage.address=0x300000;gDP.colorImage.width=64;assert(!o::HudRect(20,20,100,40,true,false,false));
 // Captured late map markers are RDP pixel rectangles, not RSP geometry.
 VI.width=512;VI.height=240;gDP.colorImage.width=512;gDP.colorImage.address=5062592;gDP.depthImageAddress=6291456;
 gDP.otherMode._u64=0x2c3f0c084001ULL;gSP.geometryMode=1024;
 const float camera[16]={-2.42984009f,-.131088257f,-.280090332f,-.278396606f,0,3.34352112f,-.139022827f,-.138183594f,.711685181f,-.447692871f,-.956283569f,-.950469971f,-3132.64136f,1470.54089f,3919.04077f,3994.90308f};
 std::copy(camera,camera+16,&gSP.matrix.projection[0][0]);o::gSharedPhase.Reset();assert(!o::HudFillRect(109,37,113,41));
 o::gSharedPhase.World();for(float y:{37.f,48.f,46.f,29.f,41.f})assert(o::HudFillRect(109,y,113,y+4));
 assert(o::HudFillRect(37,34,45,40));
 assert(!o::HudFillRect(0,0,512,240));
 gDP.otherMode.depthCompare=1;assert(!o::HudFillRect(109,37,113,41));gDP.otherMode.depthCompare=0;
 gDP.otherMode.depthUpdate=1;assert(!o::HudFillRect(109,37,113,41));gDP.otherMode.depthUpdate=0;
 gDP.otherMode.depthSource=G_ZS_PRIM;assert(!o::HudFillRect(109,37,113,41));gDP.otherMode.depthSource=G_ZS_PIXEL;
 gDP.colorImage.address=gDP.depthImageAddress;assert(!o::HudFillRect(109,37,113,41));gDP.colorImage.address=5062592;
 gDP.colorImage.width=32;assert(!o::HudFillRect(109,37,113,41));gDP.colorImage.width=512;
 for(unsigned cycle:{G_CYC_COPY,G_CYC_FILL}){gDP.otherMode.cycleType=cycle;assert(!o::HudFillRect(109,37,113,41));}
 std::cout<<"Original RDP raster PASS: COPY rows admitted; HUD independent of ortho/perspective/NaN RSP lens; feedback/depth/target/FILL/fullscreen guards; internal resolve still excluded\n";
}
