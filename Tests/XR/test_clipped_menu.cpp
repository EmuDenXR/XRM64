#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;
int main(){_putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=1048576;gDP.depthImageAddress=0;gDP.scissor.ulx=8;gDP.scissor.uly=6;gDP.scissor.lrx=311;gDP.scissor.lry=233;gDP.otherMode._u64=0x80ac3f00553048ULL;
 const float projection[]={2.79902649f,0.0f,0.0f,0.0f,0.0f,3.73204041f,0.0f,0.0f,0.0f,0.0f,-1.02018738f,-1.0f,0.0f,0.0f,616.146973f,1000.0f};std::copy(projection,projection+16,&gSP.matrix.projection[0][0]);
 const float words[][4]={
{43.0f,40.0f,399.25f,68.5f},
{43.0f,68.5f,399.25f,83.0f},
{39.0f,81.0f,362.75f,107.0f},
{39.0f,107.0f,362.75f,120.0f},
{41.75f,121.75f,329.75f,152.75f},
{41.75f,152.75f,329.75f,161.0f},
{43.0f,163.0f,366.75f,189.0f},
{43.0f,189.0f,366.75f,202.0f},
};
unsigned checks=0;
 for(const auto&b:words){o::gSharedPhase.Reset();assert(!o::HudRect(b[0],b[1],b[2],b[3],true,false,false));o::gSharedPhase.Backdrop();assert(o::HudRect(b[0],b[1],b[2],b[3],true,false,false));++checks;}
 gDP.otherMode.depthCompare=1;assert(!o::HudRect(43,40,399.25,68.5,true,false,false));++checks;gDP.otherMode.depthCompare=0;gDP.otherMode.depthUpdate=1;assert(!o::HudRect(43,40,399.25,68.5,true,false,false));++checks;gDP.otherMode.depthUpdate=0;
 assert(!o::HudRect(43,40,399.25,68.5,true,false,true));++checks;assert(!o::HudRect(43,40,399.25,68.5,true,true,false));++checks;
 gDP.colorImage.width=160;assert(!o::HudRect(43,40,399.25,68.5,true,false,false));++checks;gDP.colorImage.width=320;
 assert(!o::HudRect(321,40,399.25,68.5,true,false,false));++checks;gDP.scissor.ulx=40;assert(!o::HudRect(43,40,399.25,68.5,true,false,false));++checks;gDP.scissor.ulx=8;o::gSharedPhase.Reset();assert(!o::HudRect(43,40,399.25,68.5,true,false,false));++checks;
 const float worldWords[][4]={
{45.0f,154.0f,361.75f,158.0f},
{45.0f,158.0f,361.75f,162.0f},
{45.0f,162.0f,361.75f,166.0f},
{45.0f,166.0f,361.75f,170.0f},
{45.0f,170.0f,361.75f,173.0f},
{36.0f,100.0f,419.75f,104.75f},
{36.0f,104.75f,419.75f,109.5f},
{36.0f,109.5f,419.75f,114.25f},
{36.0f,114.25f,419.75f,119.0f},
{46.0f,60.0f,362.75f,63.0f},
{46.0f,63.0f,362.75f,66.0f},
{46.0f,66.0f,362.75f,69.0f},
{46.0f,69.0f,362.75f,72.0f},
{46.0f,72.0f,362.75f,74.25f},
{55.0f,80.0f,400.5f,83.0f},
{55.0f,83.0f,400.5f,86.0f},
{55.0f,86.0f,400.5f,89.0f},
{55.0f,89.0f,400.5f,92.0f},
{55.0f,92.0f,400.5f,94.25f},
};
 o::gSharedPhase.Reset();o::gSharedPhase.World();gDP.colorImage.address=1202176;
 for(const auto&b:worldWords){assert(o::HudRect(b[0],b[1],b[2],b[3],true,false,false));++checks;}
 gDP.scissor.ulx=40;assert(!o::HudRect(45,154,361.75,158,true,false,false));++checks;gDP.scissor.ulx=8;
 gDP.otherMode.depthUpdate=1;assert(!o::HudRect(45,154,361.75,158,true,false,false));++checks;gDP.otherMode.depthUpdate=0;
 assert(!o::HudRect(45,154,361.75,158,true,false,true));++checks;
 std::cout<<checks<<" clipped pre-world menu checks PASS:8captured word rows, original inset scissor, stale nonstandard camera, depth/feedback/target/background/offscreen/reset guards\n";
}
