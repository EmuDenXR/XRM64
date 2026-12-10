#include <cassert>
#include <iostream>
#include "RMGXRNativeOverlayPolicy.h"
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");
 VI.width=320;VI.height=232;gDP.colorImage.width=320;gDP.colorImage.address=0x300000;gDP.depthImageAddress=0x400;
 auto*p=&gSP.matrix.projection[0][0];p[0]=p[5]=.0625f;p[10]=-.000396728516f;p[14]=-.615341187f;p[15]=1;
 gSP.viewport.vscale[0]=gSP.viewport.vscale[1]=16;gSP.viewport.vtrans[0]=136;gSP.viewport.vtrans[1]=139;
 gDP.scissor.ulx=120;gDP.scissor.uly=123;gDP.scissor.lrx=152;gDP.scissor.lry=155;
 gSP.geometryMode=139781;gDP.otherMode._u64=0x802c3f00443079ULL;
 assert(gDP.otherMode.depthCompare&&gDP.otherMode.depthUpdate&&!o::PixelUI());
 assert(o::LocalRasterCursor(120,123,152,155));assert(o::HudRect(120,123,152,155,true,false,false));
 assert(gDP.otherMode.depthCompare&&gDP.otherMode.depthUpdate); // Classification does not alter source state.
 assert(!o::HudRect(120,123,152,155,true,false,true));assert(!o::HudRect(120,123,152,155,true,true,false));
 gDP.otherMode.depthSource=G_ZS_PRIM;assert(!o::HudRect(120,123,152,155,true,false,false));gDP.otherMode.depthSource=G_ZS_PIXEL;
 p[11]=-1;p[15]=0;assert(!o::HudRect(120,123,152,155,true,false,false));p[11]=0;p[15]=1;
 gDP.otherMode.alphaCompare=G_AC_NONE;assert(!o::HudRect(120,123,152,155,true,false,false));gDP.otherMode.alphaCompare=G_AC_THRESHOLD;
 gDP.scissor.lrx=320;assert(!o::HudRect(120,123,152,155,true,false,false));gDP.scissor.lrx=152;
 assert(!o::HudRect(100,123,132,155,true,false,false));
 gDP.colorImage.address=gDP.depthImageAddress;assert(!o::HudRect(120,123,152,155,true,false,false));gDP.colorImage.address=0x300000;
 for(float size:{16.f,24.f,48.f,64.f}){
  p[0]=p[5]=2/size;gSP.viewport.vscale[0]=gSP.viewport.vscale[1]=size/2;
  gDP.scissor.ulx=136-size/2;gDP.scissor.uly=139-size/2;gDP.scissor.lrx=136+size/2;gDP.scissor.lry=139+size/2;
  assert(o::HudRect(gDP.scissor.ulx,gDP.scissor.uly,gDP.scissor.lrx,gDP.scissor.lry,true,false,false));
 }
 std::cout<<"Local raster cursor PASS: observed local ortho/viewport/scissor with depth bits admitted without mutating source; primitive depth, perspective, alpha, feedback, target and bounds guards; size-independent evidence\n";
}
