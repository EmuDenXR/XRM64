#include "RMGXRSampledPanelUi.h"
#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRHudBlendPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
struct Strip{unsigned base,address;float rect[4],uv[8];};
constexpr Strip capture[]={
 {2476800,2476800, {23.0f,72.0f,60.0f,82.0f}, {0.5f,0.5f,74.5f,0.5f,0.5f,20.5f,74.5f,20.5f}},
 {2476800,2479840, {23.0f,82.0f,60.0f,92.0f}, {0.5f,0.5f,74.5f,0.5f,0.5f,20.5f,74.5f,20.5f}},
 {2476800,2482880, {23.0f,92.0f,60.0f,102.0f}, {0.5f,0.5f,74.5f,0.5f,0.5f,20.5f,74.5f,20.5f}},
 {2476800,2485920, {23.0f,102.0f,60.0f,109.0f}, {0.5f,0.5f,74.5f,0.5f,0.5f,14.5f,74.5f,14.5f}},
 {2488448,2488448, {259.0f,128.0f,296.0f,138.0f}, {0.5f,0.5f,74.5f,0.5f,0.5f,20.5f,74.5f,20.5f}},
 {2488448,2491488, {259.0f,138.0f,296.0f,148.0f}, {0.5f,0.5f,74.5f,0.5f,0.5f,20.5f,74.5f,20.5f}},
 {2488448,2494528, {259.0f,148.0f,296.0f,158.0f}, {0.5f,0.5f,74.5f,0.5f,0.5f,20.5f,74.5f,20.5f}},
 {2488448,2497568, {259.0f,158.0f,296.0f,165.0f}, {0.5f,0.5f,74.5f,0.5f,0.5f,14.5f,74.5f,14.5f}}
};
int main(){namespace p=rmgxr::sampled_panel;namespace h=rmgxr::hud_blend;namespace o=rmgxr::overlay;
 p::Image dst{3885568,4039167,320,240,2,false};rmgxr::two_d::UiTarget target{320,240,320,false,1,false,false};
 for(const auto&r:capture){p::Image src{r.base,r.base+76*76*2-1,76,76,2,false};
  assert(!p::Eligible(target,dst,src,r.address,true,true,r.rect[0],r.rect[1],r.rect[2],r.rect[3]));
  assert(p::ScaledEligible(target,dst,src,r.address,true,true,r.rect[0],r.rect[1],r.rect[2],r.rect[3],r.uv));
 }
 auto r=capture[0];p::Image src{r.base,r.base+76*76*2-1,76,76,2,false};auto good=[&]{return p::ScaledEligible(target,dst,src,r.address,true,true,r.rect[0],r.rect[1],r.rect[2],r.rect[3],r.uv);};assert(good());
 r.uv[5]+=2;r.uv[7]+=2;assert(!good());r=capture[0];r.uv[6]-=1;assert(!good());r=capture[0];r.uv[0]=-1;assert(!good());r=capture[0];r.uv[2]=INFINITY;assert(!good());r=capture[0];
 r.address+=1;assert(!good());r=capture[0];r.address=src.start+70*76*2;assert(!good());r=capture[0];
 src.depth=true;assert(!good());src.depth=false;src.start=dst.start;src.end=dst.end;r.address=src.start;assert(!good());r=capture[0];src={r.base,r.base+76*76*2-1,76,76,2,false};
 target.depthUpdate=true;assert(!good());target.depthUpdate=false;target.cycle=2;assert(!good());target.cycle=1;
 const auto&m=gDP.otherMode;gDP.otherMode._u64=0x803c0f0f0a4000ULL;
 assert(m.cycleType==0&&h::SourceColorCopy(m.cycleType,m.alphaCompare,m.cvgXAlpha,m.alphaCvgSel,m.c1_m1a,m.c1_m1b,m.c1_m2a,m.c1_m2b));
 // A sampled avatar must never turn a current 3D battle into a flat menu.
 _putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=dst.start;gDP.depthImageAddress=1048576;o::gSharedPhase.Reset();o::gSharedPhase.world=o::gSharedPhase.geometry=true;
 struct Buffer{unsigned m_startAddress,m_width=320,m_height=240;bool m_isMainBuffer=true,m_isDepthBuffer=false;rmgxr::cpu_canvas::Surface m_rmgxrCpuCanvas;}buffer{dst.start};buffer.m_rmgxrCpuCanvas.Upload(320,240,true,false,false);
 assert(!o::FinishRetainedMenu(&buffer,true));
 std::cout<<"Scaled avatars PASS: eightactual76x76portrait strips ->37pixelHUD,width/UV-uniformscale2/filtergutters/range proof;captured one-cycle source-copy alpha proof; skew/depth/self/range/mask negatives; currentbattle staysnative\n";
}
