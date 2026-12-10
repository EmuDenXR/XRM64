#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){
 using namespace rmgxr::overlay;_putenv_s("RMG_XR_SHARED_2D","1");
 VI.width=gDP.colorImage.width=480;VI.height=360;gDP.colorImage.address=6637056;gDP.depthImageAddress=7340032;gDP.otherMode._u64=0x2c1f00504240ULL;
 gSP.matrix.projection[0][0]=-1.75337219f;gSP.matrix.projection[1][1]=2.33782959f;gSP.matrix.projection[2][3]=-1;gSP.matrix.projection[3][1]=-478.790405f;
 assert(!SharedCanvasFill(171,48,309,73));gSharedPhase.background=true;assert(SharedCanvasFill(171,48,309,73));
 assert(SharedCanvasFill(171,48,309,49)&&SharedCanvasFill(171,73,309,74));assert(!SharedCanvasFill(309,48,309,73));
 gSharedPhase.World();assert(!SharedCanvasFill(171,48,309,73));gSharedPhase.Reset();gSharedPhase.background=true;
 gDP.otherMode.depthCompare=1;assert(!SharedCanvasFill(171,48,309,73));gDP.otherMode.depthCompare=0;
 gDP.otherMode.depthUpdate=1;assert(!SharedCanvasFill(171,48,309,73));gDP.otherMode.depthUpdate=0;
 gDP.colorImage.address=gDP.depthImageAddress;assert(!SharedCanvasFill(171,48,309,73));gDP.colorImage.address=6637056;
 assert(!SharedCanvasFill(0,0,480,360)&&!SharedCanvasFill(-1,48,309,73)&&!SharedCanvasFill(NAN,48,309,73));
 std::cout<<"Shared canvas fill PASS: captured menu highlight and edge rows share established raster plane; unknown/world/depth/target/degenerate/clear/bounds/nonfinite guards\n";

 _putenv_s("RMG_XR_LEGACY_2D","0");
 VI.width=gDP.colorImage.width=320;
 VI.height=240;
 gDP.colorImage.address=2097152;
 gDP.colorImage.size=G_IM_SIZ_16b;
 gDP.depthImageAddress=1024;
 gDP.scissor.ulx=12;
 gDP.scissor.uly=16;
 gDP.scissor.lrx=308;
 gDP.scissor.lry=224;
 const auto armEnergyMeter = [&] {
  gSharedPhase.Reset();
  gSharedPhase.World();
  gSharedPhase.ObserveWorldScope(DmaMenuScope(),true);
  gDP.otherMode._u64=0x203c3f00000001ULL;
  assert(HudRect(220,20,292,36,true,false,false));
  ObserveHudMeterArtwork(220,20,292,36,true);
  ObserveHudMeterArtwork(66,20,82,32,true);
  ObserveHudMeterArtwork(66,34,74,46,true);
  ObserveHudMeterArtwork(74,34,82,46,true);
  ObserveHudMeterArtwork(82,34,90,46,true);
  gDP.otherMode._u64=0x303c3f00000000ULL;
  gDP.fillColor.color=0x98019801;
 };
 armEnergyMeter();
 const u32 rows[]={0x98019801,0xd801d801,0xf801f801,0xd801e001,0x98019801};
 for(int i=0;i<5;++i){
  gDP.fillColor.color=rows[i];
  assert(!HudFillRect(222,28+i,290,29+i));
  assert(HudMeterFill(222,28+i,290,29+i,false));
 }
 assert(HudMeterFill(222,28,224,29,false));
 assert(!HudMeterFill(222,28,290,29,true));
 assert(!HudMeterFill(220,28,290,29,false));
 assert(!HudMeterFill(222,28,290,34,false));
 armEnergyMeter();
 gDP.fillColor.color=0xf801f800;
 assert(!HudMeterFill(222,28,290,29,false));
 gDP.fillColor.color=rows[0];
 --gDP.scissor.lrx;
 assert(!HudMeterFill(222,28,290,29,false));
 ++gDP.scissor.lrx;
 ++gDP.colorImage.address;
 assert(!HudMeterFill(222,28,290,29,false));
 --gDP.colorImage.address;
 gDP.otherMode.depthCompare=1;
 assert(!HudMeterFill(222,28,290,29,false));
 gDP.otherMode.depthCompare=0;
 gSharedPhase.World();
 assert(!HudMeterFill(222,28,290,29,false));
 armEnergyMeter();
 for(int i=0;i<8;++i) ObserveHudMeterArtwork(66,20,82,32,false);
 assert(!HudMeterFill(222,28,290,29,false));
 armEnergyMeter();
 gSharedPhase.Reset();
 assert(!HudMeterFill(222,28,290,29,false));
 std::cout<<"F-Zero X energy meter PASS: captured fill rows, partial charge, and clear, depth, clip, target and lifetime guards\n";
}
