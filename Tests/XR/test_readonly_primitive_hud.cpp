#include "RMGXRNativeOverlayPolicy.h"
#include "fixtures/readonly_primitive_hud.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){namespace o=rmgxr::overlay;_putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=3887104;gDP.depthImageAddress=1310720;gSP.geometryMode=2163717;gDP.otherMode._u64=0x82c0f005049d8ULL;gDP.combine.mux=0x39fffffffffdf6fbULL;gSP.viewport.vscale[2]=gSP.viewport.vtrans[2]=.499023438f;gDP.scissor.lrx=320;gDP.scissor.lry=240;o::gSharedPhase.World();
 for(auto r:primitiveHudRects){gDP.primColor.r=r.r;gDP.primColor.g=r.g;gDP.primColor.b=r.b;gDP.primColor.a=r.a;const bool visiblePanel=r.a>0&&(r.x1-r.x0)*(r.y1-r.y0)<320*240*.5f;assert(o::ReadonlyPrimitiveHudRect(r.x0,r.y0,r.x1,r.y1,true,false,false)==visiblePanel);if(visiblePanel)assert(o::HudRect(r.x0,r.y0,r.x1,r.y1,true,false,false));}
 auto admit=[&]{return o::ReadonlyPrimitiveHudRect(164,203,209,217,true,false,false);};assert(admit());
 gDP.otherMode.depthUpdate=1;assert(!admit());gDP.otherMode.depthUpdate=0;gDP.otherMode.depthSource=G_ZS_PRIM;assert(!admit());gDP.otherMode.depthSource=G_ZS_PIXEL;
 gDP.combine.aRGB1=1;assert(!admit());gDP.combine.aRGB1=3;gDP.combine.mRGB1=1;assert(!admit());gDP.combine.mRGB1=31;gDP.combine.aA1=1;assert(!admit());gDP.combine.aA1=3;
 gSP.viewport.vtrans[2]=.7f;assert(!admit());gSP.viewport.vtrans[2]=.499023438f;gDP.colorImage.address=gDP.depthImageAddress;assert(!admit());gDP.colorImage.address=3887104;gDP.primColor.a=NAN;assert(!admit());gDP.primColor.a=.25f;
 assert(!o::ReadonlyPrimitiveHudRect(164,203,209,217,true,false,true));assert(!o::ReadonlyPrimitiveHudRect(164,203,209,217,true,true,false));assert(!o::ReadonlyPrimitiveHudRect(164,203,209,217,false,false,false));o::gSharedPhase.Reset();assert(!admit());
 std::cout<<"Read-only primitive HUD PASS:8captured panel/border/selection/fade rectangles, stale RSP fog ignored only for constant primitive RGB/alpha; texture/depth/near/target/NaN/early guards\n";
}
