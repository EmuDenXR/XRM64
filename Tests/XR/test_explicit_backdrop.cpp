#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){
 namespace o=rmgxr::overlay;_putenv_s("RMG_XR_SHARED_2D","1");
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=3893504;gDP.depthImageAddress=1233408;
 gDP.scissor.ulx=gDP.scissor.uly=10;gDP.scissor.lrx=310;gDP.scissor.lry=230;
 auto*p=&gSP.matrix.projection[0][0];p[0]=2.74713135f;p[5]=3.74609375f;p[10]=-1.01574707f;p[11]=-1;p[14]=1322.04578f;p[15]=1500;
 for(int y=10;y<230;y+=5)assert(o::SharedBackdrop(10,y,310,y+5,true,true,false));
 assert(!o::SharedBackdrop(10,10,310,15,true,true,true));
 assert(!o::SharedBackdrop(10,10,310,15,false,true,false));
 assert(!o::SharedBackdrop(10,10,160,15,true,true,false));
 assert(!o::SharedBackdrop(10,10,310,230,true,true,false));
 assert(!o::SharedBackdrop(10,235,310,240,true,true,false));
 o::gSharedPhase.World();assert(!o::SharedBackdrop(10,10,310,15,true,true,false));o::gSharedPhase.Reset();
 gDP.otherMode.depthCompare=1;assert(!o::SharedBackdrop(10,10,310,15,true,true,false));gDP.otherMode.depthCompare=0;
 gDP.otherMode.depthUpdate=1;assert(!o::SharedBackdrop(10,10,310,15,true,true,false));gDP.otherMode.depthUpdate=0;
 gDP.otherMode.depthSource=G_ZS_PRIM;assert(!o::SharedBackdrop(10,10,310,15,true,true,false));gDP.otherMode.depthSource=G_ZS_PIXEL;
 gDP.colorImage.address=gDP.depthImageAddress;assert(!o::SharedBackdrop(10,10,310,15,true,true,false));gDP.colorImage.address=3893504;
 gDP.scissor.lrx=200;assert(!o::SharedBackdrop(10,10,200,15,true,true,false));gDP.scissor.lrx=310;
 // Captured small staging sprites after the44-row screen background.
 gDP.scissor.lrx=310;
 assert(!o::ExplicitBackdropUI(38,132,101,182,true,true,false));assert(!o::ExplicitBackdropUI(0,0,320,240,true,true,false));o::gSharedPhase.Backdrop();
 for(auto box:{std::array<float,4>{38,132,101,182},std::array<float,4>{42,132,105,208},std::array<float,4>{87,70,102,93}}){
  assert(o::ExplicitBackdropUI(box[0],box[1],box[2],box[3],true,true,false));
  assert(!o::SharedBackdrop(box[0],box[1],box[2],box[3],true,true,false));
 }
 assert(!o::ExplicitBackdropUI(38,132,101,182,true,true,true));
 // Proven backdrop phase permits late full-screen raster overlays; startup does not.
 assert(o::ExplicitBackdropUI(0,0,320,240,true,true,false));
 o::gSharedPhase.World();assert(!o::ExplicitBackdropUI(0,0,320,240,true,true,false));o::gSharedPhase.Reset();o::gSharedPhase.Backdrop();
 gDP.otherMode.depthSource=G_ZS_PRIM;assert(!o::ExplicitBackdropUI(38,132,101,182,true,true,false));gDP.otherMode.depthSource=G_ZS_PIXEL;
 gDP.otherMode.depthCompare=1;assert(!o::ExplicitBackdropUI(38,132,101,182,true,true,false));gDP.otherMode.depthCompare=0;
 o::gSharedPhase.World();assert(!o::ExplicitBackdropUI(38,132,101,182,true,true,false));o::gSharedPhase.Reset();
 std::cout<<"Explicit backdrop rows PASS:44 captured inset strips, projection independent; world/feedback/depth/source/target/partial/local-scissor negatives\n";
}
