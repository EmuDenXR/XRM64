#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <cassert>
#include <iostream>
#include <vector>
#include "RMGXRSourceEpoch.h"
#include "RMGXRDeferredRasterClear.h"
#include "RMGXRFrameBaseColor.h"
#include "gDP.h"
#include <array>
gDPInfo gDP{};
QOpenGLExtraFunctions*gpu=nullptr;GLuint gHudFramebuffer=0;std::uint64_t gDirectSerial=7;
#define glGetIntegerv gpu->glGetIntegerv
#define glGetFloatv gpu->glGetFloatv
#define glGetBooleanv gpu->glGetBooleanv
#define glIsEnabled gpu->glIsEnabled
#define glBindFramebuffer gpu->glBindFramebuffer
#define glDisable gpu->glDisable
#define glEnable gpu->glEnable
#define ptrColorMaski gpu->glColorMaski
#define glDepthMask gpu->glDepthMask
#define glClearColor gpu->glClearColor
using GetDepthCore=void (APIENTRY*)(GLenum,GLdouble*);
using SetDepthCore=void (APIENTRY*)(GLdouble);
GetDepthCore getDepthCore=nullptr;
SetDepthCore setDepthCore=nullptr;
#define glGetDoublev getDepthCore
#define glClearDepth setDepthCore
#define glClear gpu->glClear
#include "NativeSourceEpochHud.inl"
#undef glGetIntegerv
#undef glGetFloatv
#undef glGetBooleanv
#undef glIsEnabled
#undef glBindFramebuffer
#undef glDisable
#undef glEnable
#undef ptrColorMaski
#undef glDepthMask
#undef glClearColor
#undef glClearDepth
#undef glGetDoublev
#undef glClear
bool gTargetsReady=true,gExternalTargets=true,gClearPending=true,gFrameHasDraws=true,gSeenStereoGeometryThisFrame=true;
unsigned kEyeWidth=32,kEyeHeight=24,gRenderBank=0;std::array<std::array<GLuint,2>,1>gEyeFramebuffers{};
bool AcquireWritableRenderBank(){return true;}
#define IS_GL_FUNCTION_VALID(name) true
#define ptrColorMaski gpu->glColorMaski
#define LOG(...) ((void)0)
unsigned eyeRasterQueries=0,eyeRasterWrites=0;
void getEyeClearState(GLenum name, GLint* value) {
 if(name==GL_VIEWPORT||name==GL_SCISSOR_BOX)++eyeRasterQueries;
 gpu->glGetIntegerv(name,value);
}
#define glGetIntegerv getEyeClearState
#define glGetFloatv gpu->glGetFloatv
#define glGetBooleanv gpu->glGetBooleanv
#define glIsEnabled gpu->glIsEnabled
#define glBindFramebuffer gpu->glBindFramebuffer
#define glDisable gpu->glDisable
#define glEnable gpu->glEnable
#define glColorMask gpu->glColorMask
#define glDepthMask gpu->glDepthMask
#define glClearColor gpu->glClearColor
#define glClearDepth gpu->glClearDepthf
#define glClearStencil gpu->glClearStencil
#define glClear gpu->glClear
#define glViewport(...) (++eyeRasterWrites,gpu->glViewport(__VA_ARGS__))
#define glScissor(...) (++eyeRasterWrites,gpu->glScissor(__VA_ARGS__))
#define glStencilMask gpu->glStencilMask
#include "RMGXRMixedReality.h"
unsigned gMixedRealityMode=0;bool gMixedRealityHideBackdrop=true;
std::uint32_t gMixedRealityKeyRgb=rmgxr::mixed_reality::DefaultKeyRgb;
inline unsigned LayeredClearTarget(){return 0;}
#include "NativeEyeClear.inl"
#undef glGetIntegerv
#undef glGetFloatv
#undef glGetBooleanv
#undef glIsEnabled
#undef glBindFramebuffer
#undef glDisable
#undef glEnable
#undef glColorMask
#undef glDepthMask
#undef glClearColor
#undef glClearDepth
#undef glClearStencil
#undef glClear
#undef glViewport
#undef glScissor
#undef glStencilMask
#undef ptrColorMaski
#undef IS_GL_FUNCTION_VALID
#undef LOG
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);
 QOffscreenSurface surface;surface.setFormat(fmt);surface.create();QOpenGLContext ctx;ctx.setFormat(fmt);assert(ctx.create()&&ctx.makeCurrent(&surface));
 gpu=ctx.extraFunctions();gpu->initializeOpenGLFunctions();
 getDepthCore=reinterpret_cast<GetDepthCore>(ctx.getProcAddress("glGetDoublev"));
 setDepthCore=reinterpret_cast<SetDepthCore>(ctx.getProcAddress("glClearDepth"));
 assert(getDepthCore&&setDepthCore);
 GLuint fb[2],tex[2],depth[2];gpu->glGenFramebuffers(2,fb);gpu->glGenTextures(2,tex);gpu->glGenRenderbuffers(2,depth);
 for(unsigned i=0;i<2;++i){gpu->glBindTexture(GL_TEXTURE_2D,tex[i]);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,32,24,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fb[i]);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[i],0);
  gpu->glBindRenderbuffer(GL_RENDERBUFFER,depth[i]);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,32,24);
  gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth[i]);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
  gpu->glClearColor(1,0,0,1);gpu->glClearDepthf(.2f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 }
 gHudFramebuffer=fb[0];auto&s=rmgxr::source_epoch::current;s.Begin(6,true);
 gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fb[1]);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fb[0]);
 ResetSourceEpochHud();unsigned char px[4];gpu->glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);assert(px[0]==255&&px[3]==255); // wrong serial untouched
 s.Begin(7,true);gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(2,3,4,5);
 gpu->glColorMaski(0,GL_FALSE,GL_TRUE,GL_FALSE,GL_TRUE);gpu->glColorMaski(1,GL_TRUE,GL_FALSE,GL_TRUE,GL_FALSE);
 gpu->glDepthMask(GL_FALSE);gpu->glClearColor(.2f,.3f,.4f,.5f);setDepthCore(.300000000012345);GLdouble savedDepth=0;getDepthCore(GL_DEPTH_CLEAR_VALUE,&savedDepth);
 ResetSourceEpochHud();assert(!s.NeedsHud(7));
 GLint draw=0,read=0,box[4];gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&draw);gpu->glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);gpu->glGetIntegerv(GL_SCISSOR_BOX,box);
 assert(draw==GLint(fb[1])&&read==GLint(fb[0])&&gpu->glIsEnabled(GL_SCISSOR_TEST)&&box[0]==2&&box[1]==3&&box[2]==4&&box[3]==5);
 GLboolean mask[4],dm;gpu->glGetBooleanv(GL_COLOR_WRITEMASK,mask);gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&dm);assert(!mask[0]&&mask[1]&&!mask[2]&&mask[3]&&!dm);
 GLint indexed[4];gpu->glGetIntegeri_v(GL_COLOR_WRITEMASK,1,indexed);assert(indexed[0]&&!indexed[1]&&indexed[2]&&!indexed[3]);
 GLfloat clear[4];GLdouble cd;gpu->glGetFloatv(GL_COLOR_CLEAR_VALUE,clear);getDepthCore(GL_DEPTH_CLEAR_VALUE,&cd);assert(clear[0]==.2f&&clear[3]==.5f&&cd==savedDepth);
 std::vector<unsigned char>pixels(32*24*4);gpu->glReadPixels(0,0,32,24,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());for(auto v:pixels)assert(v==0);
 float z;gpu->glReadPixels(16,12,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(z>.99999f);
 // A new bounded HUD draw survives subsequent calls: reset occurs exactly once.
 gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fb[0]);gpu->glColorMaski(0,GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);gpu->glClearColor(0,1,0,1);gpu->glClear(GL_COLOR_BUFFER_BIT);
 ResetSourceEpochHud();gpu->glReadPixels(2,3,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);assert(px[1]==255&&px[3]==255);
 gpu->glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);assert(px[3]==0);
 // Exercise the production paired eye clear as well, preserving index1 mask.
 _putenv_s("RMG_XR_EXPERIMENTAL_SOURCE_EPOCH","1");gEyeFramebuffers[0]={fb[0],fb[1]};
 gpu->glColorMaski(0,GL_FALSE,GL_TRUE,GL_FALSE,GL_TRUE);gpu->glDepthMask(GL_FALSE);
 gpu->glViewport(6,7,10,11);
 static unsigned clearSignals=0;rmgxr::eye_clear::callback=+[](){++clearSignals;};
 assert(ClearTargetsIfNeeded()&&!gClearPending&&!gFrameHasDraws&&!gSeenStereoGeometryThisFrame);assert(clearSignals==1);assert(ClearTargetsIfNeeded()&&clearSignals==1);
 GLint viewport[4]{};
 gpu->glGetIntegerv(GL_VIEWPORT,viewport);
 gpu->glGetIntegerv(GL_SCISSOR_BOX,box);
 assert(viewport[0]==6&&viewport[1]==7&&viewport[2]==10&&viewport[3]==11);
 assert(gpu->glIsEnabled(GL_SCISSOR_TEST)&&box[0]==2&&box[1]==3&&box[2]==4&&box[3]==5);
 assert(eyeRasterQueries==0&&eyeRasterWrites==0);
 gpu->glGetIntegeri_v(GL_COLOR_WRITEMASK,1,indexed);assert(indexed[0]&&!indexed[1]&&indexed[2]&&!indexed[3]);
 for(auto eye:fb){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,eye);gpu->glReadPixels(0,0,32,24,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());for(auto v:pixels)assert(v==0);}
 // MR color key replaces only empty acquired eye pixels; source and depth lifecycle stay intact.
 gMixedRealityMode=1;gClearPending=true;assert(ClearTargetsIfNeeded());
 for(auto eye:fb){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,eye);gpu->glReadPixels(0,0,32,24,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());for(unsigned i=0;i<pixels.size();i+=4)assert(pixels[i]==255&&pixels[i+1]==0&&pixels[i+2]==255&&pixels[i+3]==255);}
 for(auto texture:tex){gpu->glBindTexture(GL_TEXTURE_2D,texture);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_SRGB8_ALPHA8,32,24,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);}
 gpu->glEnable(GL_FRAMEBUFFER_SRGB);
 gMixedRealityKeyRgb=0x2266aa;gClearPending=true;assert(ClearTargetsIfNeeded());
 assert(gpu->glIsEnabled(GL_FRAMEBUFFER_SRGB));
 for(auto eye:fb){
  gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,eye);
  gpu->glReadPixels(16,12,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);
  assert(px[0]==34&&px[1]==102&&px[2]==170&&px[3]==255);
 }
 gpu->glDisable(GL_FRAMEBUFFER_SRGB);
 gMixedRealityMode=0;gClearPending=true;assert(ClearTargetsIfNeeded());
 for(auto eye:fb){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,eye);gpu->glReadPixels(0,0,32,24,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());for(auto v:pixels)assert(v==0);}
 std::cout<<"MR eye clear GPU PASS: acquired empty eye pixels exact magenta, VR toggle restores original transparent clear; depth and indexed mask lifecycle retained.\n";
 // A preparation clear belongs to a different source target; keep the
 // completed blue eye images until that target has an actual visible draw.
 for(auto eye:fb){gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,eye);gpu->glDisable(GL_SCISSOR_TEST);gpu->glColorMaski(0,GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(0,.25f,.75f,1);gpu->glClearDepthf(.4f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
 gClearPending=false;rmgxr::deferred_clear::Pending pending;rmgxr::deferred_clear::Key key{7,3733504,1461824,320,240};assert(pending.Stage(key,{0,0,0,1}));
 for(auto eye:fb){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,eye);unsigned char pixel[4]{};gpu->glReadPixels(16,12,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]==0&&std::abs(int(pixel[1])-64)<=1&&std::abs(int(pixel[2])-191)<=1&&pixel[3]==255);float depth;gpu->glReadPixels(16,12,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(std::abs(depth-.4f)<.00001f);}
 auto wrong=key;++wrong.color;std::array<float,4>base{};assert(!pending.Take(wrong,base));pending.Advance();assert(pending.Take(key,base));gDP.colorImage.address=key.color;assert(rmgxr::frame_base::current.Queue(key.color,base));gClearPending=true;assert(ClearTargetsIfNeeded());
 for(auto eye:fb){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,eye);unsigned char pixel[4]{};gpu->glReadPixels(16,12,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]==0&&pixel[1]==0&&pixel[2]==0&&pixel[3]==255);float depth;gpu->glReadPixels(16,12,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(depth>.99999f);}
 assert(!pending.Take(key,base)&&!gClearPending);assert(pending.Stage(key,{1,0,0,1}));pending.Advance();pending.Advance();assert(!pending.Take(key,base));
 assert(!gpu->glIsEnabled(GL_SCISSOR_TEST)&&eyeRasterQueries==0&&eyeRasterWrites==0);
 std::cout<<"Deferred clear actual paired-eye GPU PASS: preparation and wrong target preserve completed eye color/depth; next VI matching picture initializes both eyes from scalar source base and depth1 exactly once; expiration prevents stale clear\n";
 _putenv_s("RMG_XR_EXPERIMENTAL_SOURCE_EPOCH","");
 assert(gpu->glGetError()==GL_NO_ERROR);
 std::cout<<"Source epoch HUD GPU PASS: wrong serial untouched; old pixels/depth cleared over full acquired HUD; exact FBO/read/scissor/indexed masks/depth/clear state restored; new bounded HUD survives one-shot reset; paired eyes fully cleared without changing indexed masks\n";
}
