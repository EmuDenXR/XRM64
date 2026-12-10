#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRSourceCompletion.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace overlay=rmgxr::overlay;
std::uint64_t gDirectSerial=7,gDirectPairs=132,gDirectHudDraws=56,gCompatibilityDraws=200,gCompatibilityNative=132;
bool gClearPending=false,gFrameHasDraws=true,gSeenStereoGeometryThisFrame=true,available=true;
unsigned begins=0;
bool SourceEpochSupported(){return true;}bool Enabled(){return true;}bool DirectEnabled(){return true;}bool EnsureTargets(){++begins;return available;}
bool completionEnabled=false;bool SourceCompletionEnabled(){return completionEnabled;}
rmgxr::source_completion::Policy gSourceCompletion;unsigned completions=0,publications=0;
struct SkyGlState{};using GLint=int;using GLuint=unsigned;
constexpr int GL_READ_FRAMEBUFFER_BINDING=0,GL_READ_FRAMEBUFFER=0;
void glGetIntegerv(int,int*){}void glBindFramebuffer(int,unsigned){}
void PublishFrame(bool force){assert(force);++publications;gSourceCompletion.Reset();}
int CompleteStub(void*){assert(publications==completions+1);++completions;++gDirectSerial;return 1;}auto gCompleteSourceFrame=CompleteStub;void*gSourceCompletionUser=nullptr;
#define LOG(...) ((void)0)
#include "NativeSourceEpoch.inl"
int main(){
 const float boardRows[][4]={
  {0.f,0.f,3.75f,12.75f},
  {0.f,12.75f,3.75f,33.5f},
  {3.75f,0.f,87.f,12.75f},
  {3.75f,12.75f,87.f,33.5f},
  {87.f,0.f,170.25f,12.75f},
  {87.f,12.75f,170.25f,33.5f},
  {170.25f,0.f,253.5f,12.75f},
  {170.25f,12.75f,253.5f,33.5f},
  {0.f,33.5f,3.75f,75.25f},
  {0.f,75.25f,3.75f,96.f},
  {3.75f,33.5f,87.f,75.25f},
  {3.75f,75.25f,87.f,96.f},
  {87.f,33.5f,170.25f,75.25f},
  {87.f,75.25f,170.25f,96.f},
  {170.25f,33.5f,253.5f,75.25f},
  {170.25f,75.25f,253.5f,96.f},
  {0.f,96.f,3.75f,137.5f},
  {0.f,137.5f,3.75f,158.25f},
  {3.75f,96.f,87.f,137.5f},
  {3.75f,137.5f,87.f,158.25f},
  {87.f,96.f,170.25f,137.5f},
  {87.f,137.5f,170.25f,158.25f},
  {170.25f,96.f,253.5f,137.5f},
  {170.25f,137.5f,253.5f,158.25f},
  {0.f,158.25f,3.75f,200.f},
  {0.f,200.f,3.75f,220.75f},
  {3.75f,158.25f,87.f,200.f},
  {3.75f,200.f,87.f,220.75f},
  {87.f,158.25f,170.25f,200.f},
  {87.f,200.f,170.25f,220.75f},
  {170.25f,158.25f,253.5f,200.f},
  {170.25f,200.f,253.5f,220.75f},
 };
 _putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_EXPERIMENTAL_SOURCE_EPOCH","");
 overlay::gSharedPhase.World();BeginSourceEpoch();assert(begins==0&&overlay::gSharedPhase.world&&gDirectHudDraws==56);
 _putenv_s("RMG_XR_EXPERIMENTAL_SOURCE_EPOCH","1");available=false;BeginSourceEpoch();assert(overlay::gSharedPhase.world&&gDirectPairs==132);available=true;
 // Positive main-color full clear, including when an earlier world is active.
 VI.width=320;VI.height=237;gDP.colorImage.width=320;gDP.colorImage.address=1;gDP.depthImageAddress=2;
 gDP.colorImage.size=G_IM_SIZ_16b;gDP.otherMode.cycleType=G_CYC_FILL;
 gDP.fillColor.color=0xffffffff;gDP.rectColor.a=1;gDP.scissor.lrx=319;gDP.scissor.lry=339;
 assert(overlay::SourceColorClear(0,0,320,240,0xfffcfffc));assert(!overlay::SharedColorClear(0,0,320,240,0xfffcfffc));
 gDP.otherMode._u64=0x803cff00552248ULL;gDP.textureImage.width=1;
 auto*projection=&gSP.matrix.projection[0][0];projection[0]=projection[5]=projection[10]=projection[15]=1;
 for(const auto&r:boardRows){assert(!overlay::SharedBackdrop(r[0],r[1],r[2],r[3],true,false,false));assert(overlay::HudRect(r[0],r[1],r[2],r[3],true,false,false));}
 BeginSourceEpoch();assert(!overlay::gSharedPhase.world&&!overlay::gSharedPhase.background);
 assert(gClearPending&&!gFrameHasDraws&&!gSeenStereoGeometryThisFrame&&gDirectPairs==0&&gDirectHudDraws==0&&gCompatibilityDraws==0);
 auto&s=rmgxr::source_epoch::current;assert(s.generation==1&&s.NeedsHud(7)&&!s.NeedsHud(8));
 // The next board tile must be background, not HUD inherited from old world.
 gDP.otherMode._u64=0x803cff00552248ULL;gDP.textureImage.width=1;
 auto*p=&gSP.matrix.projection[0][0];p[0]=p[5]=p[10]=p[15]=1;
 for(const auto&r:boardRows){assert(overlay::SharedBackdrop(r[0],r[1],r[2],r[3],true,false,false));overlay::gSharedPhase.Backdrop();}
 s.Begin(7,false);assert(s.NeedsHud(7));s.HudCleared(8);assert(s.NeedsHud(7));s.HudCleared(7);assert(!s.NeedsHud(7));
 s.Begin(7,true);s.Runtime(8);assert(!s.NeedsHud(8)&&!s.NeedsHud(7));s.Reset();assert(!s.hudPending&&s.generation==0);
 gDP.otherMode.cycleType=G_CYC_FILL;
 assert(!overlay::SourceColorClear(8,0,320,240,0xfffcfffc));
 assert(!overlay::SourceColorClear(0,0,320,100,0xfffcfffc));
 gDP.colorImage.address=2;assert(!overlay::SourceColorClear(0,0,320,240,0xfffcfffc));gDP.colorImage.address=1;
 gDP.otherMode.depthUpdate=1;assert(!overlay::SourceColorClear(0,0,320,240,0xfffcfffc));gDP.otherMode.depthUpdate=0;
 gDP.otherMode.cycleType=G_CYC_1CYCLE;assert(!overlay::SourceColorClear(0,0,320,240,0xfffcfffc));
 completionEnabled=true;gSourceCompletion.Begin(1);assert(gSourceCompletion.Defer(true,3));
 assert(!gSourceCompletion.BeforeClear());gSourceCompletion.World(1);assert(gSourceCompletion.BeforeClear());
 gDP.colorImage.address=4;assert(BeginSourceEpoch());assert(completions==1&&publications==1&&gSourceCompletion.owner==4&&!gSourceCompletion.held);
 assert(BeginSourceEpoch());assert(completions==1&&publications==1); // no duplicate completion
 std::cout<<"Source epoch PASS: opt-in/ownership gate; full main FILL after world resets role/counts; all32 captured board tiles cannot inherit HUD; deferred HUD clear serial guard; partial/depth/overlay exclusions\n";
}
