#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){
 namespace o=rmgxr::overlay;_putenv_s("RMG_XR_SHARED_2D","1");VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=1;gDP.depthImageAddress=2;
 gDP.scissor.ulx=gDP.scissor.uly=10;gDP.scissor.lrx=310;gDP.scissor.lry=230;
 o::gSharedPhase.WorldScissor(1,{10,10,310,182});o::gSharedPhase.World();
 // Actual captured dialogue box rows, COPY cycle, then text1-cycle.
 gDP.otherMode.cycleType=G_CYC_COPY;
 for(int y=182;y<230;y+=6)assert(o::ExplicitBackdropUI(10,y,310,y+6,true,true,false));
 gDP.otherMode.cycleType=G_CYC_1CYCLE;assert(o::ExplicitBackdropUI(41,186,216,219,true,true,false));assert(!o::gSharedPhase.PureRaster());
 assert(!o::ExplicitBackdropUI(41,170,216,219,true,true,false));
 assert(!o::ExplicitBackdropUI(41,100,216,150,true,true,false));
 assert(!o::ExplicitBackdropUI(41,186,216,219,true,true,true));
 gDP.otherMode.depthSource=G_ZS_PRIM;assert(!o::ExplicitBackdropUI(41,186,216,219,true,true,false));gDP.otherMode.depthSource=G_ZS_PIXEL;
 gDP.otherMode.depthCompare=1;assert(!o::ExplicitBackdropUI(41,186,216,219,true,true,false));gDP.otherMode.depthCompare=0;
 o::gSharedPhase.WorldScissor(1,{10,10,310,230});assert(!o::ExplicitBackdropUI(41,186,216,219,true,true,false));
 o::gSharedPhase.Reset();assert(!o::ExplicitBackdropUI(41,186,216,219,true,true,false));
 o::gSharedPhase.WorldScissor(1,{10,10,310,182});o::gSharedPhase.WorldScissor(3,{10,10,310,182});o::gSharedPhase.World();assert(!o::ExplicitBackdropUI(41,186,216,219,true,true,false));
 // Captured alpha-tested screen words overlapping a full world raster.
 o::gSharedPhase.Reset();o::gSharedPhase.WorldScissor(1,{10,10,310,230});o::gSharedPhase.World();gDP.otherMode.alphaCompare=G_AC_THRESHOLD;
 for(auto b:{std::array<float,4>{137,183,231,202},std::array<float,4>{89,167,127,180},std::array<float,4>{88,180,231,183},std::array<float,4>{128,167,141,179}})
  assert(o::ExplicitBackdropUI(b[0],b[1],b[2],b[3],true,true,false));
 assert(!o::gSharedPhase.PureRaster());gDP.otherMode.alphaCompare=G_AC_NONE;assert(!o::ExplicitBackdropUI(137,183,231,202,true,true,false));
 gDP.otherMode.alphaCompare=G_AC_THRESHOLD;gDP.otherMode.depthUpdate=1;assert(!o::ExplicitBackdropUI(137,183,231,202,true,true,false));gDP.otherMode.depthUpdate=0;
 gDP.otherMode.depthSource=G_ZS_PRIM;assert(!o::ExplicitBackdropUI(137,183,231,202,true,true,false));gDP.otherMode.depthSource=G_ZS_PIXEL;
 assert(!o::ExplicitBackdropUI(137,183,231,202,true,true,true));assert(!o::ExplicitBackdropUI(0,0,320,240,true,true,false));
 std::cout<<"Reserved UI band PASS: actual bottom dialogue COPY rows+text, geometry remains native; overlapping/full-world/feedback/depth/primitive/reset/target negatives\n";
}
