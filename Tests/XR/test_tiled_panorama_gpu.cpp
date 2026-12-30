#include "RMGXRUniformLocations.h"
#include "RMGXRInspectorRoutes.h"
#include <QGuiApplication>
#include <QOpenGLTimerQuery>
#include "panorama_reference_shader.hpp"
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <cassert>
#include <iostream>
#include <vector>
#include "gSP.h"
#include "VI.h"
#include "N64.h"
#include "RMGXRNativeSkyMath.h"
#include "RMGXRTiledPanorama.h"
#include "RMGXRPerfTiming.h"
gSPInfo gSP{};gDPInfo gDP{};u8*RDRAM=nullptr;u8*HEADER=nullptr;u32 RDRAMSize=0;
namespace sky=rmgxr::sky;
QOpenGLExtraFunctions*gpu=nullptr;
unsigned kEyeWidth=129,kEyeHeight=97,gRenderBank=0;
bool gNativeCamera=true,gExternalTargets=true,gSeenStereoGeometryThisFrame=false,gFrameHasDraws=false,available=true,clearPending=true;
uint64_t gDirectSerial=1,gDirectPairs=0;int ensures=0;
std::array<std::array<GLuint,2>,1>gEyeFramebuffers{};
std::array<sky::Matrix,2>gNativeClipFromGameView{},gDirectProjection{};
bool EnsureTargets(){++ensures;return available;}
bool DirectEnabled(){return true;}bool Enabled(){return true;}
bool ClearTargetsIfNeeded();
bool gTargetsReady=true;bool&gClearPending=clearPending;
bool AcquireWritableRenderBank(){return available;}
#include "RMGXRNativeCameraMath.h"
#include "RMGXRGameCameraPolicy.h"
#include "RMGXRDirectRasterMapping.h"
#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRBackdropMath.h"
namespace overlay=rmgxr::overlay;namespace backdrop=rmgxr::backdrop;
#include "RMGXRDirectProjectionShader.h"

VIInfo VI;





namespace camera=rmgxr::camera;namespace camera_policy=rmgxr::camera_policy;namespace raster_mapping=rmgxr::raster_mapping;
void ResetStereoPass(GLint p){rmgxr::uniform_locations::Local().SetInteger(unsigned(p),rmgxr::uniform_locations::Slot::DirectProjectionEnabled,0,[](unsigned id,const char*n){return gpu->glGetUniformLocation(id,n);},[](int l,int v){gpu->glUniform1i(l,v);});}
#define LOG(...) ((void)0)
#define glActiveTexture gpu->glActiveTexture
#define glAttachShader gpu->glAttachShader
#define glBindBuffer gpu->glBindBuffer
#define glBindFramebuffer gpu->glBindFramebuffer
#define glBindTexture gpu->glBindTexture
#define glBindVertexArray gpu->glBindVertexArray
#define glColorMask gpu->glColorMask
#define glCompileShader gpu->glCompileShader
#define glCreateProgram gpu->glCreateProgram
#define glCreateShader gpu->glCreateShader
#define glDeleteProgram gpu->glDeleteProgram
#define glDeleteShader gpu->glDeleteShader
#define glDeleteTextures gpu->glDeleteTextures
#define glDeleteVertexArrays gpu->glDeleteVertexArrays
#define glDepthMask gpu->glDepthMask
#define glDisable gpu->glDisable
#define glDrawArrays gpu->glDrawArrays
#define glEnable gpu->glEnable
#define glGenTextures gpu->glGenTextures
#define glGenVertexArrays gpu->glGenVertexArrays
#define glGetBooleanv gpu->glGetBooleanv
#define glGetIntegerv gpu->glGetIntegerv
#define glGetProgramiv gpu->glGetProgramiv
#define glGetShaderiv gpu->glGetShaderiv
#define glGetUniformLocation gpu->glGetUniformLocation
#define glIsEnabled gpu->glIsEnabled
#define glLinkProgram gpu->glLinkProgram
#define glPixelStorei gpu->glPixelStorei
#define glShaderSource gpu->glShaderSource
#define glTexImage2D gpu->glTexImage2D
#define glTexParameteri gpu->glTexParameteri
#define glUniform1i gpu->glUniform1i
#define glUniform2f gpu->glUniform2f
#define glUniform3fv gpu->glUniform3fv
#define glUniform4fv gpu->glUniform4fv
#define glUseProgram gpu->glUseProgram
#define glViewport gpu->glViewport
#define glGetFloatv gpu->glGetFloatv
#define glClearColor gpu->glClearColor
#define glClear gpu->glClear
#define glScissor gpu->glScissor
#define glStencilMask gpu->glStencilMask
#define glClearDepth(x) gpu->glClearDepthf(x)
#define glClearStencil gpu->glClearStencil
#define IS_GL_FUNCTION_VALID(name) true
#define ptrColorMaski gpu->glColorMaski
#include "RMGXRMixedReality.h"
unsigned gMixedRealityMode=0;bool gMixedRealityHideBackdrop=true;
std::uint32_t gMixedRealityKeyRgb=rmgxr::mixed_reality::DefaultKeyRgb;
inline unsigned LayeredClearTarget(){return 0;}
#include "NativeEyeClear.inl"
#undef ptrColorMaski
#undef IS_GL_FUNCTION_VALID
#undef glStencilMask
#undef glClearDepth
#undef glClearStencil
#include "NativeSkyState.inl"
inline void UploadPanoramaTiles(GLenum target,GLint level,GLint internal,GLsizei w,GLsizei h,GLsizei depth,GLint border,GLenum format,GLenum type,const void*p){gpu->glTexImage3D(target,level,internal,w,h,depth,border,format,type,p);}
inline auto ptrTexImage3D=&UploadPanoramaTiles;
namespace panorama=rmgxr::panorama;namespace two_d=rmgxr::two_d;
#include "NativeSharedPanorama.inl"
#define glDeleteFramebuffers gpu->glDeleteFramebuffers
#define glGenFramebuffers gpu->glGenFramebuffers
#define glFramebufferTexture2D gpu->glFramebufferTexture2D
#define glCheckFramebufferStatus gpu->glCheckFramebufferStatus
#define glGetFloatv gpu->glGetFloatv
#define glClearColor gpu->glClearColor
#define glClear gpu->glClear
#define glScissor gpu->glScissor
#define glReadPixels gpu->glReadPixels


#include "fixtures/uniform_write_bridge.h"
#include "NativeEyeVeil.inl"
backdrop::LensCache gSharedLens{};
uint64_t SharedRomKey(){return 0;}
#define glBlendFuncSeparate gpu->glBlendFuncSeparate
#define glBlendEquationSeparate gpu->glBlendEquationSeparate
#include "NativeStableClouds.inl"
#define glDepthRangef gpu->glDepthRangef
#define glDepthFunc gpu->glDepthFunc
namespace inspector=rmgxr::inspector;
#include "RMGXRStereoWindow.h"
#include "NativeSharedBackdrop.inl"
#undef glDepthRangef
#undef glDepthFunc
#undef glBlendFuncSeparate
#undef glBlendEquationSeparate
#undef glReadPixels
#undef glActiveTexture
#undef glAttachShader
#undef glBindBuffer
#undef glBindFramebuffer
#undef glBindTexture
#undef glBindVertexArray
#undef glColorMask
#undef glCompileShader
#undef glCreateProgram
#undef glCreateShader
#undef glDeleteProgram
#undef glDeleteShader
#undef glDeleteTextures
#undef glDeleteVertexArrays
#undef glDepthMask
#undef glDisable
#undef glDrawArrays
#undef glEnable
#undef glGenTextures
#undef glGenVertexArrays
#undef glGetBooleanv
#undef glGetIntegerv
#undef glGetProgramiv
#undef glGetShaderiv
#undef glGetUniformLocation
#undef glIsEnabled
#undef glLinkProgram
#undef glPixelStorei
#undef glShaderSource
#undef glTexImage2D
#undef glTexParameteri
#undef glUniform1i
#undef glUniform2f
#undef glUniform3fv
#undef glUniform4fv
#undef glUseProgram
#undef glViewport
#undef glDeleteFramebuffers
#undef glGenFramebuffers
#undef glFramebufferTexture2D
#undef glCheckFramebufferStatus
#undef glGetFloatv
#undef glClearColor
#undef glClear
#undef glScissor

int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(fmt);surface.create();QOpenGLContext ctx;ctx.setFormat(fmt);assert(ctx.create()&&ctx.makeCurrent(&surface));gpu=ctx.extraFunctions();gpu->initializeOpenGLFunctions();_putenv_s("RMG_XR_DIRECT_EYES","1");_putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");VI.width=320;VI.height=240;clearPending=false;
 auto*projection=&gSP.matrix.projection[0][0];std::fill(projection,projection+16,0);projection[0]=2.f/320;projection[5]=-2.f/240;projection[12]=-1;projection[13]=1;projection[15]=1;
 gDP.colorImage.width=320;gDP.colorImage.address=0x34000;gDP.depthImageAddress=0x5d5600;
 for(auto&plane:gDirectProjection){plane={};plane[0]=plane[5]=plane[10]=plane[15]=1;}
 GLuint fbo[3],tex[3],depth[3];gpu->glGenFramebuffers(3,fbo);gpu->glGenTextures(3,tex);gpu->glGenRenderbuffers(3,depth);
 for(int i=0;i<3;++i){gpu->glBindTexture(GL_TEXTURE_2D,tex[i]);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,kEyeWidth,kEyeHeight,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[i]);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[i],0);gpu->glBindRenderbuffer(GL_RENDERBUFFER,depth[i]);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,kEyeWidth,kEyeHeight);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth[i]);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);}
 gEyeFramebuffers[0]={fbo[0],fbo[1]};
 // Production lazy eye initialization consumes only this frame/target's color.
 gDP.colorImage.address=777;::rmgxr::frame_base::current.Queue(777,{1,1,1,1});clearPending=true;gTargetsReady=false;
 gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glClearColor(.1f,.2f,.3f,1);gpu->glClearDepthf(.7f);gpu->glDepthMask(GL_TRUE);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);gpu->glViewport(5,6,70,50);gpu->glScissor(10,11,2,2);gpu->glEnable(GL_SCISSOR_TEST);gpu->glClearColor(.2f,.3f,.4f,.5f);gpu->glActiveTexture(GL_TEXTURE1);gpu->glBindTexture(GL_TEXTURE_2D,tex[2]);
 const auto beforeEnsure=ensures;assert(!ClearTargetsIfNeeded()&&clearPending&&::rmgxr::frame_base::current.Matches(777)&&ensures==beforeEnsure);
 gTargetsReady=true;assert(ClearTargetsIfNeeded()&&!clearPending&&!::rmgxr::frame_base::current.Matches(777)&&ensures==beforeEnsure);
 GLint active=0,binding=0,restored=0,vp[4];GLfloat clearColor[4];gpu->glGetIntegerv(GL_ACTIVE_TEXTURE,&active);gpu->glGetIntegerv(GL_TEXTURE_BINDING_2D,&binding);gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&restored);gpu->glGetIntegerv(GL_VIEWPORT,vp);gpu->glGetFloatv(GL_COLOR_CLEAR_VALUE,clearColor);
 assert(active==GL_TEXTURE1&&binding==GLint(tex[2])&&restored==GLint(fbo[2])&&vp[0]==5&&vp[1]==6&&vp[2]==70&&vp[3]==50&&gpu->glIsEnabled(GL_SCISSOR_TEST)&&std::abs(clearColor[0]-.2f)<.00001f);
 unsigned char sourcePixel[4];float sourceDepth;gpu->glReadPixels(1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,sourcePixel);gpu->glReadPixels(1,1,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&sourceDepth);assert(std::abs(int(sourcePixel[0])-26)<=1&&std::abs(int(sourcePixel[1])-51)<=1&&std::abs(sourceDepth-.7f)<.0001f);
 for(auto target:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,target);unsigned char pixel[4];gpu->glReadPixels(1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]==255&&pixel[1]==255&&pixel[2]==255&&pixel[3]==255);float z;gpu->glReadPixels(1,1,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(z==1);}
 // Preserve the original fixture's initial private depth for its sky tests.
 gpu->glDisable(GL_SCISSOR_TEST);for(auto target:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,target);gpu->glClearDepthf(.7f);gpu->glClear(GL_DEPTH_BUFFER_BIT);}gpu->glActiveTexture(GL_TEXTURE0);
 std::cout<<"Pending base -> production lazy eye clear PASS: exact white eyes, owned/ready target only, no acquisition, current-target metadata consumed, GL state restored\n";
 // Captured centred overscan aperture: metadata initializes both eyes, no sky remap.
 {
  const auto savedDP=gDP;const auto savedVI=VI;
  VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=2097152;gDP.depthImageAddress=1943552;
  gDP.colorImage.size=G_IM_SIZ_16b;gDP.otherMode._u64=0x380cff00000000ULL;gDP.fillColor.color=0x214b214bU;
  gDP.rectColor.r=10.f/31;gDP.rectColor.g=23.f/31;gDP.rectColor.b=24.f/31;gDP.rectColor.a=1;
  gDP.scissor.ulx=10;gDP.scissor.uly=16;gDP.scissor.lrx=310;gDP.scissor.lry=224;
  overlay::gSharedPhase.Reset();assert(overlay::QueueInsetVisibleBase(10,16,310,226,0xfffcfffcU,true));
  clearPending=true;gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(5,6,70,50);gpu->glScissor(10,11,2,2);gpu->glEnable(GL_SCISSOR_TEST);
  assert(ClearTargetsIfNeeded()&&!clearPending&&!::rmgxr::frame_base::current.Matches(2097152));
  gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&restored);gpu->glGetIntegerv(GL_VIEWPORT,vp);
  assert(restored==GLint(fbo[2])&&vp[0]==5&&vp[1]==6&&vp[2]==70&&vp[3]==50&&gpu->glIsEnabled(GL_SCISSOR_TEST));
  for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[eye]);
   for(auto point:std::vector<std::array<int,2>>{{0,0},{0,96},{128,0},{128,96},{64,48}}){
    unsigned char pixel[4]{};float depthPixel=0;gpu->glReadPixels(point[0],point[1],1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);gpu->glReadPixels(point[0],point[1],1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depthPixel);
    assert(std::abs(int(pixel[0])-82)<=1&&std::abs(int(pixel[1])-189)<=1&&std::abs(int(pixel[2])-197)<=1&&pixel[3]==255&&depthPixel==1.f);
   }
  }
  assert(gpu->glGetError()==GL_NO_ERROR);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[2]);gpu->glDisable(GL_SCISSOR_TEST);gDP=savedDP;VI=savedVI;
  std::cout<<"Inset source fill -> lazy eye base GPU PASS: captured gray-green color covers both whole eyes at far depth, current-target metadata consumed, source FBO/viewport/scissor restored; no texture or camera transform\n";
 }
 // Captured narrower full source viewport: VI row stride is not display aperture.
 {
  const auto savedDP=gDP;const auto savedVI=VI;const auto savedSP=gSP;
  VI.width=gDP.colorImage.width=320;VI.height=228;gDP.colorImage.address=2519168;gDP.depthImageAddress=4040704;
  gDP.colorImage.size=G_IM_SIZ_16b;gDP.otherMode._u64=0x302cff0f0a4000ULL;gDP.fillColor.color=0xd73bd73bU;
  gDP.rectColor.r=26.f/31;gDP.rectColor.g=28.f/31;gDP.rectColor.b=29.f/31;gDP.rectColor.a=1;
  gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=304;gDP.scissor.lry=230;
  gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=152;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=115;
  overlay::gSharedPhase.Reset();assert(overlay::QueueInsetVisibleBase(0,0,304,230,0xfffcfffcU,true));
  clearPending=true;gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(5,6,70,50);gpu->glScissor(10,11,2,2);gpu->glEnable(GL_SCISSOR_TEST);
  assert(ClearTargetsIfNeeded()&&!clearPending&&!::rmgxr::frame_base::current.Matches(2519168));
  gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&restored);gpu->glGetIntegerv(GL_VIEWPORT,vp);
  assert(restored==GLint(fbo[2])&&vp[0]==5&&vp[1]==6&&vp[2]==70&&vp[3]==50&&gpu->glIsEnabled(GL_SCISSOR_TEST));
  for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[eye]);
   for(auto point:std::vector<std::array<int,2>>{{0,0},{0,96},{128,0},{128,96},{64,48}}){
    unsigned char pixel[4]{};float depthPixel=0;gpu->glReadPixels(point[0],point[1],1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);gpu->glReadPixels(point[0],point[1],1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depthPixel);
    assert(std::abs(int(pixel[0])-214)<=1&&std::abs(int(pixel[1])-230)<=1&&std::abs(int(pixel[2])-239)<=1&&pixel[3]==255&&depthPixel==1.f);
   }
  }
  assert(gpu->glGetError()==GL_NO_ERROR);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[2]);gpu->glDisable(GL_SCISSOR_TEST);gDP=savedDP;VI=savedVI;gSP=savedSP;
  std::cout<<"Viewport source fill -> lazy eye base GPU PASS: captured pale sky color covers both whole eyes at far depth, current-target metadata consumed, source FBO/viewport/scissor restored; no texture or camera transform\n";
 }
 // Captured source viewport includes two VI-cropped scanlines.
 {
  const auto savedDP=gDP;const auto savedVI=VI;const auto savedSP=gSP;
  VI.width=gDP.colorImage.width=640;VI.height=338;gDP.colorImage.address=6904832;gDP.depthImageAddress=7953408;
  gDP.colorImage.size=G_IM_SIZ_16b;gDP.otherMode._u64=0x380cff0f0a4000ULL;gDP.fillColor.color=0xffffffffU;
  gDP.rectColor.r=1.f;gDP.rectColor.g=1.f;gDP.rectColor.b=1.f;gDP.rectColor.a=1;
  gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=640;gDP.scissor.lry=340;
  gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=320;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=170;
  overlay::gSharedPhase.Reset();assert(overlay::QueueInsetVisibleBase(0,0,640,340,0xfffcfffcU,true));
  clearPending=true;gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(5,6,70,50);gpu->glScissor(10,11,2,2);gpu->glEnable(GL_SCISSOR_TEST);
  assert(ClearTargetsIfNeeded()&&!clearPending&&!::rmgxr::frame_base::current.Matches(6904832));
  gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&restored);gpu->glGetIntegerv(GL_VIEWPORT,vp);
  assert(restored==GLint(fbo[2])&&vp[0]==5&&vp[1]==6&&vp[2]==70&&vp[3]==50&&gpu->glIsEnabled(GL_SCISSOR_TEST));
  for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[eye]);
   for(auto point:std::vector<std::array<int,2>>{{0,0},{0,96},{128,0},{128,96},{64,48}}){
    unsigned char pixel[4]{};float depthPixel=0;gpu->glReadPixels(point[0],point[1],1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);gpu->glReadPixels(point[0],point[1],1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depthPixel);
    assert(std::abs(int(pixel[0])-255)<=1&&std::abs(int(pixel[1])-255)<=1&&std::abs(int(pixel[2])-255)<=1&&pixel[3]==255&&depthPixel==1.f);
   }
  }
  assert(gpu->glGetError()==GL_NO_ERROR);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[2]);gpu->glDisable(GL_SCISSOR_TEST);gDP=savedDP;VI=savedVI;gSP=savedSP;
  std::cout<<"VI-cropped white source fill -> lazy eye base GPU PASS: captured opaque white sky color covers both whole eyes at far depth, current-target metadata consumed, source FBO/viewport/scissor restored; no texture or camera transform\n";
 }
 // Captured horizon-dependent partial bottom fill uses the same source sky base.
 {
  const auto savedDP=gDP;const auto savedVI=VI;const auto savedSP=gSP;
  VI.width=gDP.colorImage.width=320;VI.height=228;gDP.colorImage.address=2519168;gDP.depthImageAddress=4040704;
  gDP.colorImage.size=G_IM_SIZ_16b;gDP.otherMode._u64=0x302cff0f0a4000ULL;gDP.fillColor.color=0xd73bd73bU;
  gDP.rectColor.r=26.f/31;gDP.rectColor.g=28.f/31;gDP.rectColor.b=29.f/31;gDP.rectColor.a=1;
  gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=304;gDP.scissor.lry=230;
  gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=152;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=115;
  overlay::gSharedPhase.Reset();assert(overlay::QueueViewportBottomBase(0,33,304,230,0xfffcfffcU,true));
  clearPending=true;gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(5,6,70,50);gpu->glScissor(10,11,2,2);gpu->glEnable(GL_SCISSOR_TEST);
  assert(ClearTargetsIfNeeded()&&!clearPending&&!::rmgxr::frame_base::current.Matches(2519168));
  gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&restored);gpu->glGetIntegerv(GL_VIEWPORT,vp);
  assert(restored==GLint(fbo[2])&&vp[0]==5&&vp[1]==6&&vp[2]==70&&vp[3]==50&&gpu->glIsEnabled(GL_SCISSOR_TEST));
  for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[eye]);
   for(auto point:std::vector<std::array<int,2>>{{0,0},{0,96},{128,0},{128,96},{64,48}}){
    unsigned char pixel[4]{};float depthPixel=0;gpu->glReadPixels(point[0],point[1],1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);gpu->glReadPixels(point[0],point[1],1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depthPixel);
    assert(std::abs(int(pixel[0])-214)<=1&&std::abs(int(pixel[1])-230)<=1&&std::abs(int(pixel[2])-239)<=1&&pixel[3]==255&&depthPixel==1.f);
   }
  }
  assert(gpu->glGetError()==GL_NO_ERROR);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[2]);gpu->glDisable(GL_SCISSOR_TEST);gDP=savedDP;VI=savedVI;gSP=savedSP;
  std::cout<<"Partial horizon fill -> lazy eye base GPU PASS: captured pale sky color covers both whole eyes at far depth, current-target metadata consumed, source FBO/viewport/scissor restored; no texture or camera transform\n";
 }
 // Captured horizon-dependent partial top fill uses the same source sky base.
 {
  const auto savedDP=gDP;const auto savedVI=VI;const auto savedSP=gSP;
  VI.width=gDP.colorImage.width=320;VI.height=228;gDP.colorImage.address=2519168;gDP.depthImageAddress=4040704;
  gDP.colorImage.size=G_IM_SIZ_16b;gDP.otherMode._u64=0x302cff0f0a4000ULL;gDP.fillColor.color=0x3b6b3b6bU;
  gDP.rectColor.r=7.f/31;gDP.rectColor.g=13.f/31;gDP.rectColor.b=21.f/31;gDP.rectColor.a=1;
  gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=304;gDP.scissor.lry=230;
  gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=152;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=115;
  overlay::gSharedPhase.Reset();assert(overlay::QueueViewportEdgeBase(0,0,304,192,0xfffcfffcU,true));
  clearPending=true;gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(5,6,70,50);gpu->glScissor(10,11,2,2);gpu->glEnable(GL_SCISSOR_TEST);
  assert(ClearTargetsIfNeeded()&&!clearPending&&!::rmgxr::frame_base::current.Matches(2519168));
  gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&restored);gpu->glGetIntegerv(GL_VIEWPORT,vp);
  assert(restored==GLint(fbo[2])&&vp[0]==5&&vp[1]==6&&vp[2]==70&&vp[3]==50&&gpu->glIsEnabled(GL_SCISSOR_TEST));
  for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[eye]);
   for(auto point:std::vector<std::array<int,2>>{{0,0},{0,96},{128,0},{128,96},{64,48}}){
    unsigned char pixel[4]{};float depthPixel=0;gpu->glReadPixels(point[0],point[1],1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);gpu->glReadPixels(point[0],point[1],1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depthPixel);
    assert(std::abs(int(pixel[0])-58)<=1&&std::abs(int(pixel[1])-107)<=1&&std::abs(int(pixel[2])-173)<=1&&pixel[3]==255&&depthPixel==1.f);
   }
  }
  assert(gpu->glGetError()==GL_NO_ERROR);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[2]);gpu->glDisable(GL_SCISSOR_TEST);gDP=savedDP;VI=savedVI;gSP=savedSP;
  std::cout<<"Upper horizon fill -> lazy eye base GPU PASS: captured blue sky color covers both whole eyes at far depth, current-target metadata consumed, source FBO/viewport/scissor restored; no texture or camera transform\n";
 }
QOpenGLShaderProgram p;auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nuniform vec4 pixelRect;uniform float sourceZ;out float sourceX;void main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);vec2 pos=mix(pixelRect.xy,pixelRect.zw,q);sourceX=pos.x/320.;gl_Position=vec4((pos-vec2(320.))/320.,sourceZ,1);}");assert(p.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(p.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nuniform vec4 sourceColor;uniform int placementPattern;in float sourceX;out vec4 c;void main(){c=placementPattern!=0?(abs(sourceX-.25)<.025?vec4(0,1,0,1):vec4(.1,.6,.9,1)):sourceColor;}"));assert(p.link()&&p.bind());GLuint vao;gpu->glGenVertexArrays(1,&vao);gpu->glBindVertexArray(vao);
 unsigned originals=0,eyes=0;auto draw=[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[2]))++originals;else ++eyes;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);};
 std::vector<rmgxr::inspector::RouteOutcome> outcomes;
 const auto sink=[](void*owner,const rmgxr::inspector::RouteOutcome&o){static_cast<std::vector<rmgxr::inspector::RouteOutcome>*>(owner)->push_back(o);};
 const auto observedDraw=[&]{rmgxr::inspector::ObserveDraw(draw,[&]{GLint target;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);return rmgxr::inspector::MatchTarget(target,fbo[2],fbo[0],fbo[1],0);});};
 auto reset=[&]{gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_DEPTH_TEST);gpu->glDisable(GL_CULL_FACE);gpu->glDisable(GL_BLEND);gpu->glDepthMask(GL_TRUE);for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glClearColor(0,0,0,0);gpu->glClearDepthf(.7);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,kEyeWidth,kEyeHeight);overlay::gSharedPhase.Reset();};
 // Staged partial clear is inert without a proved same-target background.
 {
  const auto savedDP=gDP;const auto savedSP=gSP;const auto savedVI=VI;
  reset();VI.width=gDP.colorImage.width=320;VI.height=228;gDP.colorImage.address=2672768;gDP.depthImageAddress=4040704;
  gDP.colorImage.size=G_IM_SIZ_16b;gDP.otherMode._u64=0x302cff0f0a4000ULL;gDP.fillColor.color=0xd73bd73bU;
  gDP.rectColor.r=26.f/31;gDP.rectColor.g=28.f/31;gDP.rectColor.b=29.f/31;gDP.rectColor.a=1;
  gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=304;gDP.scissor.lry=230;
  gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=152;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=115;
  ::rmgxr::frame_base::current.Reset();assert(overlay::QueueViewportEdgeBase(0,70,304,230,0xfffcfffcU,true,true));
  assert(!::rmgxr::frame_base::current.Matches(gDP.colorImage.address));clearPending=true;
  p.bind();p.setUniformValue("pixelRect",QVector4D(100,70,200,80));p.setUniformValue("sourceColor",QVector4D(1,0,0,1));p.setUniformValue("sourceZ",0.f);p.setUniformValue("placementPattern",0);
  const auto sourceBefore=originals,eyesBefore=eyes;
  DrawSharedBackdrop(p.programId(),draw,false,0,nullptr,true,false);
  assert(originals==sourceBefore+1&&eyes==eyesBefore+2&&!clearPending&&!::rmgxr::frame_base::current.Staged(gDP.colorImage.address));
  for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[eye]);
   for(auto point:std::vector<std::array<int,2>>{{0,0},{0,96},{128,0},{128,96}}){unsigned char pixel[4]{};gpu->glReadPixels(point[0],point[1],1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(std::abs(int(pixel[0])-214)<=1&&std::abs(int(pixel[1])-230)<=1&&std::abs(int(pixel[2])-239)<=1&&pixel[3]==255);}
  }
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gDP=savedDP;gSP=savedSP;VI=savedVI;::rmgxr::frame_base::current.Reset();reset();
  std::cout<<"Staged horizon -> actual shared backdrop -> lazy eye clear GPU PASS: no base before proof, both-eye base after same-target background, live source once/two eyes, no replay\n";
 }
 camera::Matrix sourceLens{};sourceLens[0]=sourceLens[5]=2.4142f;sourceLens[10]=-1.02f;sourceLens[11]=-1;sourceLens[14]=-2.02f;
 // Actual source-grid detector -> independent array upload -> production rays.
 {
  assert(gpu->glGetError()==GL_NO_ERROR);DestroySharedPanorama();std::vector<uint8_t>ram(4*1024*1024);RDRAM=ram.data();RDRAMSize=ram.size();const unsigned base=0x100000,table=0x22a44,segment=7;
  std::fill(gSP.segment,gSP.segment+16,0);gSP.segment[segment]=base;
  for(unsigned row=0;row<8;++row)for(unsigned col=0;col<10;++col){const unsigned value=(segment<<24)|(row*8+col%8)*2048;std::memcpy(ram.data()+base+table+(row*10+col)*4,&value,4);}
  for(unsigned layer=0;layer<64;++layer)for(unsigned i=0;i<1024;++i){const unsigned value=(((layer%8)*3+4)<<11)|(((layer/8)*3+4)<<6)|(10<<1)|1;const auto at=base+layer*2048+i*2;ram[at^3]=value>>8;ram[(at+1)^3]=value;}
  VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=3887104;gDP.depthImageAddress=1024;
  gDP.otherMode._u64=0x882c3f0f0a4000ULL;gSP.geometryMode=8708;gSP.texture.on=1;gSP.textureTile[0]=gSP.textureTile[1]=nullptr;
  const float shifted[]={.00624084473f,0,0,0,0,.00833129883f,0,0,0,0,-.666656494f,0,-5,-3.71665955f,-1,1};
  std::copy(shifted,shifted+16,projection);std::copy(shifted,shifted+16,&gSP.matrix.combined[0][0]);
  gDP.textureImage.format=G_IM_FMT_RGBA;gDP.textureImage.size=G_IM_SIZ_16b;gDP.textureImage.address=base+28*2048;
  SPVertex vertices[6]{};const float xs[]={-1,-.007324f,-1,-.007324f,-.007324f,-1},ys[]={.282364f,.282364f,1,.282364f,1,1};
  for(unsigned i=0;i<6;++i){vertices[i].x=xs[i];vertices[i].y=ys[i];vertices[i].z=-.333343506f;vertices[i].w=1;vertices[i].r=vertices[i].g=vertices[i].b=vertices[i].a=1;}
  struct Combiner{bool usesTexture()const{return true;}}combiner;
  struct SkyMesh{SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403;bool rmgxrScreenSpace=false;unsigned rmgxrRoute=0;Combiner*combiner;}mesh{vertices,6,nullptr,0,0x1403,false,0,&combiner};
  // MR must stop the direct pre-routing sky painter before upload or eye draw.
  for(auto&m:gNativeClipFromGameView)m=sourceLens;reset();clearPending=false;++gDirectSerial;gSeenStereoGeometryThisFrame=false;
  const auto mrPairs=gDirectPairs;gMixedRealityMode=1;assert(!TrySharedPanorama(mesh)&&!gPanoramaProgram&&!gPanoramaUploaded&&gDirectPairs==mrPairs&&!SharedPanoramaOwnsCurrentDraw());gMixedRealityMode=0;
  GLuint sourceArray=0;gpu->glGenTextures(1,&sourceArray);gpu->glBindTexture(GL_TEXTURE_2D_ARRAY,sourceArray);
  std::vector<unsigned char>reference;unsigned centreChanges=0;unsigned char previousRed=0;
  for(float yaw:{0.f,1.4f,-1.4f,3.14f}){
   camera::Matrix rotation{};rotation[5]=rotation[15]=1;rotation[0]=rotation[10]=std::cos(yaw);rotation[8]=std::sin(yaw);rotation[2]=-std::sin(yaw);
   for(unsigned eye=0;eye<2;++eye){auto lens=sourceLens;lens[0]=eye?1.05f:.8f;lens[5]=1;gNativeClipFromGameView[eye]=camera::Multiply(lens,rotation);}
   for(unsigned moved=0;moved<2;++moved){
    reset();clearPending=false;gSeenStereoGeometryThisFrame=false;++gDirectSerial;
    if(moved)for(auto&m:gNativeClipFromGameView){m[12]+=300;m[13]-=500;m[14]+=700;}
    p.bind();gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(4,5,60,70);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);
    gpu->glPixelStorei(GL_UNPACK_IMAGE_HEIGHT,44);gpu->glPixelStorei(GL_UNPACK_SKIP_IMAGES,2);
    const auto beforePairs=gDirectPairs;assert(overlay::ScrollingRasterBackdrop(mesh));assert(TrySharedPanorama(mesh));assert(SharedPanoramaOwnsCurrentDraw());assert(gDirectPairs==beforePairs+1);assert(gpu->glGetError()==GL_NO_ERROR);
    assert(TrySharedPanorama(mesh)&&gDirectPairs==beforePairs+1); // no duplicate per tile
    const auto eyePixels=[&]{GLint old=0;gpu->glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&old);std::vector<unsigned char>out(kEyeWidth*kEyeHeight*8);for(unsigned e=0;e<2;++e){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[e]);gpu->glReadPixels(0,0,kEyeWidth,kEyeHeight,GL_RGBA,GL_UNSIGNED_BYTE,out.data()+e*kEyeWidth*kEyeHeight*4);}gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,old);return out;};
    const auto mrBefore=eyePixels();for(unsigned mode:{1U,2U}){gMixedRealityMode=mode;assert(!TrySharedPanorama(mesh)&&!SharedPanoramaOwnsCurrentDraw()&&gDirectPairs==beforePairs+1&&eyePixels()==mrBefore);}gMixedRealityHideBackdrop=false;gMixedRealityMode=1;assert(TrySharedPanorama(mesh)&&gDirectPairs==beforePairs+2&&eyePixels()==mrBefore);gMixedRealityHideBackdrop=true;gMixedRealityMode=0;
    GLint arrayBinding=0;gpu->glGetIntegerv(GL_TEXTURE_BINDING_2D_ARRAY,&arrayBinding);assert(arrayBinding==int(sourceArray));
    GLint imageHeight=0,skipImages=0,binding=0,current=0;gpu->glGetIntegerv(GL_UNPACK_IMAGE_HEIGHT,&imageHeight);gpu->glGetIntegerv(GL_UNPACK_SKIP_IMAGES,&skipImages);gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&binding);gpu->glGetIntegerv(GL_CURRENT_PROGRAM,&current);
    assert(imageHeight==44&&skipImages==2&&binding==int(fbo[2])&&current==int(p.programId()));assert(gpu->glIsEnabled(GL_DEPTH_TEST)&&gpu->glIsEnabled(GL_SCISSOR_TEST));
    const auto beforeOriginals=originals,beforeEyes=eyes;DrawSharedBackdrop(p.programId(),draw,false,0,nullptr,false,false,true);assert(originals==beforeOriginals+1&&eyes==beforeEyes);assert(gpu->glGetError()==GL_NO_ERROR);
    for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[eye]);std::vector<unsigned char>pixels(kEyeWidth*kEyeHeight*4);gpu->glReadPixels(0,0,kEyeWidth,kEyeHeight,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());for(unsigned i=0;i<pixels.size();i+=4)assert(pixels[i]>0&&pixels[i+1]>0&&pixels[i+2]>0&&pixels[i+3]==255);
     float depth;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(std::abs(depth-.7f)<.0001f);
     if(eye==0){if(moved)assert(pixels==reference);else{reference=pixels;const auto red=pixels[(48*kEyeWidth+64)*4];centreChanges+=red!=previousRed;previousRed=red;}}
    }
   }
  }
  assert(centreChanges>=3);
  // Game-camera yaw is taken from the current ortho origin, not retained.
  std::array<unsigned char,2>steered{};
  for(unsigned turn=0;turn<2;++turn){
   projection[12]=turn?-6.f:-5.f;gDP.textureImage.address=base+(turn?29:28)*2048;gSP.matrix.combined[3][0]=projection[12];reset();clearPending=false;++gDirectSerial;gSeenStereoGeometryThisFrame=false;
   assert(TrySharedPanorama(mesh));gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);unsigned char pixel[4];gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);steered[turn]=pixel[0];assert(pixel[3]==255);
  }
  assert(steered[0]!=steered[1]);
  // A later depth-tested actor stays in front of the sky, even with source scissor.
  QOpenGLShaderProgram actor;
  assert(actor.addShaderFromSourceCode(QOpenGLShader::Vertex,"#version 330 core\nvoid main(){vec2 p=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);gl_Position=vec4(p*.4-.2,0,1);}"));
  assert(actor.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 c;void main(){c=vec4(0,1,0,1);}"));assert(actor.link()&&actor.bind());gpu->glDisable(GL_SCISSOR_TEST);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LESS);gpu->glDepthMask(GL_TRUE);
  for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);unsigned char pixel[4];gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]==0&&pixel[1]==255&&pixel[2]==0);}
  p.bind();
  // Live source content changes must upload; never retain stale art.
  const auto oldHash=gPanoramaHash;ram[base]^=0x80;reset();clearPending=false;++gDirectSerial;gSeenStereoGeometryThisFrame=false;assert(TrySharedPanorama(mesh)&&gPanoramaHash!=oldHash);
  // Compare hardware bilinear + cross-layer gutters to accepted four-fetch
  // rendering using a high-frequency image that exercises every source pixel.
  for(unsigned layer=0;layer<64;++layer)for(unsigned i=0;i<1024;++i){const unsigned gx=(layer%8)*32+i%32,gy=(layer/8)*32+i/32;const unsigned value=(((gx*7+gy*3)%32)<<11)|(((gx+gy*11)%32)<<6)|(((gx*5+gy)%32)<<1)|1;const auto at=base+layer*2048+i*2;ram[at^3]=value>>8;ram[(at+1)^3]=value;}
  reset();clearPending=false;++gDirectSerial;gSeenStereoGeometryThisFrame=false;assert(TrySharedPanorama(mesh));
  std::vector<uint8_t>raw;panorama::DecodeLayers(RDRAM,gPanoramaGrid,raw);GLuint referenceTexture=0;gpu->glGenTextures(1,&referenceTexture);gpu->glBindTexture(GL_TEXTURE_2D_ARRAY,referenceTexture);gpu->glPixelStorei(GL_UNPACK_IMAGE_HEIGHT,0);gpu->glPixelStorei(GL_UNPACK_SKIP_IMAGES,0);gpu->glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGBA8,32,32,64,0,GL_RGBA,GL_UNSIGNED_BYTE,raw.data());gpu->glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_NEAREST);gpu->glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  QOpenGLShaderProgram referenceProgram;assert(referenceProgram.addShaderFromSourceCode(QOpenGLShader::Vertex,sky::Vertex()));assert(referenceProgram.addShaderFromSourceCode(QOpenGLShader::Fragment,ReferencePanoramaFragment()));assert(referenceProgram.link());
  const GLuint programs[]={referenceProgram.programId(),gPanoramaProgram},textures[]={referenceTexture,gPanoramaTexture};
  std::array<PanoramaUniforms,2>locations{};for(unsigned pass=0;pass<2;++pass){const auto id=programs[pass];locations[pass]={gpu->glGetUniformLocation(id,"skyTiles"),gpu->glGetUniformLocation(id,"skyOrigin"),gpu->glGetUniformLocation(id,"skyTint"),gpu->glGetUniformLocation(id,"skyRays")};}
  auto drawSky=[&](unsigned pass,unsigned eye,float u,float pitch){const auto&loc=locations[pass];sky::RayMatrix rays{};assert(sky::Unproject(gNativeClipFromGameView[eye],rays));gpu->glUseProgram(programs[pass]);gpu->glBindTexture(GL_TEXTURE_2D_ARRAY,textures[pass]);gpu->glUniform1i(loc.tiles,0);gpu->glUniform2f(loc.origin,u,pitch);const float tint[]={1,1,1};gpu->glUniform3fv(loc.tint,1,tint);gpu->glUniform4fv(loc.rays,3,rays.data());gpu->glDrawArrays(GL_TRIANGLES,0,3);};
  gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_DEPTH_TEST);gpu->glDisable(GL_BLEND);gpu->glDisable(GL_CULL_FACE);gpu->glDepthMask(GL_FALSE);unsigned maxError=0;
  for(float yaw:{0.f,1.57f,3.14f,-1.57f})for(float pitch:{-.9f,0.f,.9f}){
   camera::Matrix rotation{};rotation[5]=rotation[15]=1;rotation[0]=rotation[10]=std::cos(yaw);rotation[8]=std::sin(yaw);rotation[2]=-std::sin(yaw);
   for(unsigned eye=0;eye<2;++eye){auto lens=sourceLens;lens[0]=eye?1.05f:.8f;lens[5]=1;gNativeClipFromGameView[eye]=camera::Multiply(lens,rotation);}
   for(unsigned eye=0;eye<2;++eye){std::vector<uint8_t>images[2];for(unsigned pass=0;pass<2;++pass){gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[eye]);gpu->glViewport(0,0,kEyeWidth,kEyeHeight);drawSky(pass,eye,.9999f,pitch);images[pass].resize(kEyeWidth*kEyeHeight*4);gpu->glReadPixels(0,0,kEyeWidth,kEyeHeight,GL_RGBA,GL_UNSIGNED_BYTE,images[pass].data());}for(unsigned i=0;i<images[0].size();++i)maxError=std::max(maxError,unsigned(std::abs(int(images[0][i])-int(images[1][i]))));}
  }
  assert(maxError<=2);std::cout<<"Sky filtering oracle PASS:24 asymmetric eye images/yaw/pitch/seam, max channel error="<<maxError<<"/255\n";
  if(argc>1&&std::string(argv[1])=="--benchmark"){
   std::cout<<"GPU="<<gpu->glGetString(GL_RENDERER)<<";2048x2048 per eye, independent color targets, GPU query time\n";
   GLuint targets[2],colors[2];gpu->glGenFramebuffers(2,targets);gpu->glGenTextures(2,colors);
   for(unsigned eye=0;eye<2;++eye){gpu->glBindTexture(GL_TEXTURE_2D,colors[eye]);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,2048,2048,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gpu->glBindFramebuffer(GL_FRAMEBUFFER,targets[eye]);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,colors[eye],0);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);}
   QOpenGLTimerQuery timer;assert(timer.create());std::vector<double>times[2];
   for(unsigned sample=0;sample<48;++sample)for(unsigned order=0;order<2;++order){const unsigned pass=(order+sample)%2;timer.begin();for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_FRAMEBUFFER,targets[eye]);gpu->glViewport(0,0,2048,2048);drawSky(pass,eye,.625f,.1f);}timer.end();const auto elapsed=double(timer.waitForResult())/1e6;if(sample>=12)times[pass].push_back(elapsed);}
   for(unsigned pass=0;pass<2;++pass){std::sort(times[pass].begin(),times[pass].end());std::cout<<(pass?"hardware-filtered":"reference-four-fetch")<<" pair GPU ms median="<<times[pass][times[pass].size()/2]<<" p95="<<times[pass][times[pass].size()*95/100]<<"\n";}
   gpu->glDeleteFramebuffers(2,targets);gpu->glDeleteTextures(2,colors);
  }
  gpu->glDeleteTextures(1,&referenceTexture);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,kEyeWidth,kEyeHeight);gpu->glBindTexture(GL_TEXTURE_2D_ARRAY,sourceArray);p.bind();
  overlay::gSharedPhase.World();assert(!TrySharedPanorama(mesh)&&!SharedPanoramaOwnsCurrentDraw());
  overlay::gSharedPhase.Reset();gDP.otherMode.depthCompare=1;assert(!TrySharedPanorama(mesh));gDP.otherMode.depthCompare=0;
  DestroySharedPanorama();gpu->glDeleteTextures(1,&sourceArray);assert(!gPanoramaProgram&&!gPanoramaTexture&&!gPanoramaValid);
  RDRAM=nullptr;RDRAMSize=0;std::fill(gSP.segment,gSP.segment+16,0);gDP.textureImage={};gSP.texture.on=0;gSP.geometryMode=0;gDP.otherMode._u64=0;std::copy(sourceLens.begin(),sourceLens.end(),projection);p.bind();gpu->glPixelStorei(GL_UNPACK_IMAGE_HEIGHT,0);gpu->glPixelStorei(GL_UNPACK_SKIP_IMAGES,0);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_DEPTH_TEST);
  assert(gpu->glGetError()==GL_NO_ERROR);
  std::cout<<"Shared tiled sky GPU PASS: relocated source grid/no ROM,64 independent layers, yaw360/full eyes/no black, translation invariance, per-frame once, desktop once/tile, source changes, depth/state/array-unpack preservation, late/depth guards and teardown\n";
 }
}
