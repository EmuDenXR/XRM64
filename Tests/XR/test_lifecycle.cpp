#include "RMGXRPerfTiming.h"
#include "RMGXREncodedRasterCamera.h"
#include "fixtures/encoded_camera.h"
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <GL/glcorearb.h>
#include <openxr/openxr.h>
#include "RMGXRDirectEyeAPI.h"
#include "RMGXRAngularBackground.h"
#include "RMGXRSourceSurround.h"
#include <array>
#include "NativeCameraProjection.hpp"
#include "PaperBattleLayout.hpp"
#include "DialogueHudPlacement.hpp"
#include "RMGXRCameraModes.h"
#include "../../Source/RMG-Core/PaperMarioTabletop.hpp"
#include "FixedWorldInput.hpp"
#include "OpenXRFrameWait.hpp"
#include "FrameCadence.hpp"
#include "OpenXREyeTargetCache.hpp"
#include "OpenXRHudHistory.hpp"
#include "IdleSubmission.hpp"
#include <vector>
#include <string>
#include <iostream>
#include <cassert>
#include <cstdlib>
#include <atomic>
std::atomic<std::uint64_t>g_recenterRequests{0},g_controlsResetRequests{0};
void CoreXRInputClear(){}
namespace XR {void RequestControlsReset(){g_controlsResetRequests.fetch_add(1);}}
std::atomic<int>g_liveHudPlacement{0},g_liveMrMode{0};std::atomic<bool>g_liveMrHideBackdrop{true};
std::atomic<std::uint32_t>g_liveMrKeyRgb{rmgxr::mixed_reality::DefaultKeyRgb};
std::atomic<int>g_liveBackgroundEnabled{0},g_liveBackgroundPlacement{0},g_liveBackgroundCopies{4};
std::atomic<int>g_liveGameCameraLock{0};
std::atomic<int>g_liveStereoWindow{0};std::atomic<float>g_liveStereoWindowDepth{1};
std::atomic<float>g_liveSbsDepth{1};
std::atomic<float>g_liveBackgroundWidth{2},g_liveBackgroundHeight{1.5f},g_liveBackgroundDistance{2.5f},g_liveBackgroundX{0},g_liveBackgroundY{.15f},g_liveBackgroundParallax{1};
std::atomic<float>g_liveWorldScale{1},g_liveWorldX{0},g_liveWorldY{0},g_liveWorldDepth{0},g_liveWorldYaw{0},g_liveWorldPitch{0},g_liveWorldRoll{0};
std::atomic<float>g_liveHudWidth{2.f},g_liveHudDistance{2.5f},g_liveHudOffsetX{0.f},g_liveHudOffsetY{.15f};
XR::quest::QuickSettings XR::quest::LiveQuickSettings(){
    return {g_liveMrMode.load(),g_liveMrHideBackdrop.load(),g_liveGameCameraLock.load(),
            g_liveStereoWindow.load()!=0,g_liveStereoWindowDepth.load(),g_liveHudPlacement.load(),
            g_liveBackgroundPlacement.load(),0,0,g_liveBackgroundParallax.load(),g_liveBackgroundCopies.load(),false};
}
int menu=0,blits=0,hudDepthStores=0,depthClears=0;int queryMenu(){return menu;}
std::array<int,4> lastBlitSource{};
XrCompositionLayerQuad lastQuad{};

std::atomic<unsigned>frameWaitCalls{0},frameBeginCalls{0};
std::atomic<DWORD>lastWaitThread{0};std::atomic<bool>frameWaitFail{false};
struct { bool render=true, views=true, timeout=false; int failAcquire=-1, failWait=-1;
    int acquires=0, waits=0, releases=0, ends=0, layers=-1;
    unsigned imageIndex=0;
    bool hud=false,world=false; bool endFail=false, releaseFail=false; float pitch=0,vertical=0;float shift=0, submittedX=0, submittedFov=0; } sim;
XrResult XRAPI_CALL xrWaitFrame(XrSession,const XrFrameWaitInfo*,XrFrameState* s) {
    ++frameWaitCalls;lastWaitThread=GetCurrentThreadId();if(frameWaitFail)return XR_ERROR_RUNTIME_FAILURE;s->shouldRender=sim.render; s->predictedDisplayTime=123; return XR_SUCCESS;
}
XrResult XRAPI_CALL xrBeginFrame(XrSession,const XrFrameBeginInfo*) { ++frameBeginCalls;return XR_SUCCESS; }
XrResult XRAPI_CALL xrLocateViews(XrSession,const XrViewLocateInfo* i,XrViewState* s,
                                uint32_t,uint32_t* n,XrView* v) {
    assert(i->displayTime==123); assert(i->space==reinterpret_cast<XrSpace>(std::getenv("RMG_XR_NATIVE_CAMERA")?1:2)); *n=2;
    s->viewStateFlags=sim.views ? XR_VIEW_STATE_ORIENTATION_VALID_BIT|XR_VIEW_STATE_POSITION_VALID_BIT : 0;
    for(int eye=0;eye<2;++eye) {
        v[eye].pose.orientation={std::sin(sim.pitch/2),0,0,std::cos(sim.pitch/2)};v[eye].pose.position.y=sim.vertical;
        v[eye].pose.position.x=(eye?.032f:-.032f)+sim.shift;
        v[eye].fov={-.8f,.8f,.8f,-.8f};
    }
    return XR_SUCCESS;
}
XrResult XRAPI_CALL xrAcquireSwapchainImage(XrSwapchain c,const XrSwapchainImageAcquireInfo*,uint32_t* i) {
    ++sim.acquires; *i=sim.imageIndex; return reinterpret_cast<intptr_t>(c)==sim.failAcquire ? XR_ERROR_RUNTIME_FAILURE : XR_SUCCESS;
}
XrResult XRAPI_CALL xrWaitSwapchainImage(XrSwapchain c,const XrSwapchainImageWaitInfo*) {
    ++sim.waits;
    if (sim.timeout) { sim.timeout=false; return XR_TIMEOUT_EXPIRED; }
    return reinterpret_cast<intptr_t>(c)==sim.failWait ? XR_ERROR_RUNTIME_FAILURE : XR_SUCCESS;
}
XrResult XRAPI_CALL xrReleaseSwapchainImage(XrSwapchain,const XrSwapchainImageReleaseInfo*) {
    ++sim.releases; return sim.releaseFail ? XR_ERROR_RUNTIME_FAILURE : XR_SUCCESS;
}
XrResult XRAPI_CALL xrEndFrame(XrSession,const XrFrameEndInfo* e) {
    assert(e->displayTime==123); ++sim.ends; sim.layers=e->layerCount;
    assert((sim.layers==0)==(e->layers==nullptr));
    sim.hud=sim.world=false;
    for(uint32_t n=0;n<e->layerCount;++n){
      if(e->layers[n]->type==XR_TYPE_COMPOSITION_LAYER_PROJECTION){
        sim.world=true;auto*p=reinterpret_cast<const XrCompositionLayerProjection*>(e->layers[n]);
        assert(p->space==reinterpret_cast<XrSpace>(std::getenv("RMG_XR_NATIVE_CAMERA")?1:2));
        assert(p->viewCount==2&&p->views[0].subImage.imageRect.extent.width==1800);
        sim.submittedX=p->views[0].pose.position.x;sim.submittedFov=p->views[0].fov.angleLeft;
      }else{
        assert(e->layers[n]->type==XR_TYPE_COMPOSITION_LAYER_QUAD);sim.hud=true;
        auto*q=reinterpret_cast<const XrCompositionLayerQuad*>(e->layers[n]);
        lastQuad=*q;assert(q->eyeVisibility==XR_EYE_VISIBILITY_BOTH);


        assert(q->subImage.imageRect.extent.width==1600&&q->subImage.imageRect.extent.height==1200);
      }
    }
    return sim.endFail ? XR_ERROR_RUNTIME_FAILURE : XR_SUCCESS;
}
// Avoid linking to a real WGL context in this ownership/lifecycle test.
struct QOpenGLContext {
    static GLuint defaultFramebufferObject(){return 30;}
    static QOpenGLContext* currentContext() { return reinterpret_cast<QOpenGLContext*>(1); }
};
struct MockGL {
 void glScissor(GLint,GLint,GLsizei,GLsizei){}
    void glGetIntegerv(GLenum e,GLint*v){if(e==GL_VIEWPORT){v[0]=v[1]=0;v[2]=640;v[3]=480;}else*v=0;}
    void glBlitFramebuffer(GLint x0,GLint y0,GLint x1,GLint y1,GLint,GLint,GLint,GLint,GLbitfield,GLenum){++blits;lastBlitSource={x0,y0,x1,y1};}
    GLuint next=10;
    int checks=0,retired=0;
    bool failNext=false;
    void glGenFramebuffers(GLsizei n,GLuint* v) {for(int i=0;i<n;++i)v[i]=next++;}
    void glGetFloatv(GLenum e,GLfloat*v){if(e==GL_DEPTH_CLEAR_VALUE)*v=1;else for(int i=0;i<4;++i)v[i]=0;}
    void glGetBooleanv(GLenum e,GLboolean*v){if(e==GL_DEPTH_WRITEMASK)*v=GL_TRUE;else for(int i=0;i<4;++i)v[i]=GL_TRUE;}
    bool glIsEnabled(GLenum){return true;}
    void glDisable(GLenum){} void glEnable(GLenum){}
    void glColorMask(GLboolean,GLboolean,GLboolean,GLboolean){}
    void glClearColor(float,float,float,float){} void glClear(GLbitfield mask){if(mask&GL_DEPTH_BUFFER_BIT)++depthClears;}
    void glDepthMask(GLboolean){} void glClearDepthf(float){}
    void glGenRenderbuffers(GLsizei n,GLuint* v) { for(int i=0;i<n;++i)v[i]=20+i; }
    void glBindRenderbuffer(GLenum,GLuint) {}
    void glRenderbufferStorage(GLenum,GLenum,GLsizei w,GLsizei h) {if(w==1600&&h==1200)++hudDepthStores;}
    void glBindFramebuffer(GLenum,GLuint) {}
    void glFramebufferTexture2D(GLenum,GLenum,GLenum,GLuint,GLint) {}
    void glFramebufferRenderbuffer(GLenum,GLenum,GLenum,GLuint) {}
    void glDrawBuffers(GLsizei,const GLenum*) {}
    GLenum glCheckFramebufferStatus(GLenum) {
        ++checks;
        if(failNext){failNext=false;return GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT;}
        return GL_FRAMEBUFFER_COMPLETE;
    }
    void glFlush() {}
    void glDeleteFramebuffers(GLsizei n,const GLuint* ids) {for(int i=0;i<n;++i)retired+=ids[i]!=0;}
    void glDeleteRenderbuffers(GLsizei,const GLuint*) {}
};
// Colour output is covered with a real GL context in test_desktop_mirror_gpu.
namespace rmgxr::startup_card {
void BlitCorner(MockGL&,GLuint,int,int,const std::array<GLuint,2>&,int,int){}
}
bool cameraInputActive=false;float cameraInputYaw=0;void CoreXRInputSetCameraYaw(bool on,float yaw){cameraInputActive=on;cameraInputYaw=yaw;}
void CoreXRInputSetCameraBasis(bool on,float,float,float,float){cameraInputActive=on;}
void LogInfo(const std::string&) {}
void LogError(const std::string&) {}
struct Image { GLuint image=40; };
struct Impl {
 XrSessionState sessionState=XR_SESSION_STATE_FOCUSED;struct {int target=0;int Target()const{return target;}}questResize;
    // Native XR tests do not enter standalone SBS. Its math has separate tests.
    bool standaloneSbs=false;
    bool BeginStandalone(RMGXRDirectEyeFrame*){assert(false);return false;}
    struct MirrorProbe {
        void ClearWorld(){}void ClearHud(){}void Invalidate(){}void Destroy(MockGL*){}
    } directDesktopMirror;
    unsigned mirrorFreshCaptures=0,mirrorPresents=0,mirrorBorrowedPresents=0;
    int mirrorReleaseCount=-1;
    void CaptureDirectDesktop(bool world,bool hud){
        if(world)assert(directOwnership[0]==2&&directOwnership[1]==2);
        if(hud)assert(directHudOwnership==2);
        if(world||hud){++mirrorFreshCaptures;mirrorReleaseCount=sim.releases;}
    }
    void PresentDirectDesktop(){
        if(directOwnership[0]||directOwnership[1]||directHudOwnership)++mirrorBorrowedPresents;++mirrorPresents;
    }
    bool initialized=true,sessionRunning=true, poll=true;
    HGLRC hglrc=reinterpret_cast<HGLRC>(1);
    QOpenGLContext* glContext=reinterpret_cast<QOpenGLContext*>(1);
    XrSession session=reinterpret_cast<XrSession>(1);
    XrSpace localSpace=reinterpret_cast<XrSpace>(1);
    XrSpace viewSpace=reinterpret_cast<XrSpace>(2);
    std::array<XrSwapchain,2> swapchains{reinterpret_cast<XrSwapchain>(1),reinterpret_cast<XrSwapchain>(2)};
    std::array<std::vector<Image>,2> swapchainImages{std::vector<Image>(1),std::vector<Image>(1)};
    uint32_t swapchainWidth=1800,swapchainHeight=1900;
    XrSwapchain hudSwapchain=reinterpret_cast<XrSwapchain>(3);
    std::vector<Image> hudSwapchainImages=std::vector<Image>(1);
    uint32_t hudSwapchainWidth=1600,hudSwapchainHeight=1200;
    XrEnvironmentBlendMode blendMode=XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
    void RunDirectDiagnostics(std::uint64_t) {}
    void DestroyDirectDiagnostics() {}
    void FilterDirectKeyEdges() {assert(directOwnership[0]==2&&directOwnership[1]==2);}
    void DestroyDirectKeyEdges() {}
    MockGL mock; MockGL* gl=&mock;
    bool IsNativeStereoProjection() const { return true; }
    bool Check(XrResult r,const char*) { return XR_SUCCEEDED(r); }
    bool PollEvents() { return poll; }
void UpdateQuestSizing(XrTime,bool battle){
    directSizing={g_liveWorldScale,g_liveHudWidth,g_liveBackgroundWidth,g_liveBackgroundHeight,
        g_liveWorldDepth,g_liveWorldX,g_liveWorldY,g_liveWorldYaw,g_liveWorldPitch,g_liveWorldRoll,
        g_liveHudOffsetX,g_liveHudOffsetY,g_liveHudDistance};
    directSizing.backgroundControls={g_liveBackgroundX,g_liveBackgroundY,g_liveBackgroundDistance,g_liveBackgroundEnabled!=0};
    paperBattle.Select(battle,directSizing,g_liveHudPlacement==1,NativeUnitsPerMeter());
    if(battle)directSizing=paperBattle.stage;
}
bool PrepareQuestResizePanel(XrCompositionLayerQuad&,unsigned){return false;}
#include "DirectEyeFrame.inl"
};
uint64_t serial=0,pairs=0,hudDraws=0;
int stats(uint64_t*s,uint64_t*p,uint64_t*h){*s=serial;*p=pairs;*h=hudDraws;return 1;}
void setup(Impl& x) { sim={};g_liveBackgroundEnabled=0;g_liveBackgroundPlacement=0;g_liveBackgroundWidth=2;g_liveBackgroundHeight=1.5f;g_liveBackgroundCopies=4;g_liveBackgroundParallax=1;g_liveBackgroundDistance=2.5f;g_liveBackgroundX=0;g_liveBackgroundY=.15f;g_recenterRequests=0;x.directRecenterSeen=0;serial=pairs=hudDraws=0;menu=blits=0;g_liveHudPlacement=0;g_liveHudWidth=2.f;g_liveHudDistance=2.5f;g_liveHudOffsetX=0;g_liveHudOffsetY=.15f; x.directThread=GetCurrentThreadId();x.directGetStats=stats; }
void begin(Impl& x) { RMGXRDirectEyeFrame f; assert(x.BeginDirectFrame(&f)); serial=f.serial;pairs=7; }
void hud(Impl&x){RMGXRDirectEyeFrame f;f.requestHud=1;assert(x.BeginDirectFrame(&f));serial=f.serial;hudDraws=4;assert(f.hudFramebuffer&&f.hudWidth==1600&&f.hudHeight==1200);}
void checkTargetReuse(){
    Impl x;setup(x);
    x.directUsesEyeFboCache=true;
    for(unsigned eye=0;eye<2;++eye)
        x.swapchainImages[eye]={{40+eye},{42+eye},{44+eye}};
    x.hudSwapchainImages={{50},{51},{52}};
    std::array<std::array<GLuint,3>,3> saved{};
    const int clears=depthClears;
    for(unsigned frame=0;frame<60;++frame){
        const unsigned slot=sim.imageIndex=frame%3;
        begin(x);hud(x);
        const std::array<GLuint,3> ids{x.directFbo[0],x.directFbo[1],x.directHudFbo};
        if(frame<3)saved[slot]=ids;
        else assert(saved[slot]==ids);
        assert(x.EndDirectFrame(true));
    }
    assert(x.mock.checks==9 && depthClears==clears+60);
    assert(sim.acquires==180 && sim.waits==180 && sim.releases==180);
    // Replace one color attachment, simulate a failed FBO check and retry.
    x.swapchainImages[0][2].image=70;
    x.mock.failNext=true;
    begin(x);hud(x);
    assert(x.mock.checks==11 && x.directFbo[0]==x.directFallbackFbo[0]);
    assert(x.EndDirectFrame(true));
    begin(x);hud(x);
    assert(x.mock.checks==12 && x.directFbo[0]!=x.directFallbackFbo[0]);
    assert(x.EndDirectFrame(true));
    x.DestroyDirectBridge();
    assert(x.mock.retired==12);
}
int main() {
 _putenv_s("RMG_XR_NATIVE_HUD","1");_putenv_s("RMG_XR_NATIVE_CAMERA","");
 checkTargetReuse();
 {Impl x;setup(x);const int stores=hudDepthStores,clears=depthClears;hud(x);assert(x.directHudDepth&&x.directHudDepthWidth==1600&&x.directHudDepthHeight==1200&&hudDepthStores==stores+1&&depthClears>clears);assert(x.EndDirectFrame(true));hud(x);assert(hudDepthStores==stores+1);assert(x.EndDirectFrame(true));x.DestroyDirectBridge();assert(!x.directHudDepth&&!x.directHudDepthWidth&&!x.directHudDepthHeight);}

    _putenv_s("RMG_XR_NATIVE_HUD","");
    _putenv_s("RMG_XR_NATIVE_CAMERA","");int passed=0;
    { Impl x;setup(x);RMGXRDirectEyeFrame old;old.version=0x00920A01;assert(!x.BeginDirectFrame(&old)&&!x.directFatal&&sim.acquires==0);++passed;}
    { Impl x;setup(x);begin(x);RMGXRDirectEyeFrame f;assert(x.BeginDirectFrame(&f));
      assert(sim.acquires==2);assert(x.EndDirectFrame(true));assert(sim.releases==2&&sim.ends==1&&sim.layers==1);assert(x.mirrorFreshCaptures==1&&x.mirrorReleaseCount==0);++passed; }
    { Impl x;setup(x);begin(x);pairs=0;assert(x.EndDirectFrame(true));assert(sim.layers==0&&sim.releases==2);++passed; }
    { Impl x;setup(x);begin(x);++serial;assert(x.EndDirectFrame(true));assert(sim.layers==0);++passed; }
    { Impl x;setup(x);sim.render=false;assert(x.RenderDirectFrame());assert(sim.acquires==0&&sim.ends==1&&sim.layers==0);++passed; }
    { Impl x;setup(x);sim.views=false;assert(x.RenderDirectFrame());assert(sim.acquires==0&&sim.ends==1&&sim.layers==0);++passed; }
    { Impl x;setup(x);sim.timeout=true;begin(x);assert(sim.waits==3);assert(x.EndDirectFrame(true));++passed; }
    { Impl x;setup(x);sim.failAcquire=2;RMGXRDirectEyeFrame f;assert(!x.BeginDirectFrame(&f));assert(!x.RenderDirectFrame());assert(sim.releases==1&&sim.ends==1&&sim.layers==0);++passed; }
    { Impl x;setup(x);sim.failWait=2;RMGXRDirectEyeFrame f;assert(!x.BeginDirectFrame(&f));assert(!x.RenderDirectFrame());assert(sim.releases==1&&sim.ends==1&&sim.layers==0);++passed; }
    { Impl x;setup(x);begin(x);sim.releaseFail=true;assert(!x.EndDirectFrame(true));assert(sim.layers==0&&sim.ends==1);++passed; }
    { Impl x;setup(x);begin(x);sim.endFail=true;assert(!x.EndDirectFrame(true));assert(sim.releases==2&&sim.ends==1);++passed; }
    { Impl x;setup(x);begin(x);x.DestroyDirectBridge();assert(sim.releases==2&&sim.layers==0&&sim.ends==1);++passed; }
    { Impl x;setup(x);x.sessionRunning=false;assert(x.RenderDirectFrame());assert(sim.ends==0);++passed; }
    { Impl x;setup(x);x.glContext=reinterpret_cast<QOpenGLContext*>(2);assert(!x.RenderDirectFrame());assert(sim.acquires==0);++passed; }
    { Impl x;setup(x);begin(x);assert(x.EndDirectFrame(true));begin(x);assert(serial==2);assert(x.EndDirectFrame(true));assert(sim.ends==2&&sim.releases==4);++passed; }
    { Impl x;setup(x);assert(x.RenderDirectFrame());assert(x.RenderDirectFrame());
      assert(sim.acquires==0&&sim.releases==0&&sim.layers==0);++passed; }
    { Impl x;setup(x);begin(x);assert(x.EndDirectFrame(true));const auto oldX=sim.submittedX;
      for(int frame=0;frame<30;++frame) {sim.shift+=.01f;assert(x.RenderDirectFrame());
        assert(sim.layers==1&&sim.acquires==2&&sim.releases==2&&sim.submittedX==oldX);}
      assert(x.directHeldFrames==30&&x.directFreshFrames==1&&x.directEmptyFrames==0);++passed; }
    { Impl x;setup(x);begin(x);assert(x.EndDirectFrame(true));assert(x.RenderDirectFrame());
      sim.shift=.5f;begin(x);assert(x.EndDirectFrame(true));assert(sim.acquires==4&&sim.releases==4);
      assert(std::abs(sim.submittedX-.468f)<1e-5f&&x.directLastSerial==3);++passed; }
    { Impl x;setup(x);begin(x);assert(x.EndDirectFrame(true));sim.render=false;
      assert(x.RenderDirectFrame());assert(sim.layers==0&&sim.acquires==2);
      sim.render=true;assert(x.RenderDirectFrame());assert(sim.layers==1&&sim.acquires==2);++passed; }
    { Impl x;setup(x);begin(x);assert(x.EndDirectFrame(true));sim.views=false;
      assert(x.RenderDirectFrame());assert(sim.layers==1&&sim.acquires==2&&sim.releases==2);++passed; }
    { Impl x;setup(x);begin(x);assert(x.EndDirectFrame(true));begin(x);pairs=0;
      assert(x.EndDirectFrame(true));assert(sim.layers==0&&!x.directLastPairValid);
      assert(x.RenderDirectFrame());assert(sim.layers==0&&sim.acquires==4);++passed; }
    { Impl x;setup(x);assert(x.BeginDirectFrame(nullptr));assert(sim.acquires==0);
      RMGXRDirectEyeFrame f;assert(x.BeginDirectFrame(&f));assert(sim.acquires==2);
      serial=f.serial;pairs=1;assert(x.EndDirectFrame(true));assert(sim.layers==1);++passed; }
    { Impl x;setup(x);begin(x);assert(x.EndDirectFrame(true));x.DestroyDirectBridge();
      assert(!x.directLastPairValid&&x.directLastSerial==0);++passed; }
    { _putenv_s("RMG_XR_NATIVE_CAMERA","1");Impl x;setup(x);begin(x);
      assert(x.nativeAnchorValid);const auto first=x.directNativeProjection;
      assert(x.EndDirectFrame(true));sim.shift=.1f;begin(x);
      assert(x.directNativeProjection!=first&&std::abs(x.nativeAnchor.position.x)<1e-6f);
      assert(x.EndDirectFrame(true));const int acquired=sim.acquires;
      assert(x.RenderDirectFrame()&&sim.acquires==acquired&&sim.layers==1);
      x.DestroyDirectBridge();assert(!x.nativeAnchorValid);++passed;_putenv_s("RMG_XR_NATIVE_CAMERA",""); }
    _putenv_s("RMG_XR_NATIVE_HUD","1");
    {Impl x;setup(x);begin(x);hud(x);assert(sim.acquires==3);assert(x.EndDirectFrame(true));assert(sim.releases==3&&sim.layers==2&&sim.world&&sim.hud);++passed;
      hudDraws=pairs=0;assert(x.RenderDirectFrame());assert(sim.layers==2&&sim.acquires==3&&sim.releases==3);++passed;
      begin(x);assert(x.EndDirectFrame(true));assert(sim.layers==1&&sim.world&&!sim.hud&&!x.directHudLastValid);++passed;}
    // Hold complete UI across copy-only VI updates, without acquiring or
    // sampling an already released runtime image. Fresh world clears old UI.
    {Impl x;setup(x);hud(x);assert(x.EndDirectFrame(true)&&sim.hud&&!sim.world&&x.directHudLastOnly);++passed;
      const auto acquires=sim.acquires,releases=sim.releases;const auto captures=x.mirrorFreshCaptures;hudDraws=pairs=0;
      for(unsigned i=0;i<60;++i){assert(x.RenderDirectFrame());assert(sim.layers==1&&sim.hud&&!sim.world&&sim.acquires==acquires&&sim.releases==releases&&x.directHudOwnership==0);}
      assert(x.mirrorFreshCaptures==captures);++passed;
      sim.render=false;assert(x.RenderDirectFrame()&&sim.layers==0);sim.render=true;assert(x.RenderDirectFrame()&&sim.layers==1&&sim.hud);++passed;
      begin(x);assert(x.EndDirectFrame(true)&&sim.world&&!sim.hud&&!x.directHudLastValid&&!x.directHudLastOnly);++passed;}
    {Impl x;setup(x);for(unsigned i=0;i<12;++i){hud(x);assert(x.EndDirectFrame(true)&&sim.layers==1&&sim.hud&&!sim.world);hudDraws=pairs=0;assert(x.RenderDirectFrame()&&sim.layers==1&&sim.hud&&!sim.world);}
      assert(sim.acquires==12&&sim.releases==12);++passed;
      hud(x);hudDraws=0;assert(x.EndDirectFrame(true)&&sim.layers==0&&!x.directHudLastValid&&!x.directHudLastOnly);++passed;
      assert(x.RenderDirectFrame()&&sim.layers==0);++passed;
      hud(x);assert(x.EndDirectFrame(true)&&x.directHudLastOnly);x.DestroyDirectBridge();assert(!x.directHudLastValid&&!x.directHudLastOnly);++passed;}
    {Impl x;setup(x);hud(x);assert(sim.acquires==1);assert(x.EndDirectFrame(true));assert(sim.releases==1&&sim.layers==1&&sim.hud&&!sim.world);++passed;}
    {Impl x;setup(x);begin(x);assert(x.EndDirectFrame(true));pairs=0;hud(x);assert(x.EndDirectFrame(true));assert(sim.acquires==3&&sim.releases==3&&sim.layers==2);++passed;}
    {Impl x;setup(x);x.hudSwapchain=XR_NULL_HANDLE;RMGXRDirectEyeFrame f;f.requestHud=1;assert(!x.BeginDirectFrame(&f));assert(!x.directFatal&&sim.acquires==0);begin(x);assert(x.EndDirectFrame(true)&&sim.world&&!sim.hud);++passed;}
    {Impl x;setup(x);sim.failWait=3;RMGXRDirectEyeFrame f;f.requestHud=1;assert(!x.BeginDirectFrame(&f));assert(x.directHudOwnership==1);assert(!x.EndDirectFrame(true));assert(sim.releases==0&&sim.layers==0);++passed;}
    {Impl x;setup(x);sim.timeout=true;hud(x);assert(sim.waits==2);x.DestroyDirectBridge();assert(sim.releases==1&&sim.layers==0&&x.directHudFbo==0&&!x.directHudLastValid);++passed;}
    {Impl x;setup(x);hud(x);sim.releaseFail=true;assert(!x.EndDirectFrame(true));assert(sim.layers==0);++passed;}
    {Impl x;setup(x);begin(x);assert(x.EndDirectFrame(true)&&x.directLastPairValid);pairs=0;
      x.directMenuQuery=queryMenu;menu=1;hud(x);assert(x.RenderDirectFrame());
      assert(blits==1&&sim.layers==1&&sim.hud&&!sim.world&&lastQuad.layerFlags==0&&!x.directLastPairValid&&sim.acquires==sim.releases);++passed;
      menu=0;hudDraws=0;begin(x);assert(x.RenderDirectFrame()&&sim.world&&!sim.hud);++passed;}
    {Impl x;setup(x);x.directMenuQuery=queryMenu;menu=1;begin(x);assert(x.RenderDirectFrame());assert(blits==1&&sim.acquires==3&&sim.releases==3&&sim.hud&&!sim.world&&sim.layers==1&&lastQuad.layerFlags==0&&!x.directLastPairValid);++passed;}
    {Impl x;setup(x);x.directMenuQuery=queryMenu;menu=1;assert(x.RenderDirectFrame());assert(blits==1&&sim.acquires==1&&sim.releases==1&&sim.hud&&!sim.world);++passed;
      menu=0;hudDraws=0;begin(x);assert(x.RenderDirectFrame());assert(sim.world&&!sim.hud&&sim.layers==1);++passed;}
    {_putenv_s("RMG_XR_NATIVE_CAMERA","1");Impl x;setup(x);g_liveHudPlacement=1;sim.shift=.1f;begin(x);hud(x);assert(x.EndDirectFrame(true));assert(lastQuad.space==x.localSpace&&std::abs(lastQuad.pose.position.x-.1f)<1e-6f&&lastQuad.pose.position.z==-2.5f);++passed;
      sim.shift=.5f;g_liveHudWidth=3;begin(x);hud(x);assert(x.EndDirectFrame(true));assert(lastQuad.size.width==3&&lastQuad.size.height==2.25f&&std::abs(lastQuad.pose.position.x-.1f)<1e-6f);++passed;
      g_liveHudDistance=4;begin(x);hud(x);assert(x.EndDirectFrame(true)&&lastQuad.pose.position.z==-4&&std::abs(lastQuad.pose.position.x-.1f)<1e-6f);++passed;
      g_liveHudPlacement=0;begin(x);hud(x);assert(x.EndDirectFrame(true)&&lastQuad.space==x.viewSpace&&lastQuad.pose.position.x==0&&lastQuad.pose.position.z==-4);++passed;
      g_liveHudPlacement=1;begin(x);hud(x);assert(x.EndDirectFrame(true)&&std::abs(lastQuad.pose.position.x-.1f)<1e-6f);++passed;
      x.DestroyDirectBridge();assert(!x.nativeAnchorValid&&!x.directMenuActive&&!x.directMenuQuery);++passed;_putenv_s("RMG_XR_NATIVE_CAMERA","");}
    {Impl x;setup(x);x.directMenuQuery=queryMenu;menu=1;
     std::array<int,4> gameRect{716,0,972,729};
     x.directDesktopGameRectQuery=+[](int* dst){std::copy(lastBlitSource.begin(),lastBlitSource.end(),dst);return 1;};
     lastBlitSource=gameRect;
     assert(x.RenderDirectFrame()&&sim.hud&&!sim.world);
     assert((lastBlitSource==std::array<int,4>{716,0,1688,729}));
     lastBlitSource={0,180,1280,960};
     assert(x.RenderDirectFrame()&&sim.hud&&!sim.world);
     assert((lastBlitSource==std::array<int,4>{0,180,1280,1140}));
     x.DestroyDirectBridge();assert(!x.directDesktopGameRectQuery);++passed;}
    {Impl x;setup(x);x.directMenuQuery=queryMenu;menu=1;sim.render=false;assert(x.RenderDirectFrame());assert(sim.layers==0&&sim.acquires==0&&blits==0);++passed;}
    {
      _putenv_s("RMG_XR_NATIVE_CAMERA","1");
      Impl x;setup(x);x.directPaperMarioSupported=true;x.directMenuQuery=queryMenu;
      x.directHudRotation={97.128326f,-4.635487f,5.38239f};
      g_liveHudPlacement=1;g_liveHudOffsetX=.6f;g_liveHudOffsetY=.4f;
      for(int mr:{0,1,2}){
        g_liveMrMode=mr;
        for(int startup:{RMGXR_MENU_PRESENTATION_OPAQUE_CARD,RMGXR_MENU_PRESENTATION_START_SCREEN}){
          menu=startup;sim.shift=0;sim.pitch=0;
          g_recenterRequests.fetch_add(1);
          begin(x);assert(x.RenderDirectFrame()&&sim.hud);
          assert(x.directHudLastStartup&&lastQuad.space==x.localSpace&&lastQuad.layerFlags==0);
          const auto pose=lastQuad.pose;
          assert(pose.orientation.w==1&&pose.orientation.x==0&&pose.orientation.y==0&&pose.orientation.z==0);
          assert(pose.position.x==0&&pose.position.y==0&&pose.position.z==-2.5f);
          assert((startup==RMGXR_MENU_PRESENTATION_OPAQUE_CARD)==x.directTitleBackdrop);
          // Startup stays centered at the room anchor even with a very
          // different gameplay HUD transform. A moving head must not drag it.
          sim.shift=.45f;sim.pitch=.25f;
          begin(x);assert(x.RenderDirectFrame()&&sim.hud&&lastQuad.space==x.localSpace);
          assert(lastQuad.pose.position.x==0&&lastQuad.pose.position.z==-2.5f);
          assert(lastQuad.pose.orientation.w==1&&lastQuad.size.width==2.f&&lastQuad.size.height==1.5f);
          g_liveHudPlacement=0;
          begin(x);assert(x.RenderDirectFrame()&&sim.hud&&lastQuad.space==x.viewSpace);
          g_liveHudPlacement=1;
        }
        // Paper Mario 07:37:18. A rotating page can alternate between
        // perspective geometry and a raster menu on consecutive game frames.
        // The complete menu must keep the configured HUD pose across both.
        menu=1;
        sim.shift=0;sim.pitch=0;
        g_recenterRequests.fetch_add(1);
        for(int draws:{77,24,77,77,77,77,77,24}){
          begin(x);hud(x);
          pairs=draws==77?47:94;hudDraws=draws;
          assert(x.RenderDirectFrame()&&x.directMenuCopied&&sim.hud);
          assert(!x.directHudLastStartup&&lastQuad.space==x.localSpace&&lastQuad.layerFlags==0);
          assert(lastQuad.pose.position.x==.6f && lastQuad.pose.position.y==.4f);
          assert(lastQuad.pose.orientation.y!=0 && lastQuad.size.width==g_liveHudWidth.load());
          sim.shift=.4f;sim.pitch=.2f;
        }
      }
      x.directPaperMarioSupported=false;g_liveMrMode=1;menu=RMGXR_MENU_PRESENTATION_OPAQUE_CARD;
      for(int camera:{0,5,3,2}){
        g_liveGameCameraLock=camera;
        begin(x);assert(x.RenderDirectFrame()&&sim.hud);
        assert(x.directHudLastStartup==rmgxr::tabletop::IsTabletop(camera));
      }
      g_liveGameCameraLock=0;
      menu=0;g_liveMrMode=0;
      begin(x);hud(x);assert(x.RenderDirectFrame()&&sim.hud);
      assert(!x.directHudLastStartup&&lastQuad.space==x.localSpace&&lastQuad.pose.orientation.y!=0);
      g_liveHudOffsetX=0;g_liveHudOffsetY=.15f;
      _putenv_s("RMG_XR_NATIVE_CAMERA","");
      ++passed;
    }
    {
      _putenv_s("RMG_XR_NATIVE_CAMERA","1");
      Impl x;setup(x);x.directPaperMarioSupported=true;
      g_liveHudPlacement=1;g_liveWorldScale=.17f;g_liveHudOffsetX=-1.48f;
      g_liveGameCameraLock=5;
      static bool battle=true;
      x.directPaperBattleQuery=+[]{return int(battle);};
      begin(x);battle=false;hud(x);
      assert(x.paperBattle.active&&x.EndDirectFrame(true));
      assert(std::abs(lastQuad.size.width-.6528f)<.0001f&&lastQuad.pose.position.x==0);
      begin(x);hud(x);assert(!x.paperBattle.active&&x.EndDirectFrame(true));
      assert(lastQuad.pose.position.x==-1.48f);
      battle=true;
      for(int mode:{0,1,2,4,3,5}){
          g_liveGameCameraLock=mode;
          begin(x);hud(x);assert(x.EndDirectFrame(true));
          assert(x.paperBattle.active);
      }
      g_liveStereoWindow=1;begin(x);hud(x);assert(x.EndDirectFrame(true)&&x.paperBattle.active);g_liveStereoWindow=0;
      x.paperBattle.options=XR::quest::LiveQuickSettings();
      x.paperBattle.options.window=true;
      x.paperBattle.options.camera=0;
      x.paperBattle.options.parallax=.5f;
      x.paperBattle.hasOptions=true;
      begin(x);assert(x.directStereoWindow&&x.directOptions.camera==0&&x.directBackgroundParallax==.5f);
      assert(x.EndDirectFrame(true));
      battle=false;begin(x);assert(!x.directStereoWindow&&x.directOptions.camera==5&&x.directBackgroundParallax==1.f);
      assert(x.EndDirectFrame(true));
      battle=true;
      x.directPaperMarioSupported=false;begin(x);hud(x);assert(x.EndDirectFrame(true)&&!x.paperBattle.active);
      g_liveGameCameraLock=0;g_liveWorldScale=1;_putenv_s("RMG_XR_NATIVE_CAMERA","");
      ++passed;
    }
    {
      // Follow yaw keeps the ordinary HUD in the room. Only confirmed
      // speaker frames should move the text plane away from this anchor.
      _putenv_s("RMG_XR_NATIVE_CAMERA","1");
      Impl x;setup(x);x.directPaperMarioSupported=true;
      static unsigned speechQueries=0;
      static bool speaking=true;
      x.directPaperDialogueQuery=+[](std::uint64_t,float*speaker,float*tail){
          ++speechQueries;
          speaker[0]=0;speaker[1]=0;speaker[2]=-200;
          tail[0]=tail[1]=0;
          return int(speaking);
      };
      g_liveHudPlacement=1;g_liveGameCameraLock=rmgxr::camera_lock::FollowYaw;
      g_liveMrMode=1;g_liveHudOffsetX=-1.48f;
      begin(x);hud(x);assert(x.RenderDirectFrame()&&sim.hud&&lastQuad.space==x.localSpace);
      assert(x.directCameraLock==rmgxr::camera_lock::FollowYaw&&!x.directPaperMarioTabletop);
      assert(speechQueries==1&&x.directDialogueValid&&lastQuad.pose.position.x==0);
      speaking=false;sim.shift=.4f;
      begin(x);hud(x);assert(x.RenderDirectFrame()&&sim.hud&&lastQuad.space==x.localSpace);
      assert(!x.directDialogueValid&&lastQuad.pose.position.x==-1.48f);
      speaking=true;g_liveHudPlacement=0;
      begin(x);hud(x);assert(x.RenderDirectFrame()&&sim.hud&&lastQuad.space==x.viewSpace);
      assert(!x.directDialogueValid&&speechQueries==2);
      g_liveHudPlacement=1;x.directPaperMarioSupported=false;
      begin(x);hud(x);assert(x.RenderDirectFrame()&&sim.hud&&lastQuad.space==x.localSpace);
      assert(!x.directDialogueValid&&speechQueries==2);
      g_liveMrMode=0;g_liveGameCameraLock=0;
      _putenv_s("RMG_XR_NATIVE_CAMERA","");
      ++passed;
    }
    {Impl x;setup(x);x.directMenuQuery=queryMenu;menu=2;begin(x);assert(x.RenderDirectFrame());assert(sim.layers==1&&sim.hud&&!sim.world&&lastQuad.layerFlags==0&&blits==1);++passed;
      menu=0;hudDraws=0;begin(x);assert(x.RenderDirectFrame());assert(sim.world&&!sim.hud&&x.directPresentationMode==0);++passed;}
    _putenv_s("RMG_XR_NATIVE_CAMERA","1");_putenv_s("RMG_XR_NATIVE_HUD","1");
    {Impl x;setup(x);g_liveHudOffsetX=.2f;g_liveHudOffsetY=.3f;begin(x);hud(x);assert(x.EndDirectFrame(true));
     assert(lastQuad.space==x.viewSpace&&std::abs(lastQuad.pose.position.x-.2f)<1e-6f&&std::abs(lastQuad.pose.position.y-.3f)<1e-6f&&lastQuad.pose.position.z==-2.5f);++passed;
     g_liveHudPlacement=1;sim.pitch=.4f;sim.vertical=1.2f;sim.shift=.1f;begin(x);hud(x);assert(x.EndDirectFrame(true));
     const auto m=rmgxr::projection::PoseMatrix(x.nativeAnchor);
     assert(lastQuad.space==x.localSpace&&std::abs(lastQuad.pose.position.x-(x.nativeAnchor.position.x+m[0]*.2f+m[4]*.3f-m[8]*2.5f))<1e-5f);
     assert(std::abs(lastQuad.pose.position.y-(x.nativeAnchor.position.y+m[1]*.2f+m[5]*.3f-m[9]*2.5f))<1e-5f);
     assert(std::abs(lastQuad.pose.position.z-(m[2]*.2f+m[6]*.3f-m[10]*2.5f))<1e-5f);++passed;
     const auto anchored=lastQuad.pose;sim.pitch=-.2f;sim.vertical=.5f;begin(x);hud(x);assert(x.EndDirectFrame(true));
     assert(lastQuad.pose.position.y==anchored.position.y&&lastQuad.pose.position.z==anchored.position.z);++passed;}
    {Impl x;setup(x);sim.pitch=.25f;sim.vertical=1.3f;begin(x);assert(x.nativeAnchorValid);assert(std::abs(x.nativeAnchor.position.y-1.3f)<1e-5f);assert(std::abs(x.nativeAnchor.orientation.x-std::sin(.125f))<1e-5f);assert(x.EndDirectFrame(true));++passed;
     const auto old=x.nativeAnchor;sim.pitch=-.2f;sim.vertical=.9f;sim.shift=.4f;begin(x);assert(x.nativeAnchor.position.y==old.position.y&&x.nativeAnchor.orientation.x==old.orientation.x);assert(x.EndDirectFrame(true));++passed;
     x.directHudLastValid=true;x.directLastPairValid=true;g_recenterRequests.fetch_add(1);begin(x);assert(std::abs(x.nativeAnchor.position.y-.9f)<1e-5f&&std::abs(x.nativeAnchor.position.x-.4f)<1e-5f);assert(std::abs(x.nativeAnchor.orientation.x-std::sin(-.1f))<1e-5f);assert(!x.directHudLastValid&&!x.directLastPairValid);assert(x.EndDirectFrame(true));++passed;
     const auto centered=x.nativeAnchor;sim.shift=.5f;begin(x);assert(x.nativeAnchor.position.x==centered.position.x);assert(x.EndDirectFrame(true));++passed;}
    {Impl x;setup(x);begin(x);assert(x.EndDirectFrame(true));XrEventDataReferenceSpaceChangePending e{XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING};e.session=x.session;e.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_LOCAL;e.changeTime=124;e.poseValid=XR_FALSE;
     x.QueueDirectOriginChange(e);sim.shift=.7f;begin(x);assert(x.nativeAnchor.position.x==0&&x.directOriginChanges.size()==1);assert(x.EndDirectFrame(true));++passed;
     // >= changeTime is the first legal point to reset, including unknown old/new pose.
     x.directOriginChanges[0]=123;begin(x);assert(std::abs(x.nativeAnchor.position.x-.7f)<1e-5f&&x.directOriginChanges.empty());assert(x.EndDirectFrame(true));++passed;
     e.session=reinterpret_cast<XrSession>(999);x.QueueDirectOriginChange(e);assert(x.directOriginChanges.empty());e.session=x.session;e.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_STAGE;x.QueueDirectOriginChange(e);assert(x.directOriginChanges.empty());++passed;
     e.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_LOCAL;e.changeTime=122;x.QueueDirectOriginChange(e);sim.views=false;assert(x.RenderDirectFrame());assert(x.directOriginChanges.size()==1);sim.views=true;sim.shift=.2f;begin(x);assert(x.directOriginChanges.empty()&&std::abs(x.nativeAnchor.position.x-.2f)<1e-5f);assert(x.EndDirectFrame(true));++passed;
     x.QueueDirectOriginChange(e);x.DestroyDirectBridge();assert(x.directOriginChanges.empty()&&!x.nativeAnchorValid);++passed;}
    { _putenv_s("RMG_XR_NATIVE_CAMERA","1");_putenv_s("RMG_XR_UNITS_PER_METER","100");Impl x;setup(x);x.nativeAnchorValid=true;x.nativeAnchor.orientation.w=1;sim.shift=.25f;
      RMGXRDirectEyeFrame first;assert(x.BeginDirectFrame(&first));serial=first.serial;pairs=7;assert(std::abs(first.headPositionGame[0]-25)<.001f);
      _putenv_s("RMG_XR_UNITS_PER_METER","200");for(unsigned i=0;i<5000;++i){RMGXRDirectEyeFrame next;assert(x.BeginDirectFrame(&next));assert(next.serial==first.serial&&next.framebuffer[0]==first.framebuffer[0]);for(unsigned j=0;j<3;++j)assert(next.headPositionGame[j]==first.headPositionGame[j]);for(unsigned e=0;e<2;++e)for(unsigned j=0;j<16;++j)assert(next.clipFromGameView[e][j]==first.clipFromGameView[e][j]);}assert(sim.acquires==2&&sim.waits==2);assert(x.EndDirectFrame(true));
      RMGXRDirectEyeFrame nextFrame;assert(x.BeginDirectFrame(&nextFrame));serial=nextFrame.serial;pairs=7;assert(std::abs(nextFrame.headPositionGame[0]-50)<.001f&&nextFrame.serial!=first.serial&&sim.acquires==4);assert(x.EndDirectFrame(true));_putenv_s("RMG_XR_UNITS_PER_METER","");++passed;}
    {Impl x;setup(x);g_liveHudPlacement=1;g_liveBackgroundEnabled=1;g_liveBackgroundPlacement=1;
     XrCompositionLayerQuad hudBeforeTracking{XR_TYPE_COMPOSITION_LAYER_QUAD};
     assert(!x.PlaceDirectHud(hudBeforeTracking));
     sim.pitch=.25f;sim.vertical=1.3f;begin(x);
     assert(x.directBackgroundFrame);
     std::array<rmgxr::projection::Matrix,2> expectedBackground{};
     assert(rmgxr::projection::BuildScreenPlane(x.directViews,x.nativeAnchor,2,1.5f,2.5f,0,.15f,expectedBackground));
     assert(x.directBackgroundProjection==expectedBackground);
     const auto origin=x.nativeAnchor;const auto plane=x.directPlaneProjection;assert(x.EndDirectFrame(true));
     for(unsigned i=0;i<10;++i){sim.shift=.6f;sim.pitch=-.3f;sim.vertical=.8f;begin(x);assert(x.EndDirectFrame(true));}
     begin(x);hud(x);assert(x.EndDirectFrame(true));assert(lastQuad.space==x.localSpace);
     const auto m=rmgxr::projection::PoseMatrix(origin);
     const float distance=g_liveHudDistance.load(),offsetY=g_liveHudOffsetY.load();
     assert(std::abs(lastQuad.pose.position.x-(origin.position.x-m[8]*distance))<1e-5f);
     assert(std::abs(lastQuad.pose.position.y-(origin.position.y+m[5]*offsetY-m[9]*distance))<1e-5f);
     assert(lastQuad.pose.orientation.x==origin.orientation.x);assert(x.directPlaneProjection!=plane);++passed;
     g_recenterRequests.fetch_add(1);begin(x);hud(x);assert(x.EndDirectFrame(true));assert(std::abs(x.nativeAnchor.position.x-.6f)<1e-5f&&lastQuad.space==x.localSpace);
     const auto centered=rmgxr::projection::PoseMatrix(x.nativeAnchor);
     assert(std::abs(lastQuad.pose.position.y-(x.nativeAnchor.position.y+centered[5]*offsetY-centered[9]*distance))<1e-5f);
     assert(lastQuad.pose.orientation.x==x.nativeAnchor.orientation.x);++passed;}
    // Opt-in worker only prefetches Wait; all frames/images remain on owner.
    _putenv_s("RMG_XR_PIPELINED_WAIT","1");
    {Impl x;setup(x);frameWaitCalls=0;frameBeginCalls=0;begin(x);assert(lastWaitThread!=GetCurrentThreadId());assert(sim.acquires==2);
     RMGXRDirectEyeFrame same;for(unsigned i=0;i<100;++i)assert(x.BeginDirectFrame(&same));assert(frameWaitCalls==1&&frameBeginCalls==1);
     assert(x.EndDirectFrame(true));begin(x);assert(serial==2&&sim.acquires==4&&frameWaitCalls==2&&frameBeginCalls==2);assert(x.EndDirectFrame(true));
     x.DestroyDirectBridge();assert(frameWaitCalls==frameBeginCalls&&frameBeginCalls==unsigned(sim.ends)&&sim.releases==4);++passed;}
    {Impl x;setup(x);frameWaitCalls=0;frameBeginCalls=0;sim.render=false;assert(x.RenderDirectFrame());assert(sim.layers==0&&sim.acquires==0);x.DestroyDirectBridge();assert(frameWaitCalls==frameBeginCalls&&frameBeginCalls==unsigned(sim.ends));++passed;}
    {Impl x;setup(x);frameWaitCalls=0;frameBeginCalls=0;begin(x);assert(x.EndDirectFrame(true));
     assert(x.StopDirectWait());assert(frameWaitCalls==frameBeginCalls&&frameBeginCalls==unsigned(sim.ends));assert(sim.releases==2);x.DestroyDirectBridge();++passed;}
    {Impl x;setup(x);frameWaitCalls=0;frameBeginCalls=0;frameWaitFail=true;RMGXRDirectEyeFrame frame;assert(!x.BeginDirectFrame(&frame)&&x.directFatal);x.DestroyDirectBridge();assert(frameWaitCalls==1&&frameBeginCalls==0&&sim.acquires==0);frameWaitFail=false;++passed;}
    _putenv_s("RMG_XR_PIPELINED_WAIT","");
    {
 _putenv_s("RMG_XR_NATIVE_CAMERA","1");Impl x;setup(x);g_liveBackgroundEnabled=1;g_liveBackgroundPlacement=1;g_liveBackgroundWidth=2;g_liveBackgroundHeight=1.5f;g_liveBackgroundCopies=4;g_liveBackgroundParallax=1;g_liveBackgroundDistance=2.5f;
 RMGXRDirectEyeFrame a;assert(x.BeginDirectFrame(&a)&&a.backgroundScreen);assert(std::abs(a.backgroundAngularScaleX-.8f)<.0001f&&std::abs(a.backgroundAngularScaleY-.8f)<.0001f);serial=a.serial;pairs=7;
 const float size=a.clipFromBackground[0][0],height=a.clipFromBackground[0][5],depth=a.clipFromBackground[0][15];
 g_liveBackgroundWidth=4;g_liveBackgroundHeight=4.5f;g_liveBackgroundCopies=2;g_liveBackgroundParallax=.5f;g_liveBackgroundDistance=5;RMGXRDirectEyeFrame b;assert(x.BeginDirectFrame(&b)&&b.serial==a.serial&&b.backgroundCopies==4&&b.backgroundParallax==1&&b.backgroundAngularScaleX==a.backgroundAngularScaleX&&b.backgroundAngularScaleY==a.backgroundAngularScaleY);
 for(unsigned e=0;e<2;++e)for(unsigned j=0;j<16;++j)assert(a.clipFromBackground[e][j]==b.clipFromBackground[e][j]);
 assert(x.EndDirectFrame(true));assert(x.BeginDirectFrame(&b)&&b.backgroundScreen&&b.backgroundCopies==2&&b.backgroundParallax==.5f&&std::abs(b.clipFromBackground[0][0]-2*size)<.001f&&std::abs(b.clipFromBackground[0][15]-2*depth)<.001f&&std::abs(b.clipFromBackground[0][5]-3*height)<.001f&&std::abs(b.backgroundAngularScaleX-.8f)<.0001f&&std::abs(b.backgroundAngularScaleY-1.2f)<.0001f);
 serial=b.serial;pairs=7;assert(x.EndDirectFrame(true));
 // Head-locked matrices cancel head translation; fixed-room placement does not.
 g_liveBackgroundPlacement=0;assert(x.BeginDirectFrame(&a));serial=a.serial;pairs=7;assert(x.EndDirectFrame(true));
 sim.shift=1;assert(x.BeginDirectFrame(&b));for(unsigned e=0;e<2;++e)for(unsigned j=0;j<16;++j)assert(std::abs(a.clipFromBackground[e][j]-b.clipFromBackground[e][j])<.0001f);
 serial=b.serial;pairs=7;assert(x.EndDirectFrame(true));g_liveBackgroundPlacement=1;assert(x.BeginDirectFrame(&a));assert(std::abs(a.clipFromBackground[0][12]-b.clipFromBackground[0][12])>.1f);
 serial=a.serial;pairs=7;assert(x.EndDirectFrame(true));g_liveBackgroundX=.25f;g_liveBackgroundY=.4f;assert(x.BeginDirectFrame(&b));assert(b.clipFromBackground[0][12]>a.clipFromBackground[0][12]&&b.clipFromBackground[0][13]>a.clipFromBackground[0][13]);
 serial=b.serial;pairs=7;assert(x.EndDirectFrame(true));
 x.directBackgroundRotation={0,0,30};
 assert(x.BeginDirectFrame(&a)&&a.backgroundScreen);
 for(unsigned eye=0;eye<2;++eye){
  for(unsigned j=12;j<16;++j)assert(std::abs(a.clipFromBackground[eye][j]-b.clipFromBackground[eye][j])<.0001f);
  assert(std::abs(a.clipFromBackground[eye][1]-b.clipFromBackground[eye][1])>.1f);
 }
 serial=a.serial;pairs=7;assert(x.EndDirectFrame(true));x.DestroyDirectBridge();assert(!x.directBackgroundFrame);++passed;
 g_liveBackgroundEnabled=0;_putenv_s("RMG_XR_NATIVE_CAMERA","");
 }
 // Source surround acquires/waits its independent HUD only, never a third eye.
 _putenv_s("RMG_XR_EXPERIMENTAL_SOURCE_SURROUND","1");
 {Impl x;setup(x);begin(x);x.directSurroundQuery=+[](float*b){const float rect[]{.15f,.85f,.1583333f,.8416667f};std::copy(rect,rect+4,b);return 1;};
  assert(x.CopyDirectSurround()&&x.directSurroundFresh&&blits==4&&sim.acquires==3&&sim.waits==3);
  assert(x.EndDirectFrame(true)&&sim.layers==2&&sim.hud&&sim.releases==3);++passed;
  begin(x);x.directSurroundQuery=+[](float*){return 0;};assert(x.CopyDirectSurround()&&x.directSurroundFresh&&!x.directSurroundActive&&blits==4);
  assert(x.EndDirectFrame(true)&&sim.layers==2&&sim.releases==6);++passed;x.DestroyDirectBridge();}
 {Impl x;setup(x);begin(x);x.directSurroundQuery=nullptr;assert(!x.CopyDirectSurround()&&sim.acquires==2&&blits==0);assert(x.EndDirectFrame(true)&&sim.layers==1&&sim.releases==2);++passed;x.DestroyDirectBridge();}
 _putenv_s("RMG_XR_EXPERIMENTAL_SOURCE_SURROUND","");
 {Impl x;setup(x);g_liveMrMode=1;g_liveMrKeyRgb=0x2266aa;RMGXRDirectEyeFrame state;state.requestStateOnly=1;assert(x.BeginDirectFrame(&state)&&state.mixedRealityMode==1&&state.mixedRealityKeyRgb==0x2266aa&&sim.acquires==0);pairs=0;assert(x.EndDirectFrame(true)&&sim.releases==0&&sim.layers==0);g_liveMrKeyRgb=rmgxr::mixed_reality::DefaultKeyRgb;++passed;}
 // New MR projection fallback must own/write both eyes before release and coexist with the floating screen.
 _putenv_s("RMG_XR_NATIVE_HUD","1");
 {Impl x;setup(x);g_liveMrMode=2;pairs=0;const auto oldBlits=blits;assert(x.RenderDirectFrame());assert(x.directMrMode==2&&x.directMenuActive&&x.directMrBackdrop&&sim.world&&sim.hud&&sim.layers==2&&sim.releases==3&&blits==oldBlits+1);++passed;}
 {Impl x;setup(x);g_liveMrMode=1;x.directMenuQuery=queryMenu;menu=1;pairs=0;assert(x.RenderDirectFrame());assert(x.directMenuActive&&x.directMrBackdrop&&sim.world&&sim.hud&&sim.layers==2&&sim.releases==3);menu=0;begin(x);assert(x.RenderDirectFrame());assert(!x.directMenuActive&&sim.world);++passed;}
 {Impl x;setup(x);g_liveMrMode=1;pairs=0;assert(x.RenderDirectFrame());assert(x.directMrBackdrop&&sim.world&&sim.releases==2);++passed;}
 {Impl x;setup(x);g_liveMrMode=2;sim.render=false;assert(x.RenderDirectFrame());assert(sim.acquires==0&&sim.layers==0);++passed;}
 {Impl x;setup(x);g_liveMrMode=2;sim.failAcquire=1;assert(!x.RenderDirectFrame());assert(sim.layers==0);++passed;}
 {Impl x;setup(x);g_liveMrMode=1;begin(x);hud(x);
  assert(x.EndDirectFrame(true)&&sim.hud&&sim.world);
  assert(lastQuad.layerFlags==XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT);
  assert(blits==0);++passed;g_liveMrMode=0;}
 {Impl x;setup(x);g_liveMrMode=1;assert(x.RenderDirectFrame());g_liveMrMode=0;assert(x.RenderDirectFrame());assert(x.directMrMode==0&&!x.directLastPairValid);++passed;}
 // Only a displayed room-locked field sky accepts a stage adjustment.
 {
  Impl x;setup(x);static std::array<float,16> adjustment;
  x.directPaperSkySetter=+[](const float* m){adjustment={};if(m)std::copy_n(m,16,adjustment.begin());};
  x.directPaperMarioTabletop=rmgxr::paper_tabletop::Hybrid;
  x.directBackgroundFrame=true;x.directOptions.backgroundPlacement=1;
  x.directMrMode=1;x.directMrHide=false;
  x.directSizing.background=.21f;x.directSizing.height=.16f;
  x.directBackgroundRotation={-22.62f,-18.34f,-7.67f};
  x.UpdatePaperSky();assert(adjustment[0]==1&&adjustment[5]==1&&adjustment[15]==1&&adjustment[12]==0);
  x.directSizing.background*=2;x.directSizing.backgroundControls.x+=.1f;
  x.UpdatePaperSky();assert(adjustment[0]==2&&adjustment[5]==1&&adjustment[12]>0);
  x.directBattleScene=true;x.UpdatePaperSky();assert(!adjustment[15]);x.directBattleScene=false;
  x.directMrHide=true;x.UpdatePaperSky();assert(!adjustment[15]);x.directMrHide=false;
  x.directOptions.backgroundPlacement=0;x.UpdatePaperSky();assert(!adjustment[15]);
  x.directOptions.backgroundPlacement=1;x.UpdatePaperSky();assert(adjustment[0]==2);
  // A user adjustment (scale, offset and tilt) stays constant in stage
  // coordinates when the room-space world and both panels move together.
  x.directSizing.backgroundControls.yaw=-15;
  x.directBackgroundRotation={-15,0,0};x.UpdatePaperSky();
  const auto reference=adjustment;
  x.RememberCalibration(false);
  const auto initial=x.directSizing;
  const float ratio=initial.hud/initial.hudDistance;
  auto old=initial;
  for(float f:{1.4f,.7f,1.f}){
   auto next=initial;next.world*=f;next.hud*=f;next.hudDistance+=.25f;
   next.background*=f;next.height*=f;
   auto& bg=next.backgroundControls;
   bg.x+=.15f;bg.y+=.12f;bg.distance+=.04f;bg.yaw+=23;
   x.LinkPaperLayers(old,next,false);
   x.directSizing=next;x.directInputWorldScale=f;
   x.directBackgroundRotation={bg.yaw,0,0};
   x.UpdatePaperSky();
   for(int k=0;k<16;++k)assert(std::abs(adjustment[k]-reference[k])<.0002f);
   assert(std::abs(x.speechRatios[0].Get(next)-ratio)<.00001f);
   assert(x.speechRatios[1].Get(next)==next.hud/next.hudDistance);
   old=next;
  }
  x.RestoreCalibration(false);
  x.directSizing=initial;x.directInputWorldScale=1;x.directBackgroundRotation={-15,0,0};
  x.UpdatePaperSky();assert(adjustment==reference);
  x.directPaperMarioTabletop=rmgxr::paper_tabletop::Mode;x.UpdatePaperSky();assert(!adjustment[15]);
  x.DestroyDirectBridge();assert(!x.directPaperSkySetter&&!x.paperSkyCalibrated);
  ++passed;
 }
 // Paper Mario block impact. The hidden sky and the visible scene arrive
 // on separate VIs. The renderer requests metadata only for the sky and
 // keeps the previous draw counters with their original serial.
 {Impl x;setup(x);g_liveMrMode=1;g_liveMrHideBackdrop=true;
  begin(x);assert(x.RenderDirectFrame());
  for(int i=0;i<28;++i){
   const auto previous=x.directLastSerial;
   const auto acquires=sim.acquires,releases=sim.releases;
   const auto oldPose=x.directLastViews[0].pose;
   sim.shift+=1;
   RMGXRDirectEyeFrame state;state.requestStateOnly=1;
   assert(x.BeginDirectFrame(&state)&&state.serial!=previous);
   assert(state.mixedRealityMode==1&&rmgxr::mixed_reality::Hide(state.mixedRealityMode,state.mixedRealityHideBackdrop));
   assert(x.RenderDirectFrame()&&sim.world&&!x.directMrBackdrop&&x.directLastPairValid);
   assert(x.directLastSerial==previous&&x.directLastViews[0].pose.position.x==oldPose.position.x);
   assert(sim.acquires==acquires&&sim.releases==releases);
   begin(x);assert(x.RenderDirectFrame()&&sim.world&&x.directLastSerial==serial);
   assert(sim.acquires==acquires+2&&sim.releases==releases+2);
  }
  ++passed;}
 // A VI with no new game draws must hold the previous world, not replace it
 // with a fresh empty magenta pair. Original pose/FOV belong to held pixels.
 {Impl x;setup(x);g_liveMrMode=1;begin(x);assert(x.RenderDirectFrame());const auto oldSerial=x.directLastSerial;const auto oldAcquires=sim.acquires;const auto oldReleases=sim.releases;const auto oldPose=x.directLastViews[0].pose;
  sim.shift=2;pairs=0;assert(x.RenderDirectFrame());assert(sim.world&&x.directLastPairValid&&x.directLastSerial==oldSerial&&sim.acquires==oldAcquires&&sim.releases==oldReleases&&!x.directMrBackdrop&&x.directLastViews[0].pose.position.x==oldPose.position.x);
  assert(x.RenderDirectFrame());assert(sim.world&&x.directLastSerial==oldSerial&&sim.acquires==oldAcquires);
  begin(x);assert(x.RenderDirectFrame());assert(x.directLastSerial>oldSerial&&sim.releases==oldReleases+2);++passed;}
 g_liveMrMode=0;_putenv_s("RMG_XR_NATIVE_HUD","");
 {_putenv_s("RMG_XR_NATIVE_CAMERA","1");Impl x;setup(x);g_liveGameCameraLock=2;x.directLockedInputFrameQuery=+[](float*c,float*r){const auto m=rmgxr::projection::PoseMatrix(XrPosef{rmgxr::projection::WorldRotation(0,40,0),{0,0,-500}});std::copy(m.begin(),m.end(),c);std::copy(m.begin(),m.end(),r);return 1;};begin(x);assert(x.RenderDirectFrame()&&cameraInputActive);
  x.directMenuQuery=queryMenu;menu=1;assert(x.RenderDirectFrame()&&!cameraInputActive);menu=0;x.sessionState=XR_SESSION_STATE_VISIBLE;begin(x);assert(x.RenderDirectFrame()&&!cameraInputActive);
  x.sessionState=XR_SESSION_STATE_FOCUSED;x.questResize.target=4;begin(x);assert(x.RenderDirectFrame()&&!cameraInputActive);x.questResize.target=0;x.directLockedInputFrameQuery=nullptr;begin(x);assert(x.RenderDirectFrame()&&!cameraInputActive);x.DestroyDirectBridge();assert(!cameraInputActive);g_liveGameCameraLock=0;_putenv_s("RMG_XR_NATIVE_CAMERA","");++passed;}
 {
  _putenv_s("RMG_XR_NATIVE_CAMERA","1");
  Impl x;setup(x);
  static int speechQueries=0;
  speechQueries=0;
  x.directPaperDialogueQuery=+[](std::uint64_t,float*,float*){++speechQueries;return 0;};
  g_liveGameCameraLock=rmgxr::paper_tabletop::FixedCamera;
  x.directPaperMarioSupported=true;
  begin(x);assert(x.RenderDirectFrame()&&speechQueries==0);
  g_liveGameCameraLock=rmgxr::paper_tabletop::Mode;
  x.directPaperMarioSupported=false;
  begin(x);assert(x.RenderDirectFrame()&&speechQueries==0);
  x.directPaperMarioSupported=true;
  begin(x);assert(x.RenderDirectFrame()&&speechQueries==1);
  assert(x.directCameraLock==rmgxr::paper_tabletop::FixedCamera);
  x.directMenuQuery=queryMenu;menu=1;
  begin(x);assert(x.RenderDirectFrame()&&speechQueries==1);
  menu=0;
  g_liveGameCameraLock=rmgxr::paper_tabletop::Hybrid;
  RMGXRDirectEyeFrame metadata;
  metadata.requestStateOnly=1;
  assert(x.BeginDirectFrame(&metadata)&&metadata.gameCameraLock==5);
  RMGXRDirectEyeFrame frame;
  assert(x.BeginDirectFrame(&frame)&&frame.gameCameraLock==5);
  serial=frame.serial;pairs=7;
  assert(x.RenderDirectFrame()&&speechQueries==2);
  x.directPaperMarioSupported=false;
  for(int mode:{5,3,2,4,1,0}){
   g_liveGameCameraLock=mode;
   assert(x.BeginDirectFrame(&metadata)&&metadata.gameCameraLock==unsigned(mode));
   assert(x.BeginDirectFrame(&frame)&&frame.gameCameraLock==metadata.gameCameraLock);
   assert(!x.directPaperMarioTabletop&&!x.directBattleScene);
   serial=frame.serial;pairs=7;
   assert(x.RenderDirectFrame()&&speechQueries==2);
  }
  g_liveGameCameraLock=5;
  for(int floating:{0,1}){
   g_liveStereoWindow=!floating;g_liveMrMode=floating?2:1;
   assert(x.BeginDirectFrame(&metadata)&&metadata.gameCameraLock==2);
   begin(x);assert(x.RenderDirectFrame()&&speechQueries==2);
  }
  g_liveStereoWindow=0;g_liveMrMode=0;
  x.DestroyDirectBridge();
  g_liveGameCameraLock=0;
  _putenv_s("RMG_XR_NATIVE_CAMERA","");
  ++passed;
 }
 {Impl x;setup(x);static int resets=0;resets=0;x.directResetLockedInput=+[]{++resets;};begin(x);assert(resets==1);assert(x.RenderDirectFrame());begin(x);assert(resets==1);assert(x.RenderDirectFrame());
  x.UpdateControlsFocus(false);assert(!cameraInputActive);x.UpdateControlsFocus(true);begin(x);assert(resets==2);assert(x.RenderDirectFrame());XR::RequestControlsReset();begin(x);assert(resets==3);assert(x.RenderDirectFrame());
  sim.render=false;assert(x.RenderDirectFrame()&&resets==3);sim.render=true;begin(x);assert(resets==4);assert(x.RenderDirectFrame());++passed;}
 // Cadence recording must neither add a wait/acquire nor change fresh/held
 // ownership. Exercise the actual instrumented owner code with observation on.
 {Impl x;setup(x);x.directCadenceEnabled=true;begin(x);
  assert(x.EndDirectFrame(true)&&sim.acquires==2&&sim.waits==2&&sim.releases==2&&sim.ends==1);
  auto report=x.directCadence.Report();assert(report.find("frames=1 fresh=1 held=0 empty=0")!=std::string::npos);
  pairs=0;assert(x.RenderDirectFrame()&&sim.acquires==2&&sim.releases==2&&sim.ends==2);
  report=x.directCadence.Report();assert(report.find("frames=1 fresh=0 held=1 empty=0")!=std::string::npos);
  x.DestroyDirectBridge();assert(!x.directCadenceEnabled&&!x.directCadence.Pending());++passed;}
 // Image-free VI coalescing leaves the compositor's last pair and original
 // metadata untouched; actual new geometry and the bounded heartbeat still run.
 {_putenv_s("RMG_XR_NATIVE_CAMERA","1");Impl x;setup(x);x.directIdleEnabled=true;x.directCadenceEnabled=true;
  begin(x);assert(x.EndDirectFrame(true));x.directState.predictedDisplayPeriod=20000000;
  const auto waits=frameWaitCalls.load();const auto oldSerial=x.directLastSerial;
  assert(x.RenderDirectFrame()&&frameWaitCalls==waits&&sim.ends==1&&sim.acquires==2&&sim.releases==2&&x.directLastSerial==oldSerial);assert(x.mirrorPresents==1&&x.mirrorBorrowedPresents==0);
  assert(x.directCadence.Report().find("coalesced=1")!=std::string::npos);
  begin(x);assert(frameWaitCalls==waits+1&&sim.acquires==4);assert(x.EndDirectFrame(true)&&sim.ends==2);
  x.directState.predictedDisplayPeriod=20000000;x.directLastSubmitMs-=100;
  assert(x.RenderDirectFrame()&&frameWaitCalls==waits+2&&sim.ends==3&&sim.acquires==4);
  x.DestroyDirectBridge();assert(!x.directIdleEnabled&&x.directLastSubmitMs==0);++passed;_putenv_s("RMG_XR_NATIVE_CAMERA","");}
 {_putenv_s("RMG_XR_NATIVE_CAMERA","1");Impl x;setup(x);x.directIdleEnabled=true;begin(x);assert(x.EndDirectFrame(true));
  x.directState.predictedDisplayPeriod=20000000;const auto waits=frameWaitCalls.load();
  assert(x.RenderDirectFrame(true)&&frameWaitCalls==waits+1&&sim.ends==2); // source-complete must not be skipped
  x.directState.predictedDisplayPeriod=20000000;x.poll=false;
  assert(!x.RenderDirectFrame()&&x.directFatal&&frameWaitCalls==waits+1);
  x.DestroyDirectBridge();++passed;_putenv_s("RMG_XR_NATIVE_CAMERA","");}
 // Deferred source frames still swap the PC buffer. Only cached snapshots
 // may cover that buffer; never close/publish the incomplete XR pair here.
 {Impl x;setup(x);begin(x);assert(x.EndDirectFrame(true));begin(x);
  x.directShouldDeferPresent=+[]{return 1;};
  const auto acquisitions=sim.acquires,releases=sim.releases,ends=sim.ends;const auto captures=x.mirrorFreshCaptures;
  for(int i=0;i<3;++i){assert(x.RenderDirectFrame());assert(x.mirrorPresents==unsigned(i+1));assert(x.mirrorBorrowedPresents==unsigned(i+1));assert(sim.acquires==acquisitions&&sim.releases==releases&&sim.ends==ends&&x.mirrorFreshCaptures==captures);}
  assert(x.RenderDirectFrame(true));assert(x.mirrorPresents==3&&x.mirrorFreshCaptures==captures+1&&sim.releases==releases+2);
  assert(x.RenderDirectFrame());assert(x.mirrorPresents==4);x.DestroyDirectBridge();++passed;}
 // These paths require VI work even inside the idle coalescing interval.
 for(unsigned guard=0;guard<7;++guard){
  _putenv_s("RMG_XR_NATIVE_CAMERA","1");Impl x;setup(x);x.directIdleEnabled=true;begin(x);assert(x.EndDirectFrame(true));
  x.directState.predictedDisplayPeriod=20000000;const auto waits=frameWaitCalls.load();
  if(guard==0){x.directMenuQuery=queryMenu;menu=1;}
  if(guard==1)g_liveMrMode=1;
  if(guard==2)x.directStereoWindow=true;
  if(guard==3)x.questResize.target=4;
  if(guard==4)x.directSurroundActive=true;
  if(guard==5)x.directSurroundQuery=+[](float*){return 1;};
  if(guard==6)g_liveGameCameraLock=2;
  assert(x.RenderDirectFrame()&&frameWaitCalls==waits+1&&sim.ends==2);
  x.DestroyDirectBridge();g_liveMrMode=0;g_liveGameCameraLock=0;++passed;_putenv_s("RMG_XR_NATIVE_CAMERA","");
 }
 // The actual renderer menu-evidence policy supplies the mocked bridge query.
 // The renderer submission itself and all GL/runtime operations remain mocked.
 {
  _putenv_s("RMG_XR_NATIVE_CAMERA","1");
  _putenv_s("RMG_XR_NATIVE_HUD","1");
  Impl x;setup(x);x.directMenuQuery=queryMenu;
  rmgxr::encoded_raster::MenuEvidence evidence;
  const auto observe=[&](bool extraDepth){
   for(const auto&r:encoded_fixture::menu)
    evidence.Observe(rmgxr::encoded_raster::Camera(r.p,r.m),r.depth||extraDepth);
  };
  unsigned tasks=0;
  const auto baselineWaits=frameWaitCalls.load(),baselineBegins=frameBeginCalls.load();
  const auto submit=[&] {
   const auto oldEnds=sim.ends;
   ++tasks;
   assert(x.RenderDirectFrame());
   assert(sim.ends==oldEnds+1);
  };
  // The accepted opaque clear is represented by Begin(); clear decoding
  // already has literal-color/geometry coverage in test_encoded_camera_ui.
  evidence.Begin();observe(false);assert(evidence.Complete(false));
  menu=evidence.Complete(false);submit();
  assert(sim.hud&&!sim.world&&sim.layers==1&&lastQuad.layerFlags==0);
  assert(x.directHudLastValid&&x.directHudLastMenu&&x.directHudLastOnly&&blits==1);
  // Capture-shaped snowy-world negative: eligible lens, but depth present.
  evidence.Begin();observe(true);assert(!evidence.Complete(true));menu=0;
  sim.shift=.1f;begin(x);submit();
  assert(sim.world&&!sim.hud&&x.directPresentationMode==0);
  assert(!x.directHudLastValid&&!x.directHudLastOnly);
  auto expectedSerial=x.directLastSerial;
  auto expectedX=sim.submittedX;
  bool expectedHud=false;
  for(unsigned i=0;i<120;++i){
   evidence.Reset();observe((i&1)==0);
   assert(!evidence.Complete((i&1)==0));menu=evidence.Complete((i&1)==0);
   sim.shift+=.002f;hudDraws=pairs=0;
   const auto oldAcquires=sim.acquires;
   const auto oldReleases=sim.releases;
   const bool fresh=i%6==0;
   if(fresh){
    expectedHud=(i%12)==0;
    begin(x);
    if(expectedHud)hud(x);
    assert(serial>expectedSerial);expectedSerial=serial;
    expectedX=sim.shift-.032f;
   }
   submit();
   assert(sim.world&&sim.hud==expectedHud&&x.directPresentationMode==0);
   assert(sim.layers==(expectedHud?2:1)&&x.directLastSerial==expectedSerial);
   assert(std::abs(sim.submittedX-expectedX)<1e-5f);
   assert(x.directHudLastValid==expectedHud&&x.directHudOwnership==0);
   if(expectedHud)assert(!x.directHudLastMenu&&lastQuad.layerFlags!=0);
   assert(sim.acquires-oldAcquires==(fresh?2+unsigned(expectedHud):0));
   assert(sim.releases-oldReleases==(fresh?2+unsigned(expectedHud):0));
   assert(blits==1); // rejected partial tasks never copy an opaque menu
  }
  assert(tasks==122&&sim.ends==122&&sim.acquires==sim.releases);
  assert(frameWaitCalls.load()-baselineWaits==tasks&&frameBeginCalls.load()-baselineBegins==tasks);
  x.DestroyDirectBridge();
  _putenv_s("RMG_XR_NATIVE_CAMERA","");
  ++passed;
 }

 std::cout<<passed<<" lifecycle tests passed (actual DirectEyeFrame.inl; mocked runtime/GL)\n";
}
