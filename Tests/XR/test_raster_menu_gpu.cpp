#include "RMGXRUniformLocations.h"
#include "RMGXRInspectorRoutes.h"
#include <QGuiApplication>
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
bool ClearTargetsIfNeeded(){
 if(!clearPending)return true;GLint saved=0;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&saved);
 GLboolean mask;gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);const bool scissor=gpu->glIsEnabled(GL_SCISSOR_TEST);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);
 for(auto f:gEyeFramebuffers[0]){gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,f);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
 gpu->glDepthMask(mask);if(scissor)gpu->glEnable(GL_SCISSOR_TEST);gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,saved);clearPending=false;return true;
}
#include "RMGXRNativeCameraMath.h"
#include "RMGXRGameCameraPolicy.h"
#include "RMGXRDirectRasterMapping.h"
#include "RMGXRNativeOverlayPolicy.h"
#include "fixtures/primitive_depth_images.h"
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
#define glDepthRangef gpu->glDepthRangef
#define glDepthFunc gpu->glDepthFunc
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
#include "NativeSkyState.inl"
inline void UploadPanoramaTiles(GLenum target,GLint level,GLint internal,GLsizei w,GLsizei h,GLsizei depth,GLint border,GLenum format,GLenum type,const void*p){gpu->glTexImage3D(target,level,internal,w,h,depth,border,format,type,p);}
inline auto ptrTexImage3D=&UploadPanoramaTiles;
namespace panorama=rmgxr::panorama;namespace two_d=rmgxr::two_d;
#include "RMGXRMixedReality.h"
unsigned gMixedRealityMode=0;bool gMixedRealityHideBackdrop=true;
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
namespace inspector=rmgxr::inspector;
#include "RMGXRStereoWindow.h"
#include "NativeSharedBackdrop.inl"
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
#undef glDepthRangef
#undef glDepthFunc

int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(fmt);surface.create();QOpenGLContext ctx;ctx.setFormat(fmt);assert(ctx.create()&&ctx.makeCurrent(&surface));gpu=ctx.extraFunctions();gpu->initializeOpenGLFunctions();_putenv_s("RMG_XR_DIRECT_EYES","1");_putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");VI.width=320;VI.height=240;clearPending=false;
 auto*projection=&gSP.matrix.projection[0][0];std::fill(projection,projection+16,0);projection[0]=2.f/320;projection[5]=-2.f/240;projection[12]=-1;projection[13]=1;projection[15]=1;
 gDP.colorImage.width=320;gDP.colorImage.address=0x34000;gDP.depthImageAddress=0x5d5600;
 for(auto&plane:gDirectProjection){plane={};plane[0]=plane[5]=plane[10]=plane[15]=1;}
 GLuint fbo[3],tex[3],depth[3];gpu->glGenFramebuffers(3,fbo);gpu->glGenTextures(3,tex);gpu->glGenRenderbuffers(3,depth);
 for(int i=0;i<3;++i){gpu->glBindTexture(GL_TEXTURE_2D,tex[i]);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,kEyeWidth,kEyeHeight,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[i]);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[i],0);gpu->glBindRenderbuffer(GL_RENDERBUFFER,depth[i]);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,kEyeWidth,kEyeHeight);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth[i]);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);}
 gEyeFramebuffers[0]={fbo[0],fbo[1]};QOpenGLShaderProgram p;auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nuniform vec4 pixelRect;uniform float sourceZ;out float sourceX;void main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);vec2 pos=mix(pixelRect.xy,pixelRect.zw,q);sourceX=pos.x/320.;gl_Position=vec4((pos-vec2(320.))/320.,sourceZ,1);}");assert(p.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(p.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nuniform vec4 sourceColor;uniform int placementPattern;in float sourceX;out vec4 c;void main(){c=placementPattern!=0?(abs(sourceX-.25)<.025?vec4(0,1,0,1):vec4(.1,.6,.9,1)):sourceColor;}"));assert(p.link()&&p.bind());GLuint vao;gpu->glGenVertexArrays(1,&vao);gpu->glBindVertexArray(vao);
 unsigned originals=0,eyes=0;auto draw=[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[2]))++originals;else ++eyes;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);};
 std::vector<rmgxr::inspector::RouteOutcome> outcomes;
 const auto sink=[](void*owner,const rmgxr::inspector::RouteOutcome&o){static_cast<std::vector<rmgxr::inspector::RouteOutcome>*>(owner)->push_back(o);};
 const auto observedDraw=[&]{rmgxr::inspector::ObserveDraw(draw,[&]{GLint target;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);return rmgxr::inspector::MatchTarget(target,fbo[2],fbo[0],fbo[1],0);});};
 auto reset=[&]{gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_DEPTH_TEST);gpu->glDisable(GL_CULL_FACE);gpu->glDisable(GL_BLEND);gpu->glDepthMask(GL_TRUE);for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glClearColor(0,0,0,0);gpu->glClearDepthf(.7);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,kEyeWidth,kEyeHeight);overlay::gSharedPhase.Reset();};
 // Explicit sampling must run after the source callback with its FBO restored.
 // Ordinary unarmed draws must never trigger the diagnostic hook.
 {
  static unsigned probes=0;static GLint expectedTarget=0;static unsigned*sourceCalls=nullptr;
  expectedTarget=GLint(fbo[2]);sourceCalls=&originals;
  rmgxr::inspector::backgroundPixelProbe=[](bool ndc){GLint target=0;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);assert(!ndc&&target==expectedTarget&&*sourceCalls==2);++probes;};
  reset();p.setUniformValue("pixelRect",QVector4D(0,0,320,240));
  DrawSharedBackdrop(p.programId(),observedDraw,false,0);assert(probes==0&&originals==1);
  {rmgxr::inspector::ArmRoute(&outcomes,sink,90,0);rmgxr::inspector::RouteScope scope;DrawSharedBackdrop(p.programId(),observedDraw,false,0);}
  assert(probes==1&&originals==2&&eyes==4);
  rmgxr::inspector::backgroundPixelProbe=nullptr;originals=eyes=0;outcomes.clear();reset();
 }
 auto rows=[&]{for(unsigned y=0;y<960;y+=8){auto q=rmgxr::shared_raster::QuarterPixels(0,y,1280,y+8);assert(overlay::SharedBackdrop(q.x0,q.y0,q.x1,q.y1,true,false,false));overlay::gSharedPhase.Backdrop();p.setUniformValue("pixelRect",QVector4D(q.x0,q.y0,q.x1,q.y1));rmgxr::inspector::ArmRoute(&outcomes,sink,1,y/8);rmgxr::inspector::RouteScope scope;DrawSharedBackdrop(p.programId(),observedDraw,false,0);}};
 auto full=[&]{for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);std::vector<unsigned char>pixels(kEyeWidth*kEyeHeight*4);gpu->glReadPixels(0,0,kEyeWidth,kEyeHeight,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());for(unsigned i=0;i<pixels.size();i+=4)assert(pixels[i+2]>=228&&pixels[i+3]==255);float z;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-.7)<.0001);}};
 // Reproduce an opaque late image hiding a previously drawn native model.
 {
  camera::Matrix oldProjection;std::copy(projection,projection+16,oldProjection.begin());std::fill(projection,projection+16,0);
  QOpenGLShaderProgram actor;assert(actor.addShaderFromSourceCode(QOpenGLShader::Vertex,"#version 330 core\nvoid main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);gl_Position=vec4(mix(vec2(-.35),vec2(.35),q),-.4,1);}"));assert(actor.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 c;void main(){c=vec4(0,1,0,1);}"));assert(actor.link());
  std::vector<unsigned char>sourceReference;
  for(bool late:{false,true}){
   for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glViewport(0,0,kEyeWidth,kEyeHeight);gpu->glDisable(GL_CULL_FACE);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_BLEND);gpu->glDepthRangef(0,1);gpu->glDepthFunc(GL_LESS);gpu->glDepthMask(GL_TRUE);gpu->glClearDepthf(1);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);gpu->glEnable(GL_DEPTH_TEST);assert(actor.bind());gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);}
   assert(p.bind());p.setUniformValue("sourceColor",QVector4D(.1,.6,.9,1));p.setUniformValue("sourceZ",0.f);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glDisable(GL_DEPTH_TEST);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT);gpu->glDepthFunc(GL_GREATER);gpu->glDepthRangef(.2f,.8f);overlay::gSharedPhase.Reset();overlay::gSharedPhase.world=overlay::gSharedPhase.geometry=true;
   const unsigned oldOriginals=originals,oldEyes=eyes;
   for(unsigned i=0;i<14;++i){const float top=2+18*i,bottom=i==13?241.75f:top+18;p.setUniformValue("pixelRect",QVector4D(8,top,328,bottom));DrawSharedBackdrop(p.programId(),draw,false,0,nullptr,true,false,true,false,late);}
   assert(originals-oldOriginals==14&&eyes-oldEyes==28);
   for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);unsigned char center[4],outer[4];float z;gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,center);gpu->glReadPixels(15,15,1,1,GL_RGBA,GL_UNSIGNED_BYTE,outer);gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(late?(center[1]==255&&center[2]==0):(center[2]>=228));assert(outer[2]>=228&&std::abs(z-.3f)<.0001f);}
   gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[2]);std::vector<unsigned char>pixels(kEyeWidth*kEyeHeight*4);gpu->glReadPixels(0,0,kEyeWidth,kEyeHeight,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());if(late)assert(pixels==sourceReference);else sourceReference=pixels;
   GLint function;GLfloat range[2];gpu->glGetIntegerv(GL_DEPTH_FUNC,&function);gpu->glGetFloatv(GL_DEPTH_RANGE,range);assert(!gpu->glIsEnabled(GL_DEPTH_TEST)&&function==GL_GREATER&&std::abs(range[0]-.2f)<.0001f&&std::abs(range[1]-.8f)<.0001f);
  }
  // The area-selection capture emits the same overscanned rows first.
  for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_DEPTH_TEST);gpu->glDepthRangef(0,1);gpu->glDepthMask(GL_TRUE);gpu->glClearDepthf(1);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
  assert(p.bind());gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);overlay::gSharedPhase.Reset();const unsigned firstOriginals=originals,firstEyes=eyes;
  for(unsigned i=0;i<14;++i){const float top=2+18*i,bottom=i==13?241.75f:top+18;p.setUniformValue("pixelRect",QVector4D(8,top,328,bottom));DrawSharedBackdrop(p.programId(),draw,false,0,nullptr,true,false,true,false,true);}
  assert(originals-firstOriginals==14&&eyes-firstEyes==28);
  for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);unsigned char pixel[4];float z;gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(pixel[2]>=228&&z==1);gpu->glViewport(0,0,kEyeWidth,kEyeHeight);gpu->glDepthFunc(GL_LESS);gpu->glDepthMask(GL_TRUE);gpu->glEnable(GL_DEPTH_TEST);assert(actor.bind());gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[1]==255&&pixel[2]==0);gpu->glReadPixels(15,15,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[2]>=228);}
  assert(p.bind());std::cout<<"Early raster image GPU PASS: all14 overscanned rows visible before world with depth unchanged; later model occludes background, outside image remains visible;14source/28eyes\n";
  std::copy(oldProjection.begin(),oldProjection.end(),projection);gpu->glDepthRangef(0,1);gpu->glDepthFunc(GL_LESS);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);originals=eyes=0;
  std::cout<<"Late raster depth GPU PASS: old late rows cover earlier model; new far-depth rows retain model and its depth in both eyes;14source/28eye callbacks; exact source pixels and GL state retained; no clear/replay/HUD\n";
 }
 // Measured late far-image tiles must retain already drawn native geometry.
 {
  const auto savedDP=gDP;camera::Matrix savedP;std::copy(projection,projection+16,savedP.begin());std::fill(projection,projection+16,0);
  QOpenGLShaderProgram actor;assert(actor.addShaderFromSourceCode(QOpenGLShader::Vertex,"#version 330 core\nvoid main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);gl_Position=vec4(mix(vec2(-.3),vec2(.3),q),-.4,1);}"));assert(actor.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 c;void main(){c=vec4(0,1,0,1);}"));assert(actor.link());
  for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glViewport(0,0,kEyeWidth,kEyeHeight);gpu->glDisable(GL_CULL_FACE);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_BLEND);gpu->glDepthRangef(0,1);gpu->glDepthMask(GL_TRUE);gpu->glClearDepthf(1);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LESS);assert(actor.bind());gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);}
  assert(p.bind());p.setUniformValue("sourceColor",QVector4D(.1,.6,.9,1));p.setUniformValue("sourceZ",.999023438f);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glDisable(GL_DEPTH_TEST);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthFunc(GL_GREATER);gpu->glDepthRangef(.2f,.8f);overlay::gSharedPhase.Reset();overlay::gSharedPhase.world=overlay::gSharedPhase.geometry=true;
  gDP.otherMode._u64=0xac7f00504a55ULL;gDP.primColor.a=1;gDP.scissor.ulx=14;gDP.scissor.uly=28;gDP.scissor.lrx=306;gDP.scissor.lry=212;gSP.viewport.vscale[2]=gSP.viewport.vtrans[2]=.499023438f;
  const auto sourceStart=originals,eyeStart=eyes;unsigned accepted=0;
  for(auto tile:cinematicPrimitiveRects){gDP.primDepth.z=tile.z;gDP.textureImage.format=tile.format;p.setUniformValue("pixelRect",QVector4D(tile.x0,tile.y0,tile.x1,tile.y1));if(overlay::FarPrimitiveImageTile(tile.x0,tile.y0,tile.x1,tile.y1,true,false,false,tile.uv)){++accepted;DrawSharedBackdrop(p.programId(),draw,false,0,nullptr,true,false,true,false,true);}else draw();}
  assert(originals-sourceStart==112&&eyes-eyeStart==accepted*2&&accepted>60);
  const auto scaledStart=originals,scaledEyes=eyes;unsigned scaledAccepted=0;
  gpu->glEnable(GL_BLEND);gpu->glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
  for(auto tile:scaledPrimitiveRects){gDP.primDepth.z=tile.z;gDP.textureImage.format=tile.format;p.setUniformValue("sourceColor",QVector4D(.1,.6,.9,tile.format==G_IM_FMT_IA?.5f:1.f));p.setUniformValue("pixelRect",QVector4D(tile.x0,tile.y0,tile.x1,tile.y1));if(overlay::FarPrimitiveImageTile(tile.x0,tile.y0,tile.x1,tile.y1,true,false,false,tile.uv)){++scaledAccepted;DrawSharedBackdrop(p.programId(),draw,false,0,nullptr,true,false,true,false,true);}else draw();}
  assert(originals-scaledStart==50&&eyes-scaledEyes==2*scaledAccepted&&scaledAccepted>=30);gpu->glDisable(GL_BLEND);

  for(auto target:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,target);unsigned char center[4]{},outside[4]{};float z;gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,center);gpu->glReadPixels(15,15,1,1,GL_RGBA,GL_UNSIGNED_BYTE,outside);gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(center[1]==255&&center[2]==0&&outside[2]>=228&&std::abs(z-.3f)<.0001f);}
  // Captured far CI menu canvas owns texture alpha; stale primitive alpha0
  // and enabled source depth writes cannot drop its40 screen-space tiles.
  gDP.otherMode._u64=0xac3f00552235ULL;gDP.combine.mux=0x39fffffffffcf279ULL;gDP.primColor.a=0;gDP.primDepth.z=.999969482f;gDP.textureImage.format=G_IM_FMT_CI;gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;
  const auto ciSource=originals,ciEyes=eyes;unsigned ciAccepted=0;float ciUv[]{0,31,64,31,0,-1,64,-1};p.setUniformValue("sourceColor",QVector4D(.1,.6,.9,1));
  for(unsigned y=0;y<240;y+=32)for(unsigned x=0;x<320;x+=64){const float bottom=std::min(y+32U,240U);assert(overlay::FarPrimitiveImageTile(x,y,x+64,bottom,true,false,false,ciUv));++ciAccepted;p.setUniformValue("pixelRect",QVector4D(x,y,x+64,bottom));DrawSharedBackdrop(p.programId(),draw,false,0,nullptr,true,false,true,false,true);}
  assert(ciAccepted==40&&originals-ciSource==40&&eyes-ciEyes==80);
  for(auto target:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,target);unsigned char center[4]{},outside[4]{};float z;gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,center);gpu->glReadPixels(15,15,1,1,GL_RGBA,GL_UNSIGNED_BYTE,outside);gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(center[1]==255&&center[2]==0&&outside[2]>=228&&std::abs(z-.3f)<.0001f);}
  std::cout<<"Far CI menu GPU PASS:40 captured tiles/depth-write/texture-alpha state, native foreground/depth retained,40 source and80 eye callbacks\n";
  GLint function;GLfloat range[2];gpu->glGetIntegerv(GL_DEPTH_FUNC,&function);gpu->glGetFloatv(GL_DEPTH_RANGE,range);assert(function==GL_GREATER&&std::abs(range[0]-.2f)<.0001f&&std::abs(range[1]-.8f)<.0001f&&!gpu->glIsEnabled(GL_DEPTH_TEST));
  gDP=savedDP;std::copy(savedP.begin(),savedP.end(),projection);gpu->glDepthRangef(0,1);gpu->glDepthFunc(GL_LESS);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);originals=eyes=0;p.setUniformValue("sourceZ",0.f);
  std::cout<<"Far image tiles GPU PASS:112cinematic captured bounds/UV through new classifier and actual background draw, 50scaled CI/IA layer bounds also behind native actor, actor depth intact, source once and both eyes once, source depth state restored\n";
 }
 p.setUniformValue("sourceColor",QVector4D(.1,.6,.9,1));reset();rows();full();assert(originals==120&&eyes==240);
 assert(outcomes.size()==120);for(const auto&o:outcomes){assert(o.calls[0]==1&&o.calls[1]==1&&o.calls[2]==1&&o.calls[3]==0&&o.calls[4]==0);assert(o.cover[0]==rmgxr::inspector::Cover::RuntimePlane&&o.cover[1]==rmgxr::inspector::Cover::RuntimePlane);}
 // Original 45-degree source lens inside much wider, asymmetric eye FOV.
 camera::Matrix sourceLens{},inverse{};sourceLens[0]=sourceLens[5]=2.4142f;sourceLens[10]=-1.02f;sourceLens[11]=-1;sourceLens[14]=-2.02f;assert(camera::InversePerspective(sourceLens.data(),inverse));gSharedLens.Observe(0,inverse);
 for(unsigned eye=0;eye<2;++eye){auto&m=gNativeClipFromGameView[eye];m=sourceLens;m[0]=eye?1.05f:.8f;m[5]=1.f;m[8]=eye?-.15f:.15f;}
 std::copy(sourceLens.begin(),sourceLens.end(),projection); // A perspective sky source retains eye-cover behavior.
 gDP.otherMode.cycleType=G_CYC_COPY; // Original RDP COPY rows, not internal resolve descriptors.
 reset();rows();full();assert(originals==240&&eyes==480);
 assert(outcomes.size()==240);for(unsigned i=120;i<240;++i){assert(outcomes[i].cover[0]==rmgxr::inspector::Cover::Extended&&outcomes[i].cover[1]==rmgxr::inspector::Cover::Extended);}
 // A small interior sprite must not expand with the authored outer edges.
 p.setUniformValue("sourceColor",QVector4D(0,1,0,1));p.setUniformValue("pixelRect",QVector4D(140,100,180,140));DrawSharedBackdrop(p.programId(),draw,false,0);
 for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[eye]);unsigned char pixel[4];const int center=int((.5f-gNativeClipFromGameView[eye][8]*.5f)*kEyeWidth);gpu->glReadPixels(center,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[1]==255&&pixel[2]==0);gpu->glReadPixels(2,2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[2]>=228&&pixel[1]<255);}
 GLint grow;gpu->glGetUniformiv(p.programId(),gpu->glGetUniformLocation(p.programId(),"uRMGXRBackdropEdges"),&grow);assert(grow==0);assert(gpu->glGetError()==GL_NO_ERROR);
 std::cout<<"Actual raster producer->shared classifier->live GPU PASS:120 encoded10.2 rows in 1-cycle and original COPY, both whole eyes all pixels filled, original once per row, no invented lens; narrow game FOV to wider asymmetric eye FOV has no black border; interior sprite unchanged, original depth retained, edge uniform reset\n";
 available=false;{rmgxr::inspector::ArmRoute(&outcomes,sink,2,99);rmgxr::inspector::RouteScope scope;DrawSharedBackdrop(p.programId(),observedDraw,false,0);}available=true;
 assert(outcomes.back().calls[0]==1&&outcomes.back().calls[1]==0&&outcomes.back().calls[2]==0);
 assert(outcomes.back().reasons&(1U<<unsigned(rmgxr::inspector::Reason::TargetsUnavailable)));
 std::cout<<"Route observations GPU PASS:240 live tile callbacks each source=1/left=1/right=1, exact cover states; unavailable targets source-only without invented eye success\n";
 // Detailed raster artwork must retain its authored angular position when
 // looking sideways; stretching the full row to every new eye rect is not a
 // backdrop coverage fix. Use the actual orthographic + cached-lens path.
 {
  for(bool perspectiveRaster:{false,true}){
  std::fill(projection,projection+16,0);projection[0]=2.f/320;projection[5]=-2.f/240;projection[12]=-1;projection[13]=1;projection[15]=1;
  if(perspectiveRaster)std::copy(sourceLens.begin(),sourceLens.end(),projection);
  p.setUniformValue("placementPattern",1);
  for(float degrees:{0.f,15.f}){
   camera::Matrix rotation{};rotation[5]=rotation[15]=1;const float a=degrees*3.14159265359f/180.f;rotation[0]=rotation[10]=std::cos(a);rotation[8]=std::sin(a);rotation[2]=-std::sin(a);
   for(unsigned eye=0;eye<2;++eye){auto lens=sourceLens;lens[0]=eye?1.05f:.8f;lens[5]=1.f;lens[8]=eye?-.15f:.15f;gNativeClipFromGameView[eye]=camera::Multiply(lens,rotation);if(perspectiveRaster){gNativeClipFromGameView[eye][12]+=300;gNativeClipFromGameView[eye][13]-=500;}}
   reset();p.setUniformValue("pixelRect",QVector4D(0,0,320,240));
   {rmgxr::inspector::ArmRoute(&outcomes,sink,3,unsigned(degrees));rmgxr::inspector::RouteScope scope;DrawSharedBackdrop(p.programId(),observedDraw,false,0,nullptr,false,false,perspectiveRaster);}
   assert(outcomes.back().cover[0]==rmgxr::inspector::Cover::AuthoredRaster&&outcomes.back().cover[1]==rmgxr::inspector::Cover::AuthoredRaster);
   assert(outcomes.back().calls[0]==1&&outcomes.back().calls[1]==1&&outcomes.back().calls[2]==1&&outcomes.back().calls[3]==0);
   for(unsigned eye=0;eye<2;++eye){
    camera::Matrix transform{};assert(backdrop::RotationOnly(inverse,gNativeClipFromGameView[eye],transform));
    const float x=-.5f;const float expected=(.5f+.5f*(transform[0]*x+transform[12])/(transform[3]*x+transform[15]))*kEyeWidth-.5f;
    gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[eye]);std::vector<unsigned char>pixels(kEyeWidth*4);gpu->glReadPixels(0,48,kEyeWidth,1,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());float sum=0;unsigned n=0;
    for(unsigned x=0;x<kEyeWidth;++x)if(pixels[x*4+1]>250&&pixels[x*4+2]<5){sum+=x;++n;}
    const float measured=n?sum/n:-1000;
    std::cout<<"raster-placement yaw="<<degrees<<" eye="<<eye<<" expected="<<expected<<" measured="<<measured<<"\n";
    if(!n||std::abs(expected-measured)>2){std::cerr<<"FAIL: original raster artwork moves with dynamic eye-cover stretching\n";return 1;}
   }
  }
  }
 }
 std::copy(sourceLens.begin(),sourceLens.end(),projection);p.setUniformValue("placementPattern",0);
 // An inset opaque CI8 source image precedes world geometry. Its small
 // strips must compose behind that world, not into the independent HUD layer.
 {
  std::fill(projection,projection+16,0);projection[0]=2.f/320;projection[5]=2.f/240;projection[12]=-1;projection[13]=1;projection[15]=1;
  gDP.otherMode.cycleType=G_CYC_COPY;gDP.otherMode.alphaCompare=G_AC_NONE;
  gDP.textureImage.format=G_IM_FMT_CI;gDP.textureImage.size=G_IM_SIZ_8b;gDP.textureImage.width=296;
  for(unsigned eye=0;eye<2;++eye){auto lens=sourceLens;lens[0]=eye?1.05f:.8f;lens[5]=1.f;lens[8]=eye?-.15f:.15f;gNativeClipFromGameView[eye]=lens;}
  reset();p.setUniformValue("sourceColor",QVector4D(.1,.6,.9,1));
  const auto start=outcomes.size();unsigned tiles=0;
  for(unsigned y=20;y<220;y+=6)for(unsigned x:{12U,92U}){
   const float right=x==12?92.f:308.f,bottom=std::min(float(y+6),220.f);
   const bool bg=overlay::SharedBackdrop(x,y,right,bottom,true,false,false);assert(bg);
   assert(rmgxr::two_d::Resolve({0,false,false,false,bg,overlay::HudRect(x,y,right,bottom,true,false,false),false})==rmgxr::two_d::Role::Background);
   overlay::gSharedPhase.Backdrop();p.setUniformValue("pixelRect",QVector4D(x,y,right,bottom));
   rmgxr::inspector::ArmRoute(&outcomes,sink,4,tiles++);rmgxr::inspector::RouteScope scope;DrawSharedBackdrop(p.programId(),observedDraw,false,0);
  }
  for(unsigned i=start;i<outcomes.size();++i){assert(outcomes[i].calls[0]==1&&outcomes[i].calls[1]==1&&outcomes[i].calls[2]==1&&outcomes[i].calls[3]==0);}
  for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);unsigned char px[4];gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);assert(px[2]>=228);}
  QOpenGLShaderProgram world;assert(world.addShaderFromSourceCode(QOpenGLShader::Vertex,"#version 330 core\nvoid main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);gl_Position=vec4(q*.4-.2,0,1);}"));
  assert(world.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 c;void main(){c=vec4(0,1,0,1);}"));assert(world.link()&&world.bind());
  overlay::gSharedPhase.World();gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_CULL_FACE);
  for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glViewport(0,0,kEyeWidth,kEyeHeight);gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);unsigned char px[4];gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);assert(px[1]==255&&px[2]==0);}
  assert(!overlay::SharedBackdrop(12,20,92,26,true,false,false));
  std::cout<<"Inset wide CI8 COPY -> live shared backdrop GPU PASS: "<<tiles<<" source tiles, each source=1/left=1/right=1/HUD=0; later world foreground visible in both eyes\n";
  p.bind();gDP.textureImage={};gDP.otherMode.cycleType=G_CYC_1CYCLE;std::copy(sourceLens.begin(),sourceLens.end(),projection);
 }
 // Coverage evidence for original small triangle tiles, with no ROM or
 // texture address key. Two complete source frames train the bounded history.
 {
  overlay::gSharedCanvas.Reset();overlay::gSharedPhase.Reset();
  std::fill(projection,projection+16,0);projection[0]=.00624084473f;projection[5]=.00833129883f;projection[10]=-1;projection[12]=projection[13]=projection[14]=-1;projection[15]=1;
  gDP.otherMode._u64=0x882c3f00552048ULL;gDP.combine.mux=0x38fffffffffcf87cULL;gSP.geometryMode=8708;gSP.texture.on=1;
  gDP.textureImage.format=G_IM_FMT_RGBA;gDP.textureImage.size=G_IM_SIZ_16b;gDP.textureImage.width=1;
  gDP.scissor={};gDP.scissor.lrx=320;gDP.scissor.uly=8;gDP.scissor.lry=232;
  SPVertex screen[4]{};u16 elements[]={0,1,2,0,2,3};
  struct Mesh{SPVertex*vertices;unsigned verticesCount;const void*elements;unsigned elementsCount;unsigned elementsType=0x1403;}mesh{screen,4,elements,6};
  auto grid=[&](bool render,bool expected){unsigned tiles=0;for(unsigned y=0;y<240;y+=20)for(unsigned x=0;x<320;x+=80){
   const float xs[]={float(x),float(x+80),float(x+80),float(x)},ys[]={float(y),float(y),float(y+20),float(y+20)};
   for(unsigned i=0;i<4;++i){screen[i]={};screen[i].x=xs[i]/160-1;screen[i].y=1-ys[i]/120;screen[i].w=1;screen[i].a=1;}
   const bool bg=overlay::SharedBackdropTriangles(mesh);assert(bg==expected);
   if(render){assert(rmgxr::two_d::Resolve({0,false,false,false,bg,overlay::HudTriangles(mesh),false})==rmgxr::two_d::Role::Background);
    overlay::gSharedPhase.Backdrop();p.setUniformValue("pixelRect",QVector4D(x,y,x+80,y+20));
    rmgxr::inspector::ArmRoute(&outcomes,sink,5,tiles);rmgxr::inspector::RouteScope scope;DrawSharedBackdrop(p.programId(),observedDraw,false,0);}
   ++tiles;
  }};
  for(unsigned frame=0;frame<2;++frame){grid(false,false);overlay::gSharedCanvas.EndFrame(true);overlay::gSharedPhase.Reset();}
  reset();p.setUniformValue("sourceColor",QVector4D(.1,.6,.9,1));const auto start=outcomes.size();grid(true,true);
  assert(outcomes.size()==start+48);for(unsigned i=start;i<outcomes.size();++i)assert(outcomes[i].calls[0]==1&&outcomes[i].calls[1]==1&&outcomes[i].calls[2]==1&&outcomes[i].calls[3]==0);
  QOpenGLShaderProgram world;assert(world.addShaderFromSourceCode(QOpenGLShader::Vertex,"#version 330 core\nvoid main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);gl_Position=vec4(q*.4-.2,0,1);}"));
  assert(world.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 c;void main(){c=vec4(0,1,0,1);}"));assert(world.link()&&world.bind());
  gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_CULL_FACE);
  for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glViewport(0,0,kEyeWidth,kEyeHeight);unsigned char px[4];gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);assert(px[2]>=228);gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);assert(px[1]==255&&px[2]==0);}
  overlay::gSharedPhase.World();assert(!overlay::SharedBackdropTriangles(mesh));overlay::gSharedCanvas.EndFrame(true);
  std::cout<<"Learned source canvas -> live shared backdrop GPU PASS: 48 triangle tiles; source=1/left=1/right=1/HUD=0 each; later world foreground remains visible in both eyes\n";
  p.bind();overlay::gSharedCanvas.Reset();gSP.texture.on=0;gSP.geometryMode=0;gDP.scissor={};gDP.textureImage={};gDP.otherMode._u64=0;std::copy(sourceLens.begin(),sourceLens.end(),projection);
 }
 // The captured modified-pixel canvas belongs behind native actors, even
 // while the separate projection slot is empty. Retain original image bounds.
 {
  VI.width=480;VI.height=240;gDP.colorImage.width=480;gDP.colorImage.address=0x300000;gDP.depthImageAddress=0;
  std::fill(projection,projection+16,0);gDP.otherMode._u64=0x8acef005041c8ULL;gDP.combine.mux=0x385196a3112cfe7fULL;
  gSP.geometryMode=0x200004;gSP.texture.on=1;gDP.scissor={};gDP.scissor.lrx=480;gDP.scissor.lry=240;
  overlay::gSharedCanvas.Reset();overlay::gSharedPhase.Reset();
  SPVertex v[4]{};u16 indices[]={0,1,2,0,2,3};
  struct ModifiedMesh{SPVertex*vertices;unsigned verticesCount;const void*elements;unsigned elementsCount;unsigned elementsType=0x1403;}mesh{v,4,indices,6};
  QOpenGLShaderProgram tile;
  auto shader=rmgxr::DirectProjectionVertex("#version 330 core\n uniform vec4 pixelRect;uniform vec2 sourceZW;void main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);vec2 xy=mix(pixelRect.xy,pixelRect.zw,q);gl_Position=vec4((xy-vec2(320.0))/320.0*sourceZW.y,sourceZW.x,sourceZW.y);}");
  assert(tile.addShaderFromSourceCode(QOpenGLShader::Vertex,shader.c_str()));assert(tile.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\n out vec4 c;void main(){c=vec4(.1,.6,.9,1);}"));assert(tile.link()&&tile.bind());tile.setUniformValue("sourceZW",QVector2D(0,500));
  auto grid=[&](bool render,bool expected){unsigned n=0;for(unsigned y=0;y<240;y+=30)for(unsigned x=0;x<480;x+=96){
   for(unsigned i=0;i<4;++i){v[i]={};v[i].x=x+((i==1||i==2)?96:0);v[i].y=y+((i>=2)?30:0);v[i].w=500;v[i].a=(i&1)?1.f:.498039246f;v[i].modify=MODIFY_XY|MODIFY_Z;}
   const bool bg=overlay::ModifiedRasterBackdrop(mesh);assert(bg==expected);
   if(render){const bool hud=!bg&&overlay::ModifiedRasterUI(mesh);assert(!hud);overlay::gSharedPhase.Backdrop();tile.setUniformValue("pixelRect",QVector4D(x,y,x+96,y+30));
    rmgxr::inspector::ArmRoute(&outcomes,sink,10,n);rmgxr::inspector::RouteScope scope;DrawSharedBackdrop(tile.programId(),observedDraw,false,0,nullptr,false,false,true);}
   ++n;
  }};
  for(unsigned f=0;f<2;++f){grid(false,false);overlay::gSharedCanvas.EndFrame(true);overlay::gSharedPhase.Reset();}
  reset();auto start=outcomes.size();grid(true,true);assert(outcomes.size()==start+40);
  for(unsigned i=start;i<outcomes.size();++i){assert(outcomes[i].calls[0]==1&&outcomes[i].calls[1]==1&&outcomes[i].calls[2]==1&&outcomes[i].calls[3]==0);assert(outcomes[i].cover[0]==rmgxr::inspector::Cover::AuthoredRaster&&outcomes[i].cover[1]==rmgxr::inspector::Cover::AuthoredRaster);}
  QOpenGLShaderProgram world;assert(world.addShaderFromSourceCode(QOpenGLShader::Vertex,"#version 330 core\n void main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);gl_Position=vec4(q*.4-.2,0,1);}"));assert(world.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\n out vec4 c;void main(){c=vec4(0,1,0,1);}"));assert(world.link()&&world.bind());gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_CULL_FACE);
  for(auto target:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,target);gpu->glViewport(0,0,kEyeWidth,kEyeHeight);unsigned char px[4];gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);assert(px[2]>=228);gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);assert(px[1]==255&&px[2]==0);}
  overlay::gSharedPhase.World();assert(!overlay::ModifiedRasterBackdrop(mesh));
  // Far-depth XY-only source tiles use the same live backdrop implementation.
  // Match captured 320x240/64x32 grid plus the left offscreen column, W157.
  VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.scissor.lrx=320;gDP.scissor.lry=240;
  gDP.otherMode._u64=0x98ac7f0f0a7039ULL;gSP.geometryMode=8389127;std::copy(sourceLens.begin(),sourceLens.end(),projection);
  tile.bind();tile.setUniformValue("sourceZW",QVector2D(149.037338f,157));reset();start=outcomes.size();
  unsigned farTiles=0;
  for(unsigned y=0;y<240;y+=32)for(int x=-64;x<320;x+=64){const unsigned bottom=std::min(y+32,240U);
   for(unsigned i=0;i<4;++i){v[i]={};v[i].x=x+((i==1||i==2)?64:0);v[i].y=i>=2?bottom:y;v[i].z=149.037338f;v[i].w=157;v[i].a=1;v[i].modify=MODIFY_XY;}
   assert(overlay::ModifiedXYQuadBackdrop(mesh)&&!overlay::ModifiedXYQuadUI(mesh));
   tile.setUniformValue("pixelRect",QVector4D(x,y,x+64,bottom));
   {rmgxr::inspector::ArmRoute(&outcomes,sink,11,farTiles++);rmgxr::inspector::RouteScope scope;DrawSharedBackdrop(tile.programId(),observedDraw,false,0,nullptr,false,false,true);}
  }
  assert(farTiles==48&&outcomes.size()==start+48);
  for(unsigned i=start;i<outcomes.size();++i){assert(outcomes[i].calls[0]==1&&outcomes[i].calls[1]==1&&outcomes[i].calls[2]==1&&outcomes[i].calls[3]==0);assert(outcomes[i].cover[0]==rmgxr::inspector::Cover::AuthoredRaster);}
  world.bind();gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_CULL_FACE);
  for(auto target:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,target);gpu->glViewport(0,0,kEyeWidth,kEyeHeight);unsigned char px[4];gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);assert(px[2]>=228);float depth;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(std::abs(depth-.7)<.0001);gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);assert(px[1]==255&&px[2]==0);}
  std::cout<<"Far XYSCREEN background GPU PASS:48 live source tiles, both eyes once/HUD zero, authored bounds/depth retained, later world foreground visible\n";
  std::cout<<"Modified canvas GPU PASS:40 live tiles tosource/left/right, zeroHUD, authored bounds, later world object visible in both eyes\n";
  p.bind();VI.width=320;VI.height=240;gDP.colorImage.width=320;overlay::gSharedCanvas.Reset();overlay::gSharedPhase.Reset();gSP.texture.on=0;gSP.geometryMode=0;gDP.scissor={};gDP.textureImage={};gDP.otherMode._u64=0;std::copy(sourceLens.begin(),sourceLens.end(),projection);
 }
 // Shifted orthographic source canvas: live tiles must be backgrounds,
 // with no positional head/IPD parallax and no world-depth writes.
 {
  VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=3887104;gDP.depthImageAddress=1024;
  const float shifted[]={.00624084473f,0,0,0,0,.00833129883f,0,0,0,0,-.666656494f,0,-5,-3.71665955f,-1,1};
  std::copy(shifted,shifted+16,projection);std::copy(shifted,shifted+16,&gSP.matrix.combined[0][0]);
  gDP.otherMode._u64=0x882c3f0f0a4000ULL;gSP.geometryMode=8708;gSP.texture.on=1;p.bind();p.setUniformValue("sourceColor",QVector4D(.2,.5,.9,1));
  SPVertex v[6]{};struct ShiftedMesh{SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403;}mesh{v,6};
  std::array<std::vector<unsigned char>,2>reference;auto eyes=gNativeClipFromGameView;
  for(unsigned moved=0;moved<2;++moved){reset();if(moved)for(auto&m:gNativeClipFromGameView){m[12]+=300;m[13]-=200;m[14]+=500;}
   const auto start=outcomes.size();unsigned n=0;
   for(unsigned y=0;y<3;++y)for(unsigned x=0;x<3;++x){const float x0=-1+x*2.f/3,x1=-1+(x+1)*2.f/3,y0=-1+y*2.f/3,y1=-1+(y+1)*2.f/3;
    const float xs[]={x0,x1,x0,x1,x1,x0},ys[]={y0,y0,y1,y0,y1,y1};
    for(unsigned i=0;i<6;++i){v[i]={};v[i].x=xs[i];v[i].y=ys[i];v[i].z=-.333343506f;v[i].w=1;}
    assert(overlay::ScrollingRasterBackdrop(mesh));overlay::gSharedPhase.Backdrop();p.setUniformValue("pixelRect",QVector4D((x0+1)*160,(1-y1)*120,(x1+1)*160,(1-y0)*120));
    {rmgxr::inspector::ArmRoute(&outcomes,sink,12,n++);rmgxr::inspector::RouteScope scope;DrawSharedBackdrop(p.programId(),observedDraw,false,0,nullptr,false,false,true);}
   }
   assert(outcomes.size()==start+9);for(unsigned i=start;i<outcomes.size();++i)assert(outcomes[i].calls[0]==1&&outcomes[i].calls[1]==1&&outcomes[i].calls[2]==1&&outcomes[i].calls[3]==0);
   for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[eye]);std::vector<unsigned char>image(kEyeWidth*kEyeHeight*4);gpu->glReadPixels(0,0,kEyeWidth,kEyeHeight,GL_RGBA,GL_UNSIGNED_BYTE,image.data());if(!moved)reference[eye]=image;else assert(reference[eye]==image);float depth;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(std::abs(depth-.7)<.0001);assert(image[(48*kEyeWidth+64)*4+2]>220);}
  }
  gNativeClipFromGameView=eyes;overlay::gSharedPhase.World();assert(!overlay::ScrollingRasterBackdrop(mesh));
  std::cout<<"Scrolling ortho backdrop GPU PASS: captured shifted lens, nine live tiles/source and both eyes once, zeroHUD, image identical under head translation, stored depth unchanged\n";
  p.bind();overlay::gSharedPhase.Reset();gSP.texture.on=0;gSP.geometryMode=0;gDP.otherMode._u64=0;gDP.depthImageAddress=0;std::copy(sourceLens.begin(),sourceLens.end(),projection);
 }
 // Source-observed sky consists of opaque SHADE bands, separate from clouds.
 // Exercise the actual new shader, producer classifier and both eye callbacks.
 {
  QOpenGLShaderProgram gradientProgram;
  const auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nuniform vec4 pixelRect;uniform int rawRaster;void main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);vec2 n=mix(pixelRect.xy,pixelRect.zw,q);if(rawRaster!=0)n=(n-vec2(1,1.-640./240.))/vec2(2,-640./240.);gl_Position=vec4(n,0,1);}");
  const auto fragment=rmgxr::DirectProjectionFragment("#version 330 core\nout vec4 fragColor;void main(){fragColor=vec4(.1,.2,.3,1);}",true);
  assert(gradientProgram.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(gradientProgram.addShaderFromSourceCode(QOpenGLShader::Fragment,fragment.c_str()));assert(gradientProgram.link()&&gradientProgram.bind());
  struct GradientVertex{float x,y,z=0,w=1,r=0,g=0,b=0,a=1;unsigned modify=0;};
  struct GradientCombiner{
   bool usesTexture()const{return false;}
   const GradientCombiner&getKey()const{return *this;}
   std::uint64_t getMux()const{return 0;}
  };
  struct GradientParams{GradientVertex*vertices;unsigned verticesCount=6;void*elements=nullptr;unsigned elementsCount=0,elementsType=0;GradientCombiner*combiner=nullptr;};
  const float horizon=.216369628f;unsigned sourceCalls=0,eyeCalls=0;bool rawRaster=false;
  camera::Matrix inverse{};assert(camera::InversePerspective(sourceLens.data(),inverse));gSharedLens.Observe(0,inverse);
  std::fill(projection,projection+16,0);projection[0]=.00624084473f;projection[5]=.00833129883f;projection[10]=-.399993896f;projection[12]=projection[13]=projection[14]=-1;projection[15]=1;
  gSP.geometryMode=8389124;gDP.otherMode._u64=0x882cff0f0a4000ULL;gDP.combine.mux=0x38fffffffffe793cULL;gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;
  const std::array<float,4> bottom{.1f,.2f,.3f,1},middle{.5f,.6f,.8f,1},top{.05f,.2f,.7f,1};
  auto paint=[&](float low,float high,const auto&c0,const auto&c1){
   GradientVertex v[]={{-1,low},{1,low},{-1,high},{1,low},{1,high},{-1,high}};
   for(auto&x:v){const auto&c=x.y==low?c0:c1;x.r=c[0];x.g=c[1];x.b=c[2];}
   GradientParams params{v};assert(overlay::SharedBackdropTriangles(params));const auto band=overlay::GradientBackdrop(params,true);assert(band.active);
   gradientProgram.setUniformValue("pixelRect",QVector4D(-1,low,1,high));gradientProgram.setUniformValue("rawRaster",int(rawRaster));
   {rmgxr::inspector::ArmRoute(&outcomes,sink,6,sourceCalls);rmgxr::inspector::RouteScope observation;
   DrawSharedBackdrop(gradientProgram.programId(),[&]{rmgxr::inspector::ObserveDraw([&]{GLint f=0;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(f==GLint(fbo[2]))++sourceCalls;else ++eyeCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},[&]{GLint target=0;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);return rmgxr::inspector::MatchTarget(target,fbo[2],fbo[0],fbo[1],0);});},!rawRaster,0,&band);}
   assert(outcomes.back().cover[0]==rmgxr::inspector::Cover::GradientSphere&&outcomes.back().cover[1]==rmgxr::inspector::Cover::GradientSphere);
   assert(outcomes.back().calls[0]==1&&outcomes.back().calls[1]==1&&outcomes.back().calls[2]==1&&outcomes.back().calls[3]==0);
   GLint flag=1;gpu->glGetUniformiv(gradientProgram.programId(),gpu->glGetUniformLocation(gradientProgram.programId(),"uRMGXRGradientEnabled"),&flag);assert(flag==0);
  };
  unsigned passes=0;
  for(bool raw:{false,true})for(float yaw:{-180.f,-90.f,-60.f,0.f,60.f,90.f,180.f})for(float pitch:{-.6f,0.f,.6f}){
   rawRaster=raw;auto scaledInverse=inverse;if(raw)for(auto&v:scaledInverse)v*=2;gSharedLens.Observe(0,scaledInverse);
   camera::Matrix ry{},rx{};ry[5]=ry[15]=1;const float a=yaw*.01745329252f;ry[0]=ry[10]=std::cos(a);ry[8]=std::sin(a);ry[2]=-std::sin(a);rx[0]=rx[15]=1;rx[5]=rx[10]=std::cos(pitch);rx[6]=std::sin(pitch);rx[9]=-std::sin(pitch);
   for(unsigned eye=0;eye<2;++eye){auto lens=sourceLens;lens[0]=eye?1.05f:.8f;lens[5]=1.f;lens[8]=eye?-.15f:.15f;gNativeClipFromGameView[eye]=camera::Multiply(lens,camera::Multiply(rx,ry));gNativeClipFromGameView[eye][12]=eye?50:-50;}
   reset();gradientProgram.bind();paint(horizon,1,middle,top);paint(-1,horizon,bottom,middle);
   for(unsigned eye=0;eye<2;++eye){
    gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[eye]);std::vector<unsigned char>px(kEyeWidth*kEyeHeight*4);gpu->glReadPixels(0,0,kEyeWidth,kEyeHeight,GL_RGBA,GL_UNSIGNED_BYTE,px.data());sky::RayMatrix rays{};assert(sky::Unproject(gNativeClipFromGameView[eye],rays));
    for(unsigned y=0;y<kEyeHeight;++y)for(unsigned x=0;x<kEyeWidth;++x){float qx=2*(x+.5f)/kEyeWidth-1,qy=2*(y+.5f)/kEyeHeight-1;float ray[3];for(unsigned k=0;k<3;++k)ray[k]=rays[k]*qx+rays[4+k]*qy+rays[8+k];const float sy=(ray[1]/std::max(std::hypot(ray[0],ray[2]),.000001f)-inverse[13])/inverse[5];
     const bool upper=sy>=horizon;const auto&c0=upper?middle:bottom;const auto&c1=upper?top:middle;const float t=std::clamp((sy-(upper?horizon:-1))/(upper?1-horizon:horizon+1),0.f,1.f);const auto i=(y*kEyeWidth+x)*4;
     assert(px[i+3]==255);for(unsigned k=0;k<3;++k)assert(std::abs(int(px[i+k])-int(std::lround((c0[k]+(c1[k]-c0[k])*t)*255)))<=2);
    }float depthValue=0;gpu->glReadPixels(kEyeWidth/2,kEyeHeight/2,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depthValue);assert(std::abs(depthValue-.7f)<.00001f);++passes;
   }
  }
  assert(sourceCalls==84&&eyeCalls==168);
  gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[2]);unsigned char desktop[4];gpu->glReadPixels(kEyeWidth/2,kEyeHeight/2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,desktop);assert(desktop[0]>=24&&desktop[0]<=27&&desktop[1]>=50&&desktop[1]<=52);
  std::cout<<"Shared gradient sphere GPU PASS: "<<passes<<" complete asymmetric eye images at yaw +/-180, +/-90, +/-60 and pitch; NDC and actual raster orientation; per-pixel source-color/ray oracle; translation ignored; original callback once, eye callbacks once, HUD zero and uniform reset\n";
  p.bind();gSP.geometryMode=0;gDP.otherMode._u64=0;std::copy(sourceLens.begin(),sourceLens.end(),projection);
 }
 // Real sampled artwork must retain its fragment source and pixel detail.
 {
  QOpenGLShaderProgram imageProgram;
  const std::string imageFragment="#version 330 core\nuniform sampler2D image;in vec2 uv;out vec4 fragColor;void main(){fragColor=texture(image,uv);if(fragColor.a<.5)discard;}";
  // Since1.13L all fragments include a disabled-by-default source depth mask.
  // Texture sampling/alpha equations must survive; textual identity is no
  // longer the contract. The pixel oracle below checks every source texel.
  const auto imageOutput=rmgxr::DirectProjectionFragment(imageFragment);
  assert(imageOutput.find("fragColor=texture(image,uv);if(fragColor.a<.5)discard;")!=std::string::npos);
  assert(imageOutput.find("uRMGXRGradientEnabled")==std::string::npos);
  const auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nuniform vec4 pixelRect;out vec2 uv;void main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);uv=q;vec2 n=mix(pixelRect.xy,pixelRect.zw,q);n=(n-vec2(1,1.-640./240.))/vec2(2,-640./240.);gl_Position=vec4(n,0,1);}");
  assert(imageProgram.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(imageProgram.addShaderFromSourceCode(QOpenGLShader::Fragment,imageOutput.c_str()));assert(imageProgram.link()&&imageProgram.bind());
  assert(gpu->glGetUniformLocation(imageProgram.programId(),"uRMGXRGradientRays")==-1);
  GLuint image=0;gpu->glGenTextures(1,&image);gpu->glActiveTexture(GL_TEXTURE0);gpu->glBindTexture(GL_TEXTURE_2D,image);
  unsigned char pixels[8*8*4];for(unsigned y=0;y<8;++y)for(unsigned x=0;x<8;++x){auto*i=pixels+(y*8+x)*4;i[0]=x*29+11;i[1]=y*27+7;i[2]=203;i[3]=255;if(x>=2&&x<=5&&y>=2&&y<=5)i[0]=i[1]=i[2]=255;}
  gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,8,8,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);imageProgram.setUniformValue("image",0);
  camera::Matrix inverse{};assert(camera::InversePerspective(sourceLens.data(),inverse));gSharedLens.Observe(0,inverse);for(auto&eye:gNativeClipFromGameView)eye=sourceLens;
  std::fill(projection,projection+16,0);projection[0]=2.f/320;projection[5]=-2.f/240;projection[12]=-1;projection[13]=1;projection[15]=1;
  unsigned sourceCalls=0,eyeCalls=0;auto imageDraw=[&]{rmgxr::inspector::ObserveDraw([&]{GLint target=0;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);if(target==GLint(fbo[2]))++sourceCalls;else ++eyeCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},[&]{GLint target=0;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);return rmgxr::inspector::MatchTarget(target,fbo[2],fbo[0],fbo[1],0);});};
  reset();imageProgram.setUniformValue("pixelRect",QVector4D(-1,-1,1,1));{rmgxr::inspector::ArmRoute(&outcomes,sink,7,0);rmgxr::inspector::RouteScope scope;DrawSharedBackdrop(imageProgram.programId(),imageDraw,false,0);}
  assert(sourceCalls==1&&eyeCalls==2&&outcomes.back().cover[0]==rmgxr::inspector::Cover::AuthoredRaster);
  for(auto target:{fbo[0],fbo[1],fbo[2]}){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,target);for(unsigned y=0;y<8;++y)for(unsigned x=0;x<8;++x){unsigned char actual[4];float nx=2*(x+.5f)/8-1,ny=2*(y+.5f)/8-1;if(target==fbo[2]){nx=(nx-1)/2;ny=(ny-(1-640.f/240))/(-640.f/240);}gpu->glReadPixels(int((nx*.5f+.5f)*kEyeWidth),int((ny*.5f+.5f)*kEyeHeight),1,1,GL_RGBA,GL_UNSIGNED_BYTE,actual);for(unsigned k=0;k<4;++k)if(actual[k]!=pixels[(y*8+x)*4+k]){std::cerr<<"image mismatch target="<<target<<" eye0="<<fbo[0]<<" desktop="<<fbo[2]<<" cell="<<x<<","<<y<<" channel="<<k<<" actual="<<int(actual[k])<<" expected="<<int(pixels[(y*8+x)*4+k])<<"\n";assert(false);}}}
  std::cout<<"Sampled menu RGBA regression PASS: textured fragment source unchanged; all 64 color cells in both eyes and desktop retained after gradient programs\n";
  const unsigned repeats=unsigned(std::clamp(std::ceil(6.28318530718f/(2*std::atan(inverse[0]/-inverse[14]))),4.f,16.f));
  qunsetenv("RMG_XR_EXPERIMENTAL_STABLE_CLOUDS");
  rmgxr::gradient::Band cloud;cloud.cloud=true;cloud.sprite={.85f,.3f,1.15f,.5f};cloud.material=123;unsigned checked=0;
  for(float degrees:{-180.f,-90.f,0.f,90.f,180.f}){
   camera::Matrix rotation{};rotation[5]=rotation[15]=1;const float a=degrees*.01745329252f;rotation[0]=rotation[10]=std::cos(a);rotation[8]=std::sin(a);rotation[2]=-std::sin(a);for(unsigned e=0;e<2;++e){auto lens=sourceLens;lens[0]=e?1.05f:.8f;lens[5]=1;lens[8]=e?-.15f:.15f;gNativeClipFromGameView[e]=camera::Multiply(lens,rotation);}
   reset();overlay::gSharedPhase.sky=true;sourceCalls=eyeCalls=0;imageProgram.bind();imageProgram.setUniformValue("pixelRect",QVector4D(.85f,.3f,1.15f,.5f));
   {rmgxr::inspector::ArmRoute(&outcomes,sink,8,checked);rmgxr::inspector::RouteScope scope;DrawSharedBackdrop(imageProgram.programId(),imageDraw,false,0,&cloud);}
   assert(sourceCalls==1&&eyeCalls==2*repeats&&outcomes.back().cover[0]==rmgxr::inspector::Cover::CylindricalSprites&&outcomes.back().calls[3]==0);
   for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[eye]);for(unsigned copy=0;copy<repeats;++copy){const float theta=(.5f+copy)*6.28318530718f/repeats;const float ray[]={std::sin(theta),.4f*inverse[5]/-inverse[14],-std::cos(theta)};const auto&m=gNativeClipFromGameView[eye];const float w=m[3]*ray[0]+m[7]*ray[1]+m[11]*ray[2];if(w<=0)continue;const float nx=(m[0]*ray[0]+m[4]*ray[1]+m[8]*ray[2])/w,ny=(m[1]*ray[0]+m[5]*ray[1]+m[9]*ray[2])/w;if(std::abs(nx)>.85f||std::abs(ny)>.85f)continue;const int px=int((nx*.5f+.5f)*kEyeWidth),py=int((ny*.5f+.5f)*kEyeHeight);bool white=false;for(int y=-2;y<=2;++y)for(int x=-2;x<=2;++x){unsigned char pixel[4];gpu->glReadPixels(px+x,py+y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);white|=pixel[0]==255&&pixel[1]==255&&pixel[2]==255&&pixel[3]==255;}assert(white);++checked;}}
   GLint enabled=1;gpu->glGetUniformiv(imageProgram.programId(),gpu->glGetUniformLocation(imageProgram.programId(),"uRMGXRCloudEnabled"),&enabled);assert(enabled==0);assert(!gpu->glIsEnabled(GL_SCISSOR_TEST));
  }
  std::cerr<<"cloud visible centers="<<checked<<" repeats="<<repeats<<"\n";assert(checked>=6);
  qputenv("RMG_XR_EXPERIMENTAL_STABLE_CLOUDS","1");
  DestroyStableClouds();rmgxr::gradient::Band palette;palette.bottom={.1f,.2f,.3f,1};palette.top={.4f,.5f,.6f,1};BeginStableSky(palette);
  for(unsigned y=0;y<8;++y)for(unsigned x=0;x<8;++x)if(x==0||y==0||x==7||y==7)pixels[(y*8+x)*4+3]=0;else if(x>=2&&x<=5&&y>=2&&y<=5)pixels[(y*8+x)*4+3]=128;
  gpu->glBindTexture(GL_TEXTURE_2D,image);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,8,8,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
  gDirectSerial=100;reset();overlay::gSharedPhase.sky=true;for(auto&eye:gNativeClipFromGameView){eye=sourceLens;eye[0]=.8f;eye[5]=1;}
  cloud.sprite={.85f,.3f,1.15f,.5f};cloud.material=123;imageProgram.bind();imageProgram.setUniformValue("pixelRect",QVector4D(.85f,.3f,1.15f,.5f));
  {rmgxr::inspector::ArmRoute(&outcomes,sink,9,0);rmgxr::inspector::RouteScope scope;DrawSharedBackdrop(imageProgram.programId(),imageDraw,false,0,&cloud);}
  assert(outcomes.back().calls[0]==1&&outcomes.back().calls[1]==0&&outcomes.back().calls[2]==0&&outcomes.back().calls[4]==1&&outcomes.back().cover[0]==rmgxr::inspector::Cover::StableSkySprite);
  assert(gStableClouds[0].texture&&gStableClouds[0].texture!=image);const GLuint retainedTexture=gStableClouds[0].texture;
  gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,gStableClouds[0].fbo);unsigned char half[4];gpu->glReadPixels(128,64,1,1,GL_RGBA,GL_UNSIGNED_BYTE,half);assert(half[0]>=127&&half[0]<=129&&half[3]>=127&&half[3]<=129);
  std::vector<unsigned char> reference;
  for(unsigned frame=0;frame<7;++frame){
   gDirectSerial=101+frame;reset();overlay::gSharedPhase.sky=true;BeginStableSky(palette);
   if(frame%2){imageProgram.bind();cloud.sprite={-.7f,.2f,-.4f,.4f};imageProgram.setUniformValue("pixelRect",QVector4D(-.7f,.2f,-.4f,.4f));DrawSharedBackdrop(imageProgram.programId(),imageDraw,false,0,&cloud);}
   // Even when the game emits no cloud draws, the owned layer remains.
   RenderStableClouds();gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);std::vector<unsigned char>current(kEyeWidth*kEyeHeight*4);gpu->glReadPixels(0,0,kEyeWidth,kEyeHeight,GL_RGBA,GL_UNSIGNED_BYTE,current.data());
   if(frame==0){reference=current;unsigned visible=0;for(unsigned i=3;i<current.size();i+=4)visible+=current[i]>0;assert(visible>30);}else assert(current==reference);
   float z=0;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-.7f)<.00001f);
   assert(gStableClouds[0].texture==retainedTexture&&gStableSeed==100);
   // Mutate the source material after seeding; an owned image must not alias it.
   unsigned char changed[8*8*4];std::fill(changed,changed+sizeof(changed),255);gpu->glBindTexture(GL_TEXTURE_2D,image);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,8,8,0,GL_RGBA,GL_UNSIGNED_BYTE,changed);
  }
  overlay::gSharedPhase.Reset();RenderStableClouds();assert(gStableReset);BeginStableSky(palette);assert(!gpu->glIsTexture(retainedTexture)&&!gStableClouds[0].texture);DestroyStableClouds();
  std::cout<<"Stable cloud ownership GPU PASS: texture snapshot retains transparency; seven source frames with omitted/moving/material-mutated sprites give identical cloud layer; eye depth unchanged; non-sky scene reset releases owned texture\n";
  qunsetenv("RMG_XR_EXPERIMENTAL_STABLE_CLOUDS");
  gpu->glDeleteTextures(1,&image);std::cout<<"Live cylindrical cloud GPU PASS: original sprite spans source edge; repeated image centers survive yaw +/-180 and +/-90, source once, bounded eye repeats, HUD zero and uniform reset\n";
  p.bind();gSP.geometryMode=0;gDP.otherMode._u64=0;std::copy(sourceLens.begin(),sourceLens.end(),projection);
 }
 // Optional acceptance regression for the reported return of black borders
 // when looking sideways. This deliberately fails on the imported 0.45A.
 // Recorded WWF menu: 480x240 source tiles with an entirely zero RSP matrix.
 // Only source background evidence admits them; no ROM identity or fake lens.
 {
  VI.width=480;VI.height=240;gDP.colorImage.width=480;gDP.colorImage.address=3963904;gDP.depthImageAddress=0;
  gDP.otherMode._u64=0xacef005041c8ULL;gDP.textureImage.width=240;
  std::fill(projection,projection+16,0);gSharedLens.Reset();overlay::gSharedPhase.Reset();
  for(auto&plane:gDirectProjection){plane={};plane[0]=plane[5]=plane[10]=plane[15]=1;}
  p.bind();p.setUniformValue("placementPattern",0);reset();gpu->glViewport(0,0,480,240);gpu->glDisable(GL_SCISSOR_TEST);
  const auto oldOriginals=originals,oldEyes=eyes;
  for(unsigned row=0;row<5;++row)for(unsigned col=0;col<8;++col){
   const float x0=col*60.f,y0=row*48.f,x1=x0+60,y1=y0+48;
   assert(overlay::SharedBackdrop(x0,y0,x1,y1,true,false,false));overlay::gSharedPhase.Backdrop();
   p.setUniformValue("pixelRect",QVector4D(x0,y0,x1,y1));p.setUniformValue("sourceColor",QVector4D((col+1)/8.f,(row+1)/5.f,.5f,1));
   DrawSharedBackdrop(p.programId(),draw,false,0);
  }
  assert(originals-oldOriginals==40&&eyes-oldEyes==80);
  for(auto f:{fbo[0],fbo[1]}){
   gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);std::vector<unsigned char>pixels(kEyeWidth*kEyeHeight*4);
   gpu->glReadPixels(0,0,kEyeWidth,kEyeHeight,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
   for(unsigned y=0;y<kEyeHeight;++y)for(unsigned x=0;x<kEyeWidth;++x){
    const unsigned col=unsigned((x+.5f)/kEyeWidth*8),row=unsigned((1-(y+.5f)/kEyeHeight)*5),i=(y*kEyeWidth+x)*4;
    assert(pixels[i+3]==255&&std::abs(int(pixels[i])-int(std::lround(255*(col+1)/8.f)))<=1&&std::abs(int(pixels[i+1])-int(std::lround(255*(row+1)/5.f)))<=1);
   }
   float depth=0;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(std::abs(depth-.7f)<.0001f);
  }
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);const auto beforeEyes=eyes;overlay::gSharedPhase.World();DrawSharedBackdrop(p.programId(),draw,false,0);assert(eyes==beforeEyes);
  assert(gpu->glGetError()==GL_NO_ERROR);VI.width=320;gDP.colorImage.width=320;overlay::gSharedPhase.Reset();
  std::cout<<"Projection-free raster GPU PASS: 40 tiles at480x240, zero RSP projection, both complete eyes retain color/order/orientation/depth; desktop once per tile; late world guard retained\n";
 }
 // Captured consumer layout: 352x232 VI, two 160-pixel columns,
 // six-line texrects; most sample a separate producer, last rows are normal.
 // Producer dimensions below deliberately vary from VI (synthetic metadata).
 {
  VI.width=352;VI.height=232;gDP.colorImage.width=352;gDP.colorImage.address=1900544;gDP.depthImageAddress=2238464;
  gDP.otherMode._u64=0x800c3f00504241ULL;
  std::fill(projection,projection+16,0);gSharedLens.Reset();overlay::gSharedPhase.Reset();
  for(auto&plane:gDirectProjection){plane={};plane[0]=plane[5]=plane[10]=plane[15]=1;}
  p.bind();p.setUniformValue("placementPattern",0);reset();gpu->glViewport(0,0,352,232);
  gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(0,0,320,224);
  const auto oldOriginals=originals,oldEyes=eyes;
  const rmgxr::two_d::UiTarget target{352,232,352,false,0,false,false};
  const rmgxr::shared_raster::ImageRange destination{1900544,2063871,352,232,false},producer{2565152,2714719,328,224,false};
  for(unsigned col=0;col<2;++col)for(unsigned row=0;row<40;++row){
   const float x0=col*160.f,y0=row*6.f,x1=x0+160,y1=y0+6;
   const bool sourceImage=row<38;
   assert(sourceImage?rmgxr::shared_raster::SeparateFullRasterImage(target,destination,producer,projection,!overlay::gSharedPhase.world):overlay::SharedBackdrop(x0,y0,x1,y1,true,false,false));
   overlay::gSharedPhase.Backdrop();p.setUniformValue("pixelRect",QVector4D(x0,y0,x1,y1));
   p.setUniformValue("sourceColor",QVector4D(col?0.f:1.f,(row+1)/40.f,col?1.f:0.f,1));
   DrawSharedBackdrop(p.programId(),draw,false,0,nullptr,sourceImage,false);
  }
  assert(originals-oldOriginals==80&&eyes-oldEyes==160);
  for(auto f:{fbo[0],fbo[1]}){
   gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);
   for(int x:{12,42,66,100})for(int y:{8,22,44,66,84}){
    unsigned char pixel[4];gpu->glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
    const unsigned col=unsigned((x+.5f)/kEyeWidth*352)/160;
    const unsigned row=unsigned((1-(y+.5f)/kEyeHeight)*232)/6;
    assert(pixel[3]==255&&pixel[col?2:0]==255&&std::abs(int(pixel[1])-int(std::lround(255*(row+1)/40.f)))<=1);
   }
   float depth=0;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(std::abs(depth-.7f)<.0001f);
  }
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);assert(gpu->glGetError()==GL_NO_ERROR);
  VI.width=320;VI.height=240;gDP.colorImage.width=320;overlay::gSharedPhase.Reset();
  std::cout<<"Separate producer strip GPU PASS: captured two-column/six-line layout, differing stride/crop, 80 original callbacks and 160 eye callbacks, earlier strips retained, sampled row colors/depth/scissor preserved\n";
 }
 // Captured cached background with padded328 stride and original319x239 scissor.
 {
  VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=4040704;gDP.depthImageAddress=0;
  gDP.otherMode._u64=0x200cff00000001ULL;overlay::gSharedPhase.Reset();gSharedLens.Reset();
  std::fill(projection,projection+16,0);projection[0]=.00624084473f;projection[5]=.00833129883f;projection[10]=-.000991821289f;projection[14]=-1.00099182f;projection[15]=1;
  for(auto&plane:gDirectProjection){plane={};plane[0]=plane[5]=plane[10]=plane[15]=1;}
  p.bind();p.setUniformValue("placementPattern",0);reset();gpu->glViewport(0,0,320,240);gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(0,1,319,239);
  const auto oldOriginals=originals,oldEyes=eyes;
  const rmgxr::two_d::UiTarget target{320,240,320,false,2,false,false};
  const rmgxr::shared_raster::ImageRange destination{4040704,4193663,320,239,false},producer{2182656,2339439,328,239,false};
  const float uv[]={0,0,328,0,0,6,328,6};
  for(unsigned row=0;row<40;++row){
   assert(rmgxr::shared_raster::SeparateColorCopyRow(target,destination,producer,true,0,row*6,328,(row+1)*6,{0,0,319,239},uv,{1640,2400,5}));
   overlay::gSharedPhase.Backdrop();p.setUniformValue("pixelRect",QVector4D(0,row*6,328,(row+1)*6));p.setUniformValue("sourceColor",QVector4D(1,(row+1)/40.f,0,1));
   DrawSharedBackdrop(p.programId(),draw,false,0,nullptr,true,false);
  }
  assert(originals==oldOriginals+40&&eyes==oldEyes+80);
  for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);
   for(int x:{8,64,120})for(int y:{8,44,84}){unsigned char pixel[4];gpu->glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
    const unsigned row=unsigned((1-(y+.5f)/kEyeHeight)*240)/6;
    assert(pixel[0]==255&&pixel[2]==0&&pixel[3]==255&&std::abs(int(pixel[1])-int(std::lround(255*(row+1)/40.f)))<=1);
   }
   float depth=0;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(std::abs(depth-.7f)<.0001f);
  }
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);assert(gpu->glGetError()==GL_NO_ERROR);overlay::gSharedPhase.Reset();
  std::cout<<"Padded cached rows GPU PASS: 40 captured328-wide rows, original319x239 scissor, both eyes/source once, retained colors and depth\n";
 }
 // Transparent late CPU raster pixels are an overlay, never a replacement.
 {
  QOpenGLShaderProgram delta;
  const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nout vec2 uv;void main(){uv=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);vec2 n=uv*2.-1.;n=(n-vec2(1,1.-640./240.))/vec2(2,-640./240.);gl_Position=vec4(n,0,1);}");
  const auto fs=rmgxr::DirectProjectionFragment("#version 330 core\nin vec2 uv;uniform sampler2D image;out vec4 fragColor;void main(){fragColor=texture(image,uv);}");
  assert(delta.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str())&&delta.addShaderFromSourceCode(QOpenGLShader::Fragment,fs.c_str())&&delta.link());delta.bind();
  std::vector<unsigned char>pixels(320*240*4,0);for(unsigned y=134;y<144;++y)for(unsigned x=148;x<168;++x){pixels[(y*320+x)*4]=248;pixels[(y*320+x)*4+3]=255;}
  GLuint tex=0;gpu->glGenTextures(1,&tex);gpu->glActiveTexture(GL_TEXTURE0);gpu->glBindTexture(GL_TEXTURE_2D,tex);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,320,240,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);delta.setUniformValue("image",0);
  VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=3887104;gDP.depthImageAddress=0;gDP.otherMode._u64=0x200cff0c184240ULL;overlay::gSharedPhase.Reset();overlay::gSharedPhase.nativeImageBackground=true;overlay::gSharedPhase.Backdrop();gSharedLens.Reset();
  assert(rmgxr::shared_raster::CpuRasterDeltaUpload(false,true,false,3887744,320,240,2,{4040704,4193663,320,239,false},240,4041344));
  assert(gDP.colorImage.address!=4040704&&rmgxr::shared_raster::CpuRasterDeltaCanvas(true,true,false,false,{320,240,320,false,2,false,false}));
  std::fill(projection,projection+16,0);for(auto&plane:gDirectProjection){plane={};plane[0]=plane[5]=plane[10]=plane[15]=1;}
  reset();clearPending=false;
  for(auto f:{fbo[0],fbo[1],fbo[2]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glClearColor(0,0,1,1);gpu->glClear(GL_COLOR_BUFFER_BIT);}
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,320,240);gpu->glDisable(GL_SCISSOR_TEST);gpu->glEnable(GL_BLEND);gpu->glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
  unsigned sourceCalls=0,eyeCalls=0;auto deltaDraw=[&]{GLint target=0;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);if(target==GLint(fbo[2]))++sourceCalls;else ++eyeCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);};
  DrawSharedBackdrop(delta.programId(),deltaDraw,false,0,nullptr,true,false);
  assert(sourceCalls==1&&eyeCalls==2);
  for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);unsigned char middle[4],outside[4];gpu->glReadPixels(int(158.f/320*kEyeWidth),int(139.f/240*kEyeHeight),1,1,GL_RGBA,GL_UNSIGNED_BYTE,middle);gpu->glReadPixels(20,20,1,1,GL_RGBA,GL_UNSIGNED_BYTE,outside);assert(middle[0]==248&&middle[2]==0&&outside[0]==0&&outside[2]==255);float depth=0;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(std::abs(depth-.7f)<.0001f);}
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glDisable(GL_BLEND);gpu->glDeleteTextures(1,&tex);p.bind();overlay::gSharedPhase.Reset();
  std::cout<<"CPU raster delta GPU PASS: transparent320x240 update preserves existing blue scene, red moving pixels in both eyes, depth unchanged, source once and eyes once\n";
 }
 // Captured filtered S2DEX splash with inherited unrelated camera, signed
 // near depth and authored inset bounds. Never clear or stretch surrounding art.
 {
  VI.width=640;VI.height=240;gDP.colorImage.width=640;gDP.colorImage.address=7774208;gDP.depthImageAddress=2373440;
  gDP.otherMode._u64=0x808cff005041c9ULL;gSP.textureTile[0]=&gDP.tiles[0];gDP.tiles[0].textureMode=TEXTUREMODE_BGIMAGE;
  const float inherited[]={1.60836792f,0,0,0,0,2.14450073f,0,0,0,0,-3,-1,0,0,808,3000};std::copy(inherited,inherited+16,projection);gSharedLens.Reset();
  SPVertex vertices[4]{};for(unsigned i=0;i<4;++i){vertices[i].x=(i&1)?448:192;vertices[i].y=(i&2)?203:67;vertices[i].z=-.999023438f;vertices[i].w=1;vertices[i].modify=MODIFY_ALL;}
  struct Image{SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;bool rmgxrScreenSpace=true,rmgxrScreenBackdrop=true;}image{vertices,4};
  assert(overlay::SharedImageBackground(image)&&!overlay::FullImageBackground(image));
  for(auto&plane:gDirectProjection){plane={};plane[0]=plane[5]=plane[10]=plane[15]=1;}
  p.bind();p.setUniformValue("placementPattern",0);p.setUniformValue("sourceZ",-.999023438f);p.setUniformValue("pixelRect",QVector4D(192,67,448,203));p.setUniformValue("sourceColor",QVector4D(0,0,1,.5f));
  reset();clearPending=false;
  for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glClearColor(1,0,0,1);gpu->glClear(GL_COLOR_BUFFER_BIT);}
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(0,0,640,240);gpu->glEnable(GL_BLEND);gpu->glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
  const auto oldOriginals=originals,oldEyes=eyes;DrawSharedBackdrop(p.programId(),draw,false,0,nullptr,true,false);
  assert(originals==oldOriginals+1&&eyes==oldEyes+2);
  for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);unsigned char inside[4],outside[4];gpu->glReadPixels(64,42,1,1,GL_RGBA,GL_UNSIGNED_BYTE,inside);gpu->glReadPixels(5,5,1,1,GL_RGBA,GL_UNSIGNED_BYTE,outside);
   assert(inside[0]>=126&&inside[0]<=129&&inside[2]>=126&&inside[2]<=129&&inside[3]==255);assert(outside[0]==255&&outside[2]==0&&outside[3]==255);
   float depth=0;gpu->glReadPixels(64,42,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(std::abs(depth-.7f)<.0001f);
  }
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);p.setUniformValue("sourceZ",0);gpu->glDisable(GL_BLEND);gDP.tiles[0].textureMode=TEXTUREMODE_NORMAL;VI.width=320;gDP.colorImage.width=320;
  std::cout<<"Filtered S2DEX splash GPU PASS: captured640x240 inset bounds and signed depth; both eyes once, source once, blended color, surrounding pixels/depth retained without clear or stretch\n";
 }
 // Selected CPU image upload uses live VI width/height, not stale RDP
 // color state. A valid old perspective camera must not warp a CPU menu.
 {
  VI.width=320;VI.height=240;VI.real_height=237;gDP.colorImage.width=400;gDP.colorImage.address=1280384;
  const rmgxr::shared_raster::ImageRange selected{1041024,1194623,320,240,false};
  assert(rmgxr::shared_raster::CpuDisplayUpload(true,true,1041024,1041024,320,237,selected,237));
  assert(rmgxr::two_d::SourceOnlyTarget(320,400));
  std::copy(sourceLens.begin(),sourceLens.end(),projection);gSharedLens.Observe(0,inverse);
  for(auto&plane:gDirectProjection){plane={};plane[0]=plane[5]=plane[10]=plane[15]=1;}
  p.bind();p.setUniformValue("placementPattern",0);p.setUniformValue("sourceZ",0);p.setUniformValue("pixelRect",QVector4D(0,0,320,237));p.setUniformValue("sourceColor",QVector4D(0,.7f,.2f,1));
  reset();clearPending=false;const auto oldOriginals=originals,oldEyes=eyes;
  DrawSharedBackdrop(p.programId(),draw,false,0,nullptr,true,true,false,true);
  assert(originals==oldOriginals+1&&eyes==oldEyes+2);
  for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);for(int x:{1,64,127})for(int y:{3,48,95}){unsigned char px[4];gpu->glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);assert(px[0]==0&&px[1]>=177&&px[1]<=180&&px[2]==51&&px[3]==255);}
   float depth=0;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(std::abs(depth-.7f)<.0001f);
  }
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gDP.colorImage.width=320;
  std::cout<<"Selected CPU presentation GPU PASS:320x237 VI image with stale400x300 color state and valid old P uses fixed plane, both eyes/source once, original crop/colors/depth retained\n";
 }
 // Early inset image strips with scaled homogeneous UI projection must stay
 // in the eyes behind world geometry, not become the independent HUD layer.
 {
  VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=1;gDP.depthImageAddress=2;
  gDP.otherMode._u64=0x808cff0c087009ULL;gDP.textureImage.width=236;
  const float scaled[]={.0124969482f,0,0,0,0,.0166625977f,0,0,0,0,-.00048828125f,0,0,0,-2,2};
  std::copy(scaled,scaled+16,projection);assert(!overlay::PixelUI());
  camera::Matrix inv{};assert(camera::InversePerspective(sourceLens.data(),inv));gSharedLens.Observe(0,inv);
  for(auto&eye:gNativeClipFromGameView)eye=sourceLens;
  p.bind();p.setUniformValue("sourceColor",QVector4D(.1,.6,.9,1));p.setUniformValue("placementPattern",0);
  reset();const auto first=outcomes.size();originals=eyes=0;
  for(float y=27;y<173;y+=8){const float bottom=std::min(y+8,173.f);
   const bool bg=overlay::SharedBackdrop(42,y,278,bottom,true,false,false);assert(bg);
   assert(!overlay::HudRect(42,y,278,bottom,true,bg,false));overlay::gSharedPhase.Backdrop();
   p.setUniformValue("pixelRect",QVector4D(42,y,278,bottom));
   rmgxr::inspector::ArmRoute(&outcomes,sink,20,unsigned(y));rmgxr::inspector::RouteScope scope;
   DrawSharedBackdrop(p.programId(),observedDraw,false,0);
  }
  assert(originals==19&&eyes==38&&outcomes.size()==first+19);
  for(unsigned i=first;i<outcomes.size();++i)assert(outcomes[i].calls[0]==1&&outcomes[i].calls[1]==1&&outcomes[i].calls[2]==1&&outcomes[i].calls[3]==0);
  QOpenGLShaderProgram world;
  assert(world.addShaderFromSourceCode(QOpenGLShader::Vertex,"#version 330 core\n void main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);gl_Position=vec4(q*.4-.2,0,1);}"));
  assert(world.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\n out vec4 c;void main(){c=vec4(0,1,0,1);}"));assert(world.link()&&world.bind());
  gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDisable(GL_CULL_FACE);
  for(auto target:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,target);gpu->glViewport(0,0,kEyeWidth,kEyeHeight);unsigned char px[4];
   gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);assert(px[2]>=228);
   gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);assert(px[1]==255&&px[2]==0);
  }
  std::cout<<"Inset image rows GPU PASS:19 early W2 strips source/left/right once, HUD zero; later world foreground visible in both eyes\n";
 }
 // Explicit microcode background expanded into44 ordinary RDP rows.
 {
  VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=3893504;gDP.depthImageAddress=1233408;
  gDP.otherMode._u64=0x80acff0f0a4001ULL;gDP.textureImage.width=160;
  gDP.scissor.ulx=gDP.scissor.uly=10;gDP.scissor.lrx=310;gDP.scissor.lry=230;
  const float captured[]{2.74713135f,0,0,0,0,3.74609375f,0,0,0,0,-1.01574707f,-1,0,0,1322.04578f,1500};std::copy(captured,captured+16,projection);
  camera::Matrix inv{};assert(camera::InversePerspective(sourceLens.data(),inv));gSharedLens.Observe(0,inv);for(auto&eye:gNativeClipFromGameView)eye=sourceLens;
  p.bind();p.setUniformValue("sourceColor",QVector4D(.1,.6,.9,1));p.setUniformValue("placementPattern",0);reset();originals=eyes=0;const auto first=outcomes.size();
  for(float y=10;y<230;y+=5){assert(overlay::SharedBackdrop(10,y,310,y+5,true,true,false));overlay::gSharedPhase.Backdrop();p.setUniformValue("pixelRect",QVector4D(10,y,310,y+5));
   rmgxr::inspector::ArmRoute(&outcomes,sink,22,unsigned(y));rmgxr::inspector::RouteScope scope;DrawSharedBackdrop(p.programId(),observedDraw,false,0,nullptr,false,false,true);
  }
  assert(originals==44&&eyes==88&&outcomes.size()==first+44);
  for(unsigned i=first;i<outcomes.size();++i)assert(outcomes[i].calls[0]==1&&outcomes[i].calls[1]==1&&outcomes[i].calls[2]==1&&outcomes[i].calls[3]==0);
  for(auto target:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,target);unsigned char rgba[4];gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,rgba);assert(rgba[2]>=228&&rgba[3]==255);}
  std::cout<<"Explicit background GPU PASS:44 captured row bounds, source/both eyes once and no HUD, centre retains source color\n";
 }
 // Normal cutscene lens: background and repeated coplanar world markers
 // must share the measured surface without any telephoto camera shift.
 {
  _putenv_s("RMG_XR_EXPERIMENTAL_SCENE_SURFACE","1");
  const camera::Matrix lens{2.06060791f,0,0,0,0,2.74746704f,0,0,0,0,-1.02018738f,-1,0,0,-161.616165f,0};
  camera::Matrix inv{};assert(camera::InversePerspective(lens.data(),inv));
  rmgxr::telephoto::ground.Reset();rmgxr::inspector::ViewPlaneEvidence floor;floor.valid=true;floor.normal={0,.6,.8};floor.distance=1200;floor.span=20;
  for(unsigned frame=0;frame<2;++frame){for(unsigned i=0;i<12;++i){floor.center={double(i)*100,0,-1500};rmgxr::telephoto::ground.Observe(inv,floor);}rmgxr::telephoto::ground.EndFrame();}
  gSharedLens.Observe(0,inv);rmgxr::telephoto::framing.Observe(inv,inv);
  VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=1;gDP.depthImageAddress=2;gDP.otherMode._u64=0x803cff00552248ULL;
  std::copy(lens.begin(),lens.end(),projection);
  for(unsigned eye=0;eye<2;++eye){gNativeClipFromGameView[eye]=lens;for(unsigned r=0;r<4;++r)gNativeClipFromGameView[eye][12+r]+=(eye?80.f:-80.f)*lens[r];}
  p.bind();p.setUniformValue("placementPattern",1);p.setUniformValue("pixelRect",QVector4D(0,0,320,240));reset();originals=eyes=0;
  {rmgxr::inspector::ArmRoute(&outcomes,sink,21,0);rmgxr::inspector::RouteScope scope;DrawSharedBackdrop(p.programId(),observedDraw,false,0,nullptr,false,false,true);}
  assert(originals==1&&eyes==2&&outcomes.back().calls[3]==0);
  for(unsigned eye=0;eye<2;++eye){
   const float worldX=-.5f*1500.f/lens[0];const float expected=(.5f+.5f*(lens[0]*worldX+gNativeClipFromGameView[eye][12])/1500.f)*kEyeWidth-.5f;
   gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[eye]);std::vector<unsigned char>scan(kEyeWidth*4);gpu->glReadPixels(0,48,kEyeWidth,1,GL_RGBA,GL_UNSIGNED_BYTE,scan.data());
   unsigned count=0;float sum=0;for(unsigned x=0;x<kEyeWidth;++x)if(scan[x*4+1]>250&&scan[x*4+2]<5){++count;sum+=x;}
   assert(count&&std::abs(sum/count-expected)<2);
  }
  _putenv_s("RMG_XR_EXPERIMENTAL_SCENE_SURFACE","");rmgxr::telephoto::ground.Reset();rmgxr::telephoto::framing.Reset();
  std::cout<<"Measured cutscene surface GPU PASS: captured normal lens, unchanged world camera, source/eyes once and HUD zero, artwork matches coplanar marker under opposite head translations; old rotational backdrop differs\n";
 }
 {
  p.bind();p.setUniformValue("placementPattern",0);
  std::copy(sourceLens.begin(),sourceLens.end(),projection);
  camera::Matrix base{};assert(camera::InversePerspective(sourceLens.data(),base));gSharedLens.Observe(0,base);
  gDP.otherMode.cycleType=G_CYC_COPY;
  unsigned holes=0;
  std::vector<float> angles{-60.f,-45.f,45.f,60.f};
  if(argc>1&&std::string(argv[1])=="--rotation-regression")
   angles.insert(angles.end(),{-55.f,-35.f,35.f,55.f});
  for(float degrees:angles){
   camera::Matrix rotation{};rotation[5]=rotation[15]=1;
   const float angle=degrees*3.14159265358979323846f/180.f;
   rotation[0]=rotation[10]=std::cos(angle);rotation[8]=std::sin(angle);rotation[2]=-std::sin(angle);
   for(unsigned eye=0;eye<2;++eye){auto lens=sourceLens;lens[0]=eye?1.05f:.8f;lens[5]=1.f;lens[8]=eye?-.15f:.15f;gNativeClipFromGameView[eye]=camera::Multiply(lens,rotation);}
   outcomes.clear();originals=eyes=0;
   p.setUniformValue("sourceColor",QVector4D(.1,.6,.9,1));reset();rows();
   assert(originals==120&&eyes==240&&outcomes.size()==120);
   for(const auto& outcome:outcomes)
    for(unsigned eye=0;eye<2;++eye)assert(outcome.cover[eye]==rmgxr::inspector::Cover::Extended);
   for(unsigned eye=0;eye<2;++eye){
    gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[eye]);std::vector<unsigned char>pixels(kEyeWidth*kEyeHeight*4);gpu->glReadPixels(0,0,kEyeWidth,kEyeHeight,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
    unsigned uncovered=0;for(unsigned i=0;i<pixels.size();i+=4)if(pixels[i+3]!=255||pixels[i+2]<228)++uncovered;
    holes+=uncovered;std::cout<<"rotation-regression yaw="<<degrees<<" eye="<<eye<<" uncovered="<<uncovered<<"/"<<kEyeWidth*kEyeHeight<<"\n";
   }
  }
  if(holes){std::cerr<<"FAIL: rotated backdrop loses full eye coverage\n";return 1;}
 }
}
