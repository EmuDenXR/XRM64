#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;
int main(){_putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=154624;gDP.depthImageAddress=1048576;gSP.texture.on=1;gSP.textureTile[0]=&gDP.tiles[0];gDP.tiles[0].textureMode=TEXTUREMODE_NORMAL;gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=152;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;gSP.viewport.vscale[2]=gSP.viewport.vtrans[2]=.499023438f;gDP.scissor.ulx=gDP.scissor.uly=8;gDP.scissor.lrx=296;gDP.scissor.lry=232;
 const float p[]={-.507565856f,.333941609f,.357548565f,.356292725f,-.701685667f,-.241559595f,-.258637011f,-.257728577f,0,.761652708f,-.238799572f,-.237960815f,2574.67944f,-943.681641f,-403.143677f,-391.745148f};std::copy(p,p+16,&gSP.matrix.projection[0][0]);unsigned checks=0;
gDP.otherMode._u64=0x2c4f0055307dULL;gSP.geometryMode=8388609;gDP.primDepth.z=0;assert(o::PrimitiveForegroundRect(24.0f,188.0f,72.0f,220.0f,false));assert(o::HudRect(24.0f,188.0f,72.0f,220.0f,true,true,false));assert(!o::SharedBackdrop(24.0f,188.0f,72.0f,220.0f,true,true,false));++checks;
gDP.otherMode._u64=0x2c4f0055307dULL;gSP.geometryMode=8388609;gDP.primDepth.z=0;assert(o::PrimitiveForegroundRect(72.0f,188.0f,120.0f,220.0f,false));assert(o::HudRect(72.0f,188.0f,120.0f,220.0f,true,true,false));assert(!o::SharedBackdrop(72.0f,188.0f,120.0f,220.0f,true,true,false));++checks;
gDP.otherMode._u64=0xc4f0f0a700dULL;gSP.geometryMode=8388609;gDP.primDepth.z=0;assert(o::PrimitiveForegroundRect(35.0f,205.0f,47.0f,216.0f,false));assert(o::HudRect(35.0f,205.0f,47.0f,216.0f,true,true,false));assert(!o::SharedBackdrop(35.0f,205.0f,47.0f,216.0f,true,true,false));++checks;
gDP.otherMode._u64=0xc4f0f0a700dULL;gSP.geometryMode=8388609;gDP.primDepth.z=0;assert(o::PrimitiveForegroundRect(29.0f,192.0f,41.0f,203.0f,false));assert(o::HudRect(29.0f,192.0f,41.0f,203.0f,true,true,false));assert(!o::SharedBackdrop(29.0f,192.0f,41.0f,203.0f,true,true,false));++checks;
gDP.otherMode._u64=0x2c4f00504244ULL;gSP.geometryMode=8388609;gDP.primDepth.z=0;assert(o::PrimitiveForegroundRect(45.0f,197.0f,93.0f,202.0f,false));assert(o::HudRect(45.0f,197.0f,93.0f,202.0f,true,true,false));assert(!o::SharedBackdrop(45.0f,197.0f,93.0f,202.0f,true,true,false));++checks;
gDP.otherMode._u64=0x22c4f00552224ULL;gSP.geometryMode=517;gDP.primDepth.z=0;assert(o::PrimitiveForegroundRect(262.0f,194.0f,278.0f,210.0f,false));assert(o::HudRect(262.0f,194.0f,278.0f,210.0f,true,true,false));assert(!o::SharedBackdrop(262.0f,194.0f,278.0f,210.0f,true,true,false));++checks;
gDP.otherMode._u64=0x22c4f00504244ULL;gSP.geometryMode=517;gDP.primDepth.z=0;assert(o::PrimitiveForegroundRect(23.0f,186.0f,117.0f,221.0f,false));assert(o::HudFillRect(23.0f,186.0f,117.0f,221.0f));++checks;
gDP.otherMode._u64=0x102c4f0c19307dULL;gSP.geometryMode=1;gDP.primDepth.z=0.988739014f;o::gSharedPhase.Reset();assert(!o::PrimitiveForegroundRect(217.0f,46.25f,228.25f,57.25f,false));assert(o::PrimitiveDepthWorldRect(217.0f,46.25f,228.25f,57.25f,true,false,false));++checks;
gDP.otherMode._u64=0x102c4f0c19307dULL;gSP.geometryMode=1;gDP.primDepth.z=0.989776611f;o::gSharedPhase.Reset();assert(!o::PrimitiveForegroundRect(194.75f,39.25f,206.25f,50.5f,false));assert(o::PrimitiveDepthWorldRect(194.75f,39.25f,206.25f,50.5f,true,false,false));++checks;
gDP.otherMode._u64=0x102c4f0c19307dULL;gSP.geometryMode=1;gDP.primDepth.z=0.988098145f;o::gSharedPhase.Reset();assert(!o::PrimitiveForegroundRect(92.75f,48.5f,104.5f,60.25f,false));assert(o::PrimitiveDepthWorldRect(92.75f,48.5f,104.5f,60.25f,true,false,false));++checks;
gDP.otherMode._u64=0x102c4f0c19307dULL;gSP.geometryMode=1;gDP.primDepth.z=0.991088867f;o::gSharedPhase.Reset();assert(!o::PrimitiveForegroundRect(176.75f,7.5f,184.25f,15.0f,false));assert(o::PrimitiveDepthWorldRect(176.75f,7.5f,184.25f,15.0f,true,false,false));++checks;
gDP.otherMode._u64=0x102c4f0c19307dULL;gSP.geometryMode=1;gDP.primDepth.z=0.989349365f;o::gSharedPhase.Reset();assert(!o::PrimitiveForegroundRect(14.75f,0.0f,24.0f,9.0f,false));assert(o::PrimitiveDepthWorldRect(14.75f,0.0f,24.0f,9.0f,true,false,false));++checks;
 gDP.primDepth.z=0;gDP.otherMode._u64=0x2c4f00504244ULL;assert(!o::PrimitiveForegroundRect(5,5,10,10,false));++checks;
 gDP.primDepth.z=0;gDP.otherMode._u64=0x2c4f0055307dULL;gSP.geometryMode=8388609;
 assert(!o::PrimitiveForegroundRect(24,188,72,220,true));++checks;
 gDP.primDepth.z=.5f;assert(!o::PrimitiveForegroundRect(24,188,72,220,false));++checks;gDP.primDepth.z=0;
 gSP.viewport.vscale[2]=0;assert(!o::PrimitiveForegroundRect(24,188,72,220,false));++checks;gSP.viewport.vscale[2]=.499023438f;
 gDP.depthImageAddress=gDP.colorImage.address;assert(!o::PrimitiveForegroundRect(24,188,72,220,false));++checks;
 std::cout<<checks<<" primitive depth split checks PASS: captured HUD sentinel0 and5genuine pre-world depth sprites; feedback/depth/viewport/target guards\n";
}
