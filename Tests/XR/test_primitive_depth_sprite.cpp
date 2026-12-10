#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=598064;gDP.depthImageAddress=1072;o::gSharedPhase.World();
 gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;gSP.viewport.vscale[2]=gSP.viewport.vtrans[2]=511.f/1024;
 gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;
 const float projection[]={-0.87007302f,0.447910398f,0.865722418f,0.857116699f,0.f,2.35953259f,-0.213687271f,-0.21156311f,1.5878861f,0.245413199f,0.474365681f,0.469650269f,-1047.48376f,-103.372002f,-453.144104f,-436.699219f};std::copy(projection,projection+16,&gSP.matrix.projection[0][0]);
 unsigned checks=0;
 gDP.otherMode._u64=0x102cffc411307cULL;gDP.primDepth.z=0.990600586f;assert(o::PrimitiveDepthWorldRect(249.75,17,251.75,19.25,true,false,false));++checks;
 gDP.otherMode._u64=0x102cffc411307cULL;gDP.primDepth.z=0.990539551f;assert(o::PrimitiveDepthWorldRect(249.5,17.75,250.25,19,true,false,false));++checks;
 gDP.otherMode._u64=0x102cffc411307cULL;gDP.primDepth.z=0.990509033f;assert(o::PrimitiveDepthWorldRect(250.25,17.75,251,19,true,false,false));++checks;
 gDP.otherMode._u64=0x102cffc4104b54ULL;gDP.primDepth.z=0.946777344f;assert(o::PrimitiveDepthWorldRect(130.5,65,167.75,108.25,true,false,false));++checks;
 gDP.otherMode._u64=0x102cffc4104b54ULL;gDP.primDepth.z=0.945251465f;assert(o::PrimitiveDepthWorldRect(121.25,103.75,148.25,130.75,true,false,false));++checks;
 gDP.otherMode._u64=0x102cffc4104b54ULL;gDP.primDepth.z=0.94833374f;assert(o::PrimitiveDepthWorldRect(155.5,96,181,121.5,true,false,false));++checks;
 gDP.otherMode._u64=0x102cffc4104b54ULL;gDP.primDepth.z=0.949981689f;assert(o::PrimitiveDepthWorldRect(134.75,90.25,159.5,115,true,false,false));++checks;
 gDP.otherMode._u64=0x102cffc4104b54ULL;gDP.primDepth.z=0.946228027f;assert(o::PrimitiveDepthWorldRect(132.75,89,159.5,115.75,true,false,false));++checks;
 gDP.otherMode._u64=0x102cffc4104b54ULL;gDP.primDepth.z=0.946868896f;assert(o::PrimitiveDepthWorldRect(137,86.5,163.25,112.75,true,false,false));++checks;

 const auto savedSP=gSP;const auto savedDP=gDP;const auto reset=[&]{gSP=savedSP;gDP=savedDP;o::gSharedPhase.World();};
 const auto eligible=[&]{return o::PrimitiveDepthWorldRect(130.5,65,167.75,108.25,true,false,false);};
 gDP.otherMode.depthSource=G_ZS_PIXEL;assert(!eligible());++checks;reset();
 gDP.otherMode.depthCompare=0;assert(!eligible());++checks;reset();
 o::gSharedPhase.Reset();assert(eligible());++checks;reset();
 gDP.colorImage.address=gDP.depthImageAddress;assert(!eligible());++checks;reset();
 gDP.colorImage.width=64;assert(!eligible());++checks;reset();
 gDP.primDepth.z=0;assert(!eligible());++checks;reset();gDP.primDepth.z=1;assert(!eligible());++checks;reset();
 gSP.matrix.projection[2][3]=0;gSP.matrix.projection[0][3]=0;gSP.matrix.projection[1][3]=0;assert(!eligible());++checks;reset();
 gSP.viewport.vscale[2]=0;assert(!eligible());++checks;reset();
 gSP.textureTile[0]=&gDP.tiles[0];gDP.tiles[0].textureMode=TEXTUREMODE_FRAMEBUFFER;assert(!eligible());++checks;reset();
 assert(!o::PrimitiveDepthWorldRect(130.5,65,167.75,108.25,true,false,true));++checks;
 assert(!o::PrimitiveDepthWorldRect(500,65,550,108,true,false,false));++checks;
 std::cout<<checks<<" primitive-depth world sprite checks PASS: captured NPC/effect rectangles and depths, perspective world reconstruction; HUD/pixel-depth/target/feedback/viewport/offscreen/sentinel guards\n";
}
