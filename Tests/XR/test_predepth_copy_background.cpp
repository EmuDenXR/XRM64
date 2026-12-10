#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){
 namespace o=rmgxr::overlay;_putenv_s("RMG_XR_SHARED_2D","1");
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=0x200000;gDP.depthImageAddress=0x100000;gDP.colorImage.size=G_IM_SIZ_16b;
 gDP.scissor.ulx=gDP.scissor.uly=8;gDP.scissor.lrx=312;gDP.scissor.lry=232;gDP.otherMode.cycleType=G_CYC_COPY;gDP.otherMode.alphaCompare=G_AC_THRESHOLD;
 const auto setup=[] {o::gSharedPhase.Reset();o::gSharedPhase.World();o::gSharedPhase.geometry=true;o::gSharedPhase.ObserveWorldScope(o::DmaMenuScope(),false);};
 const auto row=[](float y,float bottom,float left=8,float right=312,bool feedback=false){float uv[]={87.84375f,0,87.84375f+right-left,0,87.84375f,bottom-y,87.84375f+right-left,bottom-y};return o::PreDepthCopyBackdrop(left,y,right,bottom,true,false,feedback,uv);};
 unsigned accepted=0;
 for(float horizon:{67.f,89.f}){setup();for(unsigned i=0;i<15;++i){assert(row(horizon+i*4,horizon+(i+1)*4));++accepted;}assert(row(horizon+60,233));++accepted;assert(!row(192,200,8,168));}
 setup();o::gSharedPhase.depthWorld=true;o::gSharedPhase.ObserveWorldScope(o::DmaMenuScope(),true);assert(!row(67,71)); // Real character/scene already rendered.
 setup();o::gSharedPhase.geometry=false;assert(!row(67,71));
 setup();o::gSharedPhase.world=false;assert(!row(67,71)); // Menu's early sprites do not inherit this route.
 setup();assert(!row(67,71,8,312,true));assert(!row(67,71,40,280));assert(!row(24,220));
 setup();assert(row(8,233));assert(row(8,232)); // Single full visible COPY, captured gray backdrop.
 setup();float capturedFull[]={-109.375f,33,194.625f,33,-109.375f,258,194.625f,258};assert(o::PreDepthCopyBackdrop(8,8,312,233,true,false,false,capturedFull));
 setup();for(float bottom:{1002.f,1006.f,1010.f,1014.f}){float uv[]={-109.375f,1036-bottom,194.625f,1036-bottom,-109.375f,1028,194.625f,1028};assert(o::PreDepthCopyBackdrop(8,8,312,bottom,true,false,false,uv));}
 setup();assert(!row(8,2048));assert(!row(8,1002,8,312,true));
 setup();o::gSharedPhase.depthWorld=true;o::gSharedPhase.ObserveWorldScope(o::DmaMenuScope(),true);assert(!row(8,1002));assert(!row(8,233));
 setup();gDP.otherMode.cycleType=G_CYC_1CYCLE;assert(!row(8,233));gDP.otherMode.cycleType=G_CYC_COPY;
 setup();assert(!row(8,233,8,312,true));
 setup();gDP.otherMode.cycleType=G_CYC_1CYCLE;assert(!row(67,71));gDP.otherMode.cycleType=G_CYC_COPY;
 for(unsigned depth:{1u,2u}){setup();gDP.otherMode.depthCompare=depth==1;gDP.otherMode.depthUpdate=depth==2;assert(!row(67,71));}gDP.otherMode.depthCompare=gDP.otherMode.depthUpdate=0;
 setup();gDP.colorImage.address=gDP.depthImageAddress;assert(!row(67,71));gDP.colorImage.address=0x200000;
 setup();float scaled[]={0,0,608,0,0,8,608,8};assert(!o::PreDepthCopyBackdrop(8,67,312,71,true,false,false,scaled));
 setup();assert(row(67,71));o::gSharedPhase.Reset();assert(!o::gSharedPhase.depthWorld&&!o::gSharedPhase.preDepthCopyActive);o::gSharedPhase.World();o::gSharedPhase.geometry=true;assert(!row(71,233));
 setup();assert(row(67,71));gDP.colorImage.address+=0x1000;assert(!row(71,233));gDP.colorImage.address=0x200000;
 setup();assert(row(67,71));gDP.scissor.lrx=250;assert(!row(71,75));gDP.scissor.lrx=312;
 setup();float bad[]={NAN,0,304,0,0,4,304,4};assert(!o::PreDepthCopyBackdrop(8,67,312,71,true,false,false,bad));
 // Captured transition: completed color A's world, then color B's native
 // sky before its depth-writing course. A must not poison B's COPY backdrop.
 setup();const auto firstTarget=gDP.colorImage.address;
 o::gSharedPhase.depthWorld=true;o::gSharedPhase.ObserveWorldScope(o::DmaMenuScope(),true);
 assert(!row(81,85));gDP.colorImage.address+=0x10000;
 assert(!row(81,85)); // A new target needs its own native-world observation.
 o::gSharedPhase.ObserveWorldScope(o::DmaMenuScope(),false);
 float capturedTransition[]={-737.4375f,0,-433.4375f,0,-737.4375f,4,-433.4375f,4};
 assert(o::PreDepthCopyBackdrop(8,81,312,85,true,false,false,capturedTransition));assert(row(85,89));assert(row(89,233));
 o::gSharedPhase.ObserveWorldScope(o::DmaMenuScope(),true);
 assert(!row(81,85)); // Same target's later HUD/fades cannot inherit the sky.
 gDP.colorImage.address=firstTarget;assert(!row(81,85));
 o::gSharedPhase.ObserveWorldScope(o::DmaMenuScope(),false);assert(!row(81,85)); // Depth evidence is monotonic.
 setup();for(unsigned i=0;i<8;++i){gDP.colorImage.address=firstTarget+i*0x1000;o::gSharedPhase.ObserveWorldScope(o::DmaMenuScope(),false);}
 gDP.colorImage.address=firstTarget+8*0x1000;o::gSharedPhase.ObserveWorldScope(o::DmaMenuScope(),false);assert(!row(81,85));
 o::gSharedPhase.Reset();assert(!o::gSharedPhase.BeforeTargetDepth(o::DmaMenuScope()));gDP.colorImage.address=firstTarget;
 std::cout<<"Pre-depth COPY background PASS: "<<accepted<<" captured horizon rows/tails retain alpha/UV; no menu/late HUD/fade/feedback/producer/depth/scaled/local/panel inheritance; frame/target reset and independent depth scopes, monotonic depth evidence, bounded unknown-target rejection\n";
}
