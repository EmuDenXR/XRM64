#define NOMINMAX
#include <windows.h>
#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QWindow>
#include "DesktopEyeMirror.hpp"
#include "StandaloneSbsMath.hpp"
#include "../../Source/RMG-Core/PaperMarioTabletop.hpp"
#include "StandaloneSbsEnvironment.hpp"
#include "RMGXRStereoWindow.h"
#include "RMGXRDirectEyeAPI.h"
#include <atomic>
#include <cassert>
#include <iostream>
std::atomic<int>g_liveGameCameraLock{0},g_liveStereoWindow{1};std::atomic<float>g_liveStereoWindowDepth{4.f};
int SetWindow(unsigned mode,float depth){return rmgxr::stereo_window::Set(mode,depth)?1:0;}
std::atomic<float>g_liveSbsDepth{1},g_liveSbsSize{1},g_liveSbsConvergence{2.5f},g_liveWorldScale{1},g_liveWorldX{0},g_liveWorldY{0},g_liveWorldDepth{0},g_liveWorldYaw{0},g_liveWorldPitch{0},g_liveWorldRoll{0};
std::uint64_t statsSerial=0;
int Stats(std::uint64_t*s,std::uint64_t*p,std::uint64_t*h){*s=statsSerial;*p=2;*h=1;return 1;}
struct Host {
 QWindow*window=nullptr;QOpenGLContext*glContext;QOpenGLExtraFunctions*gl;bool initialized=true,directFatal=false,directBegun=false,directReady=false,directViewsValid=false,directNativeFrame=false,directHudReady=false,directMenuActive=false;
 DWORD directThread=GetCurrentThreadId();std::array<GLuint,2>directFbo{},directDepth{};GLuint directHudFbo=0,directHudDepth=0;unsigned swapchainWidth=0,swapchainHeight=0,hudSwapchainWidth=0,hudSwapchainHeight=0;
 std::uint64_t directSerial=0;std::array<XrView,2>directViews{};std::array<rmgxr::projection::Matrix,2>directNativeProjection{},directPlaneProjection{};std::array<float,3>directHeadPositionGame{};
 rmgxr::mirror::DesktopEyes directDesktopMirror;int(*directMenuQuery)()=nullptr;RMGXRGetDirectEyeStats directGetStats=Stats;
 float NativeUnitsPerMeter(){return 100;}bool CopyDirectMenu(){return false;}void LogInfo(const std::string&){}
 bool directLastPairValid=true;
 #include "DirectStereoWindow.inl"
 #include "DirectStandaloneSbs.inl"
};
int main(int argc,char**argv){
 const auto old=qgetenv("RMG_XR_DIRECT_EYES");const bool present=qEnvironmentVariableIsSet("RMG_XR_DIRECT_EYES");XR::StandaloneSbsEnvironment env;env.Begin(true);assert(qgetenv("RMG_XR_DIRECT_EYES")=="1"&&qgetenv("RMG_XR_LEGACY_2D")=="0");env.End();assert(qgetenv("RMG_XR_DIRECT_EYES")==old&&qEnvironmentVariableIsSet("RMG_XR_DIRECT_EYES")==present);
 for(int mode:{7,2,7,0}){env.End();env.Begin(mode==7||mode==2);if(mode)assert(qgetenv("RMG_XR_DIRECT_EYES")=="1"&&qgetenv("RMG_XR_NATIVE_CAMERA")=="1");}env.End();assert(qgetenv("RMG_XR_DIRECT_EYES")==old&&qEnvironmentVariableIsSet("RMG_XR_DIRECT_EYES")==present);
 QGuiApplication app(argc,argv);QSurfaceFormat f;f.setVersion(3,3);f.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(f);surface.create();QOpenGLContext context;context.setFormat(f);assert(context.create()&&context.makeCurrent(&surface));auto*g=context.extraFunctions();g->initializeOpenGLFunctions();
 g_liveGameCameraLock=5;
 Host host;host.standaloneSbs=true;host.directSetWindowPresentation=SetWindow;rmgxr::stereo_window::Set(1,4);host.SyncStereoWindowPresentation();assert(!rmgxr::stereo_window::Enabled()&&g_liveStereoWindow==1);host.glContext=&context;host.gl=g;RMGXRDirectEyeFrame frame;frame.requestHud=1;assert(host.BeginStandalone(&frame));const auto serial=frame.serial;const auto first=host.directNativeProjection;assert(!host.directStereoWindow&&!rmgxr::stereo_window::Enabled());
 assert(frame.gameCameraLock==5);g_liveGameCameraLock=3;
 g_liveSbsDepth=2;RMGXRDirectEyeFrame again;assert(host.BeginStandalone(&again)&&again.serial==serial&&again.gameCameraLock==5&&host.directNativeProjection==first); // both eyes share frozen source-frame parameters
 auto clear=[&](GLuint fbo,float r,float b,float a){g->glBindFramebuffer(GL_FRAMEBUFFER,fbo);g->glDisable(GL_SCISSOR_TEST);g->glColorMask(1,1,1,1);g->glClearColor(r,0,b,a);g->glClear(GL_COLOR_BUFFER_BIT);};
 clear(frame.framebuffer[0],1,0,1);clear(frame.framebuffer[1],0,1,1);clear(frame.hudFramebuffer,0,0,0);
 GLuint output=0,texture=0;g->glGenFramebuffers(1,&output);g->glGenTextures(1,&texture);g->glBindTexture(GL_TEXTURE_2D,texture);g->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,256,192,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);g->glBindFramebuffer(GL_FRAMEBUFFER,output);g->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);g->glViewport(0,0,256,192);
 // The production present uses the context default FBO. Copy its cached result
 // to a controlled target as well, to check half-SBS packing and the live scale.
 statsSerial=serial;assert(host.RenderStandalone());assert(!host.directBegun);
 assert(host.directDesktopMirror.Present(g,3,output,{0,0,256,192},true,1));
 auto pixel=[&](int x,int y,int r,int b){g->glBindFramebuffer(GL_READ_FRAMEBUFFER,output);unsigned char p[4];g->glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);assert(p[0]==r&&p[2]==b);};pixel(8,96,255,0);pixel(136,96,0,255);
 assert(host.directDesktopMirror.Present(g,3,output,{0,0,256,192},true,.5f));pixel(8,96,0,0);pixel(40,96,255,0);pixel(168,96,0,255);
 // Alternating empty source boundaries must keep the physical two-half layout.
 for(unsigned tick=0;tick<16;++tick){clear(output,0,1,1);g->glViewport(0,0,256,192);host.directBegun=false;assert(host.RenderStandalone());assert(host.PresentStandalone(output,{0,0,256,192}));pixel(8,96,255,0);pixel(136,96,0,255);}
 // Startup/no owned pair: duplicate the current desktop image into both halves,
 // then replace it immediately with true eye images when they arrive.
 host.directDesktopMirror.Invalidate();clear(output,1,0,1);g->glViewport(0,0,256,192);assert(host.PresentStandalone(output,{0,0,256,192}));pixel(40,96,255,0);pixel(168,96,255,0);
 for(auto&m:host.directDesktopMirror.hudClip){m={};m[0]=m[5]=m[10]=m[15]=1;}
 assert(host.directDesktopMirror.Capture(g,true,{frame.framebuffer[0],frame.framebuffer[1]},1280,960,false,0,0,0,false,1280));assert(host.PresentStandalone(output,{0,0,256,192}));pixel(8,96,255,0);pixel(136,96,0,255);
 std::cout<<"Standalone layout stability GPU PASS:16 empty VI boundaries keep both eye halves; first-frame flat fallback duplicated, immediately replaced by real stereo\n";
 // A zero-parallax HUD marker must land at each physical half's center,
 // regardless of window aspect, inset drawable viewport, or image zoom.
 clear(frame.hudFramebuffer,0,0,0);g->glEnable(GL_SCISSOR_TEST);g->glScissor(608,448,64,64);g->glClearColor(0,1,0,1);g->glClear(GL_COLOR_BUFFER_BIT);g->glDisable(GL_SCISSOR_TEST);
 assert(host.directDesktopMirror.Capture(g,true,{frame.framebuffer[0],frame.framebuffer[1]},1280,960,true,frame.hudFramebuffer,1280,960,false,1280));
 unsigned alignmentCases=0;
 for(auto size:{std::array<int,2>{640,360},{640,480},{480,640},{1000,360}})for(float zoom:{.25f,.5f,1.f,1.5f,2.f}){
  g->glBindTexture(GL_TEXTURE_2D,texture);g->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,size[0]+20,size[1]+20,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
  assert(host.directDesktopMirror.Present(g,3,output,{10,10,size[0],size[1]},true,zoom));
  for(int eye=0;eye<2;++eye){g->glBindFramebuffer(GL_READ_FRAMEBUFFER,output);unsigned char p[4];g->glReadPixels(10+size[0]/4+eye*size[0]/2,10+size[1]/2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);assert(p[0]<3&&p[1]>250&&p[2]<3);}
  ++alignmentCases;
 }
 QWindow drawable;drawable.resize(640,360);host.window=&drawable;g->glViewport(37,41,200,100);const auto box=host.StandaloneOutputRect();assert(box.x==0&&box.y==0&&box.w==int(std::lround(640*drawable.devicePixelRatio()))&&box.h==int(std::lround(360*drawable.devicePixelRatio())));host.window=nullptr;
 std::cout<<"Half-SBS alignment GPU PASS: "<<alignmentCases<<" wide/4:3/portrait/ultrawide + 25..200% zoom cases retain both physical half centers; inset viewport and drawable pixel ratio isolated\n";
 assert(host.BeginStandalone(&again)&&again.serial==serial+1&&again.gameCameraLock==3&&host.directNativeProjection!=first);
 host.directDesktopMirror.Destroy(g);host.DestroyStandalone();g->glDeleteFramebuffers(2,host.directFbo.data());g->glDeleteRenderbuffers(2,host.directDepth.data());g->glDeleteFramebuffers(1,&host.directHudFbo);g->glDeleteRenderbuffers(1,&host.directHudDepth);assert(g->glGetError()==GL_NO_ERROR);
 // Session switching must mask saved XR window settings only for desktop SBS.
 host.standaloneSbs=false;host.SyncStereoWindowPresentation();assert(host.directStereoWindow&&rmgxr::stereo_window::Enabled()&&rmgxr::stereo_window::Strength()==4&&g_liveStereoWindow==1);
 host.standaloneSbs=true;host.SyncStereoWindowPresentation();assert(!host.directStereoWindow&&!rmgxr::stereo_window::Enabled()&&g_liveStereoWindow==1);
 host.standaloneSourceFraming=true;g_liveStereoWindow=0;g_liveSbsDepth=.65f;
 host.SyncStereoWindowPresentation();assert(host.directStereoWindow&&rmgxr::stereo_window::Enabled()&&rmgxr::stereo_window::Strength()==.65f);
 g_liveSbsDepth=0;host.SyncStereoWindowPresentation();assert(rmgxr::stereo_window::Enabled()&&rmgxr::stereo_window::Strength()==0);
 host.standaloneSourceFraming=false;host.SyncStereoWindowPresentation();assert(!rmgxr::stereo_window::Enabled());
 g_liveStereoWindow=1;
 host.standaloneSbs=false;host.SyncStereoWindowPresentation();host.ResetStereoWindowPresentation();assert(!rmgxr::stereo_window::Enabled()&&g_liveStereoWindow==1);
 std::cout<<"Standalone production backend GPU PASS: owned stereo/HUD targets, same-frame parameter latch and serial, next-frame depth update, half-SBS left/right output, live image scale and teardown; linked without OpenXR loader\n";
}
