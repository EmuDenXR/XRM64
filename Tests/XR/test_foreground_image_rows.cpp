#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){namespace o=rmgxr::overlay;_putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=2250752;gDP.depthImageAddress=1943552;gSP.geometryMode=517;gSP.texture.on=1;gDP.textureImage.format=G_IM_FMT_RGBA;gDP.otherMode._u64=0xc3f00504a55ULL;gDP.primDepth.z=0;
 const float lens[]={1.81065369f,0,0,0,0,2.41419983f,0,0,0,0,1.00802612f,1,0,0,-200.803207f,0};std::copy_n(lens,16,&gSP.matrix.projection[0][0]);gSP.viewport.vscale[2]=gSP.viewport.vtrans[2]=.499023438f;gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;o::gSharedPhase.World();
 for(unsigned row=0;row<40;++row){assert(o::HudRect(0,row*6,328,(row+1)*6,true,false,false));assert(!o::SharedBackdrop(0,row*6,328,(row+1)*6,true,false,false));}
 gDP.otherMode._u64=0xc3f00552231ULL;gDP.combine.mux=0x39fffffffffdf6fbULL;gDP.primColor.r=gDP.primColor.g=gDP.primColor.b=0;gDP.primColor.a=1;
 assert(o::HudFillRect(0,0,319,30));assert(o::HudFillRect(0,210,319,239));
 gDP.primColor.a=.5f;assert(!o::HudFillRect(0,0,319,30));gDP.primColor.a=1;gDP.colorImage.address+=153600;assert(!o::HudFillRect(0,0,319,30));gDP.colorImage.address-=153600;
 o::gSharedPhase.Reset();assert(!o::HudFillRect(0,0,319,30));
 gDP.otherMode._u64=0xc3f00504a55ULL;assert(!o::HudRect(0,0,336,6,true,false,false));assert(!o::HudRect(0,0,328,80,true,false,false));assert(!o::HudRect(0,0,328,6,true,false,true));
 gDP.primDepth.z=.5f;assert(!o::HudRect(0,0,328,6,true,false,false));gDP.primDepth.z=0;
 gDP.colorImage.width=64;assert(!o::HudRect(0,0,328,6,true,false,false));gDP.colorImage.width=320;
 assert(o::HudRect(0,0,328,6,true,false,false));gDP.otherMode._u64=0xc3f00552231ULL;assert(!o::HudFillRect(0,210,319,239));
 std::cout<<"Foreground image rows PASS:40 captured328x6 near-depth strips and2late solid masks shareHUD; overscan/height/feedback/nonnear/auxiliary/unproved/incomplete/scope/alpha negatives\n";
}
