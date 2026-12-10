#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){
 namespace o=rmgxr::overlay;_putenv_s("RMG_XR_SHARED_2D","1");
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=4040704;gDP.depthImageAddress=1233408;gDP.colorImage.size=G_IM_SIZ_16b;
 gDP.otherMode.cycleType=G_CYC_FILL;gDP.fillColor.color=0xffffffff;gDP.rectColor.a=1;
 gDP.scissor.ulx=gDP.scissor.uly=10;gDP.scissor.lrx=310;gDP.scissor.lry=230;
 assert(!o::ObserveCanvasClear(10,10,150,150,0xfffcfffc));
 gDP.colorImage.address=gDP.depthImageAddress;assert(!o::ObserveCanvasClear(10,10,310,230,0xfffcfffc));gDP.colorImage.address=4040704;
 assert(o::ObserveCanvasClear(10,10,310,230,0xfffcfffc)&&!o::gSharedPhase.PureRaster());
 gDP.otherMode.cycleType=G_CYC_1CYCLE;
 for(auto b:{std::array<float,4>{56,80,263,111},std::array<float,4>{139,97,234,112},std::array<float,4>{55,117,150,145},std::array<float,4>{169,117,264,146}})
  assert(o::ExplicitBackdropUI(b[0],b[1],b[2],b[3],true,true,false));
 assert(o::gSharedPhase.PureRaster());
 o::gSharedPhase.geometry=true;assert(!o::gSharedPhase.PureRaster());o::gSharedPhase.geometry=false;o::gSharedPhase.World();assert(!o::gSharedPhase.PureRaster());o::gSharedPhase.Reset();assert(!o::gSharedPhase.PureRaster());
 // Mario Golf capture: complete raster UI alternating with clear/copy updates.
 // Test presentation separately from classification: partial evidence must not
 // promote an unknown screen, nor demote an established menu.
 assert(!o::gSharedPhase.PresentationMenu(false));
 bool presented=false;unsigned oldTransitions=0,newTransitions=0;bool old=false;
 for(unsigned frame=0;frame<64;++frame){
  o::gSharedPhase.Reset();o::gSharedPhase.canvasClear=true;
  if(frame%2==0)o::gSharedPhase.retainedMenu=true;
  const bool candidate=o::gSharedPhase.PureRaster();const bool next=o::gSharedPhase.PresentationMenu(presented);
  oldTransitions+=candidate!=old;newTransitions+=next!=presented;old=candidate;presented=next;assert(presented);
 }
 assert(oldTransitions==64&&newTransitions==1);
 std::cout<<"Menu presentation continuity PASS: 64 alternating raster boundaries, 64 old switches -> 1 establishment; world/geometry exits immediately\n";
 o::gSharedPhase.Reset();assert(o::gSharedPhase.PresentationMenu(presented));
 o::gSharedPhase.explicitUi=true;assert(o::gSharedPhase.PresentationMenu(presented));
 o::gSharedPhase.geometry=true;assert(!o::gSharedPhase.PresentationMenu(presented));
 o::gSharedPhase.geometry=false;o::gSharedPhase.world=true;assert(!o::gSharedPhase.PresentationMenu(presented,true));
 o::gSharedPhase.Reset();assert(!o::gSharedPhase.PresentationMenu(false));assert(o::gSharedPhase.PresentationMenu(false,true));o::gSharedPhase.Reset();
 o::gSharedPhase.Backdrop();o::gSharedPhase.explicitUi=true;assert(!o::gSharedPhase.PureRaster());o::gSharedPhase.Reset();
 gDP.otherMode.cycleType=G_CYC_FILL;gDP.rectColor.a=.5;assert(!o::ObserveCanvasClear(10,10,310,230,0xfffcfffc));gDP.rectColor.a=1;
 gDP.fillColor.color=0x11112222;assert(!o::ObserveCanvasClear(10,10,310,230,0xfffcfffc));gDP.fillColor.color=0xffffffff;
 gDP.scissor.uly=38;gDP.scissor.lry=202;assert(!o::ObserveCanvasClear(10,38,310,202,0xfffcfffc));
 std::cout<<"Pure raster menu PASS: captured inset main clear+explicit sprites; no unproved flat promotion, any geometry/world rejects, depth/partial/pattern/alpha/local negatives\n";
}
