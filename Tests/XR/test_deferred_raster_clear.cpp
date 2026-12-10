#include "RMGXRDeferredRasterClear.h"
#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){using namespace rmgxr;_putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.size=G_IM_SIZ_16b;gDP.colorImage.address=3733504;gDP.depthImageAddress=1461824;gDP.otherMode._u64=0x382cbf0f0a4000ULL;gDP.fillColor.color=65537;gDP.rectColor.r=gDP.rectColor.g=gDP.rectColor.b=0;gDP.rectColor.a=1;gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;
 assert(overlay::SourceColorClear(0,0,320,240,0xfffcfffc));
 auto&phase=overlay::gSharedPhase;auto target=overlay::DmaMenuScope();phase.Reset();assert(!phase.PreparationRasterTarget(target));phase.ObserveBackdropScope((uint64_t(3887104)<<32)|(320U<<16)|240);assert(phase.PreparationRasterTarget(target));
 phase.ObserveBackdropScope(target);assert(!phase.PreparationRasterTarget(target));phase.Reset();phase.ObserveBackdropScope(1);phase.world=true;assert(!phase.PreparationRasterTarget(target));phase.world=false;phase.geometry=true;assert(!phase.PreparationRasterTarget(target));
 deferred_clear::Pending pending;deferred_clear::Key key{123,3733504,1461824,320,240};std::array<float,4>black{0,0,0,1},result{};
 assert(pending.Stage(key,black));auto wrong=key;wrong.color=3887104;assert(!pending.Take(wrong,result));pending.Advance();assert(pending.Take(key,result)&&result==black);assert(!pending.Take(key,result));
 assert(pending.Stage(key,black));pending.Advance();pending.Advance();assert(!pending.Take(key,result));
 for(unsigned field=0;field<5;++field){assert(pending.Stage(key,black));wrong=key;switch(field){case 0:++wrong.game;break;case 1:++wrong.color;break;case 2:++wrong.depth;break;case 3:++wrong.width;break;case 4:++wrong.height;break;}assert(!pending.Take(wrong,result));assert(pending.Take(key,result));}
 for(auto color:{std::array<float,4>{0,0,0,.5f},std::array<float,4>{NAN,0,0,1},std::array<float,4>{2,0,0,1}})assert(!pending.Stage(key,color));
 wrong=key;wrong.color=wrong.depth;assert(!pending.Stage(wrong,black));assert(pending.Stage(key,black));pending.Reset();assert(!pending.Take(key,result));
 gDP.otherMode.cycleType=G_CYC_1CYCLE;assert(!overlay::SourceColorClear(0,0,320,240,0xfffcfffc));gDP.otherMode.cycleType=G_CYC_FILL;gDP.rectColor.a=.5f;assert(!overlay::SourceColorClear(0,0,320,240,0xfffcfffc));gDP.rectColor.a=1;assert(!overlay::SourceColorClear(0,0,160,240,0xfffcfffc));
 std::cout<<"Deferred raster clear PASS: captured opaque full FILL and foreign background proof; own/native/geometry/fade/partial negatives; scalar color only, matching game/color/depth/dimensions, one following VI, expiry and one-shot reset\n";
}
