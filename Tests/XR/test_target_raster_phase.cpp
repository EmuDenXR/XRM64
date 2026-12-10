#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){namespace o=rmgxr::overlay;_putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=320;VI.height=240;gDP.depthImageAddress=1461824;gDP.colorImage.size=G_IM_SIZ_16b;gDP.otherMode._u64=0x8cbf00504241ULL;gDP.textureImage.width=1;gDP.textureImage.format=G_IM_FMT_RGBA;gDP.textureImage.size=G_IM_SIZ_16b;gDP.scissor.ulx=8;gDP.scissor.uly=8;gDP.scissor.lrx=312;gDP.scissor.lry=232;
 const float projection[]={2.06060791f,0,0,0,0,0,1.10525513f,1,0,2.74746704f,0,0,0,0,-21.0526276f,0};std::copy(projection,projection+16,&gSP.matrix.projection[0][0]);
 unsigned tiles=0;auto poster=[&]{for(unsigned row=0;row<6;++row)for(unsigned col=0;col<4;++col){float x=32+64*col,y=32+32*row,b=row==5?207:y+32;assert(o::SharedBackdrop(x,y,x+64,b,true,false,false));++tiles;}};
 for(unsigned repeat=0;repeat<3;++repeat){o::gSharedPhase.Reset();gDP.colorImage.address=repeat%2?4040704:3887104;const auto first=o::DmaMenuScope();poster();assert(!o::gSharedPhase.BeforeTargetDepth(first));o::gSharedPhase.World();o::gSharedPhase.geometry=true;o::gSharedPhase.ObserveWorldScope(first,true);assert(!o::SharedBackdrop(16,70,80,102,true,false,false));assert(o::HudRect(16,70,80,102,true,false,false));
  gDP.colorImage.address=3733504;const auto second=o::DmaMenuScope();assert(o::gSharedPhase.BeforeTargetWorld(second));assert(!o::gSharedPhase.TargetBackground(second));poster();assert(o::gSharedPhase.TargetBackground(second));assert(!o::gSharedPhase.BeforeTargetDepth(second));o::gSharedPhase.ObserveWorldScope(second,true);assert(!o::gSharedPhase.BeforeTargetWorld(second));assert(!o::SharedBackdrop(16,70,80,102,true,false,false));assert(o::HudRect(16,70,80,102,true,false,false));
 }
 // Neither a frame-global marker alone nor an opaque screen/UI transition
 // can lend a different target its own native-camera proof.
 o::gSharedPhase.Reset();o::gSharedPhase.World();assert(!o::gSharedPhase.BeforeTargetWorld(o::DmaMenuScope()));
 auto setup=[&]{o::gSharedPhase.Reset();gDP.colorImage.address=4040704;o::gSharedPhase.World();o::gSharedPhase.ObserveWorldScope(o::DmaMenuScope(),true);gDP.colorImage.address=3733504;};
 setup();assert(!o::SharedBackdrop(32,32,96,64,true,false,true));assert(!o::SharedBackdrop(32,32,96,64,false,false,false));assert(!o::SharedBackdrop(32,32,96,64,true,true,false));
 setup();gDP.otherMode.depthCompare=1;assert(!o::SharedBackdrop(32,32,96,64,true,false,false));gDP.otherMode.depthCompare=0;gDP.otherMode.depthUpdate=1;assert(!o::SharedBackdrop(32,32,96,64,true,false,false));gDP.otherMode.depthUpdate=0;
 setup();gDP.colorImage.width=64;assert(!o::SharedBackdrop(32,32,96,64,true,false,false));gDP.colorImage.width=320;gDP.colorImage.address=gDP.depthImageAddress;assert(!o::SharedBackdrop(32,32,96,64,true,false,false));
 setup();std::fill_n(&gSP.matrix.projection[0][0],16,0);gSP.matrix.projection[0][0]=2.f/320;gSP.matrix.projection[1][1]=-2.f/240;gSP.matrix.projection[3][0]=-1;gSP.matrix.projection[3][1]=1;gSP.matrix.projection[3][3]=1;
 assert(!o::SharedBackdrop(32,32,96,64,true,false,false));assert(o::SharedBackdrop(0,0,320,16,true,false,false));assert(o::SharedBackdrop(32,32,96,64,true,false,false)); // Its OWN full-width row, never another target's background.
 setup();for(unsigned i=1;i<8;++i)o::gSharedPhase.ObserveWorldScope(1000+i,true);assert(!o::gSharedPhase.BeforeTargetWorld(o::DmaMenuScope()));
 o::gSharedPhase.Reset();assert(!o::gSharedPhase.BeforeTargetWorld(o::DmaMenuScope()));assert(!o::gSharedPhase.TargetBackground(o::DmaMenuScope()));
 std::cout<<"Target raster phase PASS: "<<tiles<<" captured poster tiles across repeated two-target VI scenes; own-target late HUD, native-proof, pixel-UI ownership, depth/feedback/explicit/auxiliary/overflow/reset negatives\n";
}
