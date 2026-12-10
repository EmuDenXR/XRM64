#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;namespace base=rmgxr::frame_base;
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=320;VI.height=240;
 gDP.colorImage.address=2097152;gDP.depthImageAddress=1943552;gDP.colorImage.size=G_IM_SIZ_16b;
 gDP.otherMode.cycleType=G_CYC_FILL;gDP.fillColor.color=0x214b214bU;
 gDP.rectColor.r=4.f/31;gDP.rectColor.g=gDP.rectColor.b=5.f/31;gDP.rectColor.a=1;
 gDP.scissor.ulx=12;gDP.scissor.uly=8;gDP.scissor.lrx=308;gDP.scissor.lry=232;
 unsigned checks=0;
 assert(!o::SourceColorClear(12,8,309,233,0xfffcfffcU));
 assert(!o::QueueLetterboxedBase(12,8,309,233,0xfffcfffcU));
 assert(o::QueueInsetVisibleBase(12,8,309,233,0xfffcfffcU,true));
 assert(base::current.Matches(2097152)&&base::current.Color(2097152)[1]==5.f/31&&base::current.Color(123)[3]==0);++checks;
 // Opaque uniform fills may overshoot their centred scissor. Only the
 // clipped aperture is visible; source raster bounds still limit the proof.
 gDP.scissor.ulx=10;gDP.scissor.uly=16;gDP.scissor.lrx=310;gDP.scissor.lry=224;
 assert(o::QueueInsetVisibleBase(10,16,310,226,0xfffcfffcU,true));++checks;
 assert(base::current.Matches(2097152));base::current.Reset();
 assert(!o::QueueInsetVisibleBase(10,16,310,223,0xfffcfffcU,true));
 assert(!o::QueueInsetVisibleBase(10,16,310,242,0xfffcfffcU,true));
 assert(!o::QueueInsetVisibleBase(10,16,310,226,0xfffcfffcU,false));++checks;
 gDP.scissor.ulx=12;gDP.scissor.uly=8;gDP.scissor.lrx=308;gDP.scissor.lry=232;
 const auto savedDP=gDP;const auto savedVI=VI;
 const auto reset=[&]{gDP=savedDP;VI=savedVI;o::gSharedPhase.Reset();base::current.Reset();};
 const auto accepts=[&](float l=12,float t=8,float r=309,float b=233,bool displayed=true){return o::QueueInsetVisibleBase(l,t,r,b,0xfffcfffcU,displayed);};reset();
 for(unsigned width:{320U,640U})for(unsigned height:{240U,288U,480U}){
  VI.width=gDP.colorImage.width=width;VI.height=height;gDP.scissor.ulx=width/32;gDP.scissor.lrx=width-width/32;gDP.scissor.uly=height/32;gDP.scissor.lry=height-height/32;
  assert(accepts(gDP.scissor.ulx,gDP.scissor.uly,gDP.scissor.lrx+1,gDP.scissor.lry+1));++checks;reset();
 }
 // Captured opaque white 640x340 clear with VI cropped to 338 lines.
 // Viewport and scissor must agree; do not infer a sky from fill color alone.
 VI.width=gDP.colorImage.width=640;VI.height=338;
 gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=640;gDP.scissor.lry=340;
 gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=320;
 gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=170;
 gDP.fillColor.color=0xffffffffU;gDP.rectColor.r=gDP.rectColor.g=gDP.rectColor.b=gDP.rectColor.a=1;
 assert(accepts(0,0,640,340));assert(base::current.Color(gDP.colorImage.address)[0]==1);++checks;base::current.Reset();
 assert(!accepts(0,0,640,339)&&!accepts(0,0,640,340,false));++checks;
 gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=169;assert(!accepts(0,0,640,340));++checks;
 gSP.viewport.vscale[1]=170;gSP.viewport.vtrans[1]=171;assert(!accepts(0,0,640,340));++checks;
 gSP.viewport.vtrans[1]=170;gSP.viewport.vscale[0]=319;assert(!accepts(0,0,640,340));++checks;
 gSP.viewport.vscale[0]=320;VI.height=300;assert(!accepts(0,0,640,340));++checks;VI.height=338;
 gDP.rectColor.a=.5f;assert(!accepts(0,0,640,340));++checks;gDP.rectColor.a=1;
 gDP.colorImage.address=gDP.depthImageAddress;assert(!accepts(0,0,640,340));++checks;
 reset();
 // Captured304x230 source viewport in320-stride/228-visible-line buffer.
 VI.height=228;gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=304;gDP.scissor.lry=230;
 gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=152;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=115;
 // Every source horizon uses staging, never a camera-angle area threshold.
 for(unsigned horizon=1;horizon<230;++horizon)for(bool upper:{false,true}){
  base::current.Reset();assert(o::QueueViewportEdgeBase(0,upper?0:float(horizon),304,upper?float(horizon):230,0xfffcfffcU,true,true));
  assert(base::current.Staged(gDP.colorImage.address)&&!base::current.Matches(gDP.colorImage.address));
  assert(!base::current.ConfirmBackdrop(123)&&!base::current.Matches(123));
  assert(base::current.ConfirmBackdrop(gDP.colorImage.address)&&base::current.Matches(gDP.colorImage.address));++checks;
 }
 base::current.Reset();assert(o::QueueViewportEdgeBase(0,70,304,230,0xfffcfffcU,true,true));base::current.Reset();
 assert(!base::current.ConfirmBackdrop(gDP.colorImage.address));++checks;
 assert(!o::QueueViewportEdgeBase(0,70,303,230,0xfffcfffcU,true,true));++checks;
 assert(o::QueueViewportEdgeBase(0,0,304,192,0xfffcfffcU,true));++checks;base::current.Reset();
 assert(!o::QueueViewportBottomBase(0,0,304,192,0xfffcfffcU,true));++checks;
 assert(!o::QueueViewportEdgeBase(0,0,304,100,0xfffcfffcU,true));++checks;
 assert(!o::QueueViewportEdgeBase(0,0,303,192,0xfffcfffcU,true));++checks;
 assert(!o::QueueViewportEdgeBase(0,0,304,192,0xfffcfffcU,false));++checks;
 assert(!o::QueueViewportEdgeBase(0,10,304,200,0xfffcfffcU,true));++checks;
 assert(!accepts(0,33,304,230));
 assert(o::QueueViewportBottomBase(0,33,304,230,0xfffcfffcU,true));++checks;base::current.Reset();
 assert(!o::QueueViewportBottomBase(0,100,304,230,0xfffcfffcU,true));++checks;
 assert(!o::QueueViewportBottomBase(0,33,303,230,0xfffcfffcU,true));++checks;
 assert(!o::QueueViewportBottomBase(0,33,304,229,0xfffcfffcU,true));++checks;
 assert(!o::QueueViewportBottomBase(0,33,304,230,0xfffcfffcU,false));++checks;
 o::gSharedPhase.World();assert(!o::QueueViewportBottomBase(0,33,304,230,0xfffcfffcU,true));++checks;o::gSharedPhase.Reset();
 gDP.rectColor.a=.5f;assert(!o::QueueViewportBottomBase(0,33,304,230,0xfffcfffcU,true));++checks;gDP.rectColor.a=1;
 assert(accepts(0,0,304,230));++checks;base::current.Reset();
 gSP.viewport.vscale[0]=160;assert(!accepts(0,0,304,230));++checks;gSP.viewport.vscale[0]=152;
 gSP.viewport.vtrans[0]=140;assert(!accepts(0,0,304,230));++checks;gSP.viewport.vtrans[0]=152;
 assert(!accepts(0,0,303,230)&&!accepts(0,0,304,229)&&!accepts(0,0,304,230,false));++checks;reset();
 assert(!accepts(12,8,309,233,false));++checks;reset();
 gDP.colorImage.address=gDP.depthImageAddress;assert(!accepts());++checks;reset();
 gDP.colorImage.width=64;assert(!accepts());++checks;reset();
 o::gSharedPhase.World();assert(!accepts());++checks;reset();
 for(unsigned cycle:{G_CYC_1CYCLE,G_CYC_2CYCLE,G_CYC_COPY}){gDP.otherMode.cycleType=cycle;assert(!accepts());++checks;reset();}
 gDP.otherMode.depthCompare=1;assert(!accepts());++checks;reset();gDP.otherMode.depthUpdate=1;assert(!accepts());++checks;reset();
 gDP.fillColor.color=0x214b1234;assert(!accepts());++checks;reset();gDP.fillColor.color=0xfffcfffc;assert(!accepts());++checks;reset();
 gDP.rectColor.a=.5f;assert(!accepts());++checks;reset();gDP.rectColor.b=NAN;assert(!accepts());++checks;reset();
 gDP.scissor.ulx=30;assert(!accepts(30,8,309,233));++checks;reset();
 gDP.scissor.ulx=80;gDP.scissor.lrx=240;assert(!accepts(80,8,240,233));++checks;reset();
 assert(!accepts(13,8,309,233)&&!accepts(12,9,309,233)&&!accepts(12,8,307,233)&&!accepts(12,8,309,231));++checks;
 assert(!base::current.Matches(2097152));
 std::cout<<checks<<" visible inset base checks PASS: captured opaque uniform fill, dynamic rasters, main-target proof, depth/pattern/translucency/crop/asymmetry guards\n";
}
