#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){
 namespace o=rmgxr::overlay;
 _putenv_s("RMG_XR_SHARED_2D","1");VI.width=416;VI.height=220;
 gDP.colorImage.width=416;gDP.colorImage.address=1;gDP.depthImageAddress=2;
 gDP.otherMode.cycleType=G_CYC_1CYCLE;gDP.otherMode.depthSource=G_ZS_PIXEL;
 gDP.scissor.lrx=416;gDP.scissor.lry=170;
 o::gSharedPhase.WorldScissor(1,{0,0,416,170});o::gSharedPhase.World();
 // Captured full-width parchment cap, stretched middle, lower cap. The
 // positive world scissor proof admits the middle without broadening early images.
 for(auto r:{std::array<float,4>{0,5,416,13},{0,13,416,162},{0,162,416,170}})
  assert(o::HudRect(r[0],r[1],r[2],r[3],true,false,false));
 assert(!o::HudRect(0,13,416,162,true,true,false));
 assert(!o::HudRect(0,13,416,162,true,false,true));
 gDP.otherMode.depthCompare=1;assert(!o::HudRect(0,13,416,162,true,false,false));
 gDP.scissor.lry=220;gDP.otherMode.alphaCompare=G_AC_THRESHOLD;
 // Actual inventory strips outside the game's 170-line world viewport,
 // with read-only pixel depth and a final source-scissored overscan row.
 for(float y=170;y<220;y+=4)assert(o::HudRect(0,y,412.75f,y+4.75f,true,false,false));
 assert(!o::HudRect(0,169,412.75f,174,true,false,false));
 gDP.otherMode.depthUpdate=1;assert(!o::HudRect(0,170,412.75f,175,true,false,false));gDP.otherMode.depthUpdate=0;
 gDP.otherMode.depthSource=G_ZS_PRIM;assert(!o::HudRect(0,170,412.75f,175,true,false,false));gDP.otherMode.depthSource=G_ZS_PIXEL;
 gDP.otherMode.alphaCompare=G_AC_NONE;assert(!o::HudRect(0,170,412.75f,175,true,false,false));gDP.otherMode.alphaCompare=G_AC_THRESHOLD;
 gDP.colorImage.address=3;assert(!o::HudRect(0,170,412.75f,175,true,false,false));gDP.colorImage.address=1;
 o::gSharedPhase.Reset();assert(!o::HudRect(0,170,412.75f,175,true,false,false));
 gDP.otherMode.depthCompare=0;gDP.scissor.lry=170;assert(!o::HudRect(0,13,416,162,true,false,false));
 std::cout<<"World aperture UI PASS: captured parchment pieces and read-only reserved inventory rows; source target/depth/mask/background/epoch negatives\n";
}
