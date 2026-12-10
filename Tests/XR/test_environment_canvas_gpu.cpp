#include "RMGXRUniformLocations.h"
#include "RMGXRInspectorRoutes.h"
namespace inspector=rmgxr::inspector;
#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <cassert>
#include <iostream>
#include <vector>
#include <cstdio>
#include <fstream>
#include "gSP.h"
#include "VI.h"
#include "N64.h"
#include "RMGXRNativeSkyMath.h"
#include "RMGXRTiledPanorama.h"
#include "RMGXRPerfTiming.h"
#include "RMGXRProjectiveSky.h"
gSPInfo gSP{};gDPInfo gDP{};u8*RDRAM=nullptr;u8*HEADER=nullptr;u32 RDRAMSize=0;
namespace sky=rmgxr::sky;
QOpenGLExtraFunctions*gpu=nullptr;
unsigned canvasLocationQueries=0,canvasAllocations=0,canvasChecks=0;
GLint CountCanvasLocation(GLuint p,const char*n){if(std::string(n)=="canvas"||std::string(n)=="canvasDomain"||std::string(n)=="canvasLens"||std::string(n)=="rays"||std::string(n)=="edgeFill")++canvasLocationQueries;return gpu->glGetUniformLocation(p,n);}
void CountCanvasStorage(GLenum target,GLint level,GLint format,GLsizei width,GLsizei height,GLint border,GLenum pixelFormat,GLenum type,const void*data){++canvasAllocations;gpu->glTexImage2D(target,level,format,width,height,border,pixelFormat,type,data);}
GLenum CountCanvasCheck(GLenum target){++canvasChecks;return gpu->glCheckFramebufferStatus(target);}
bool failCanvasFboOnce=false;
void GenCanvasFbo(GLsizei n,GLuint*ids){if(failCanvasFboOnce){for(GLsizei i=0;i<n;++i)ids[i]=0;failCanvasFboOnce=false;}else gpu->glGenFramebuffers(n,ids);}
unsigned kEyeWidth=129,kEyeHeight=97,gRenderBank=0;
GLuint gHudFramebuffer=0;unsigned gHudWidth=0,gHudHeight=0;
bool gTargetsReady=true;
bool gNativeCamera=true,gExternalTargets=true,gSeenStereoGeometryThisFrame=false,gFrameHasDraws=false,available=true,clearPending=true;
uint64_t gDirectSerial=1,gDirectPairs=0,gDirectHudDraws=0;int ensures=0;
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
#include "RMGXRBackdropMath.h"
namespace overlay=rmgxr::overlay;namespace backdrop=rmgxr::backdrop;
#include "RMGXRDirectProjectionShader.h"

VIInfo VI;





namespace camera=rmgxr::camera;namespace camera_policy=rmgxr::camera_policy;namespace raster_mapping=rmgxr::raster_mapping;
void ResetStereoPass(GLint p);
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
#define glGetUniformLocation CountCanvasLocation
#define glIsEnabled gpu->glIsEnabled
#define glLinkProgram gpu->glLinkProgram
#define glPixelStorei gpu->glPixelStorei
#define glShaderSource gpu->glShaderSource
#define glTexImage2D CountCanvasStorage
#define glTexParameteri gpu->glTexParameteri
#define glUniform1i gpu->glUniform1i
#define glUniform2f gpu->glUniform2f
#define glUniform3fv gpu->glUniform3fv
#define glUniform4fv gpu->glUniform4fv
#define glUseProgram gpu->glUseProgram
#define glViewport gpu->glViewport
#include "NativeSkyState.inl"

#define glDeleteFramebuffers gpu->glDeleteFramebuffers
#define glGenFramebuffers GenCanvasFbo
#define glFramebufferTexture2D gpu->glFramebufferTexture2D
#define glCheckFramebufferStatus CountCanvasCheck
#define glGetFloatv gpu->glGetFloatv
#define glClearColor gpu->glClearColor
#define glClear gpu->glClear
#define glBlendFuncSeparate gpu->glBlendFuncSeparate
#define glBlendEquationSeparate gpu->glBlendEquationSeparate
std::array<float,4>gEnvironmentCanvasBounds{-3,3,-3.75f,3.75f};
bool gEnvironmentRasterCanvasDraw=false;
float gEnvironmentCanvasPhase=0;
std::array<float,2>gEnvironmentCanvasRoll{1,0};
std::array<float,2>gEnvironmentCanvasLens{};
#define glReadPixels gpu->glReadPixels
#define glReadBuffer gpu->glReadBuffer
#define glDepthFunc gpu->glDepthFunc
#define glCopyTexSubImage2D gpu->glCopyTexSubImage2D
#define glGenBuffers gpu->glGenBuffers
#define glDeleteBuffers gpu->glDeleteBuffers
#define glBufferData gpu->glBufferData
#define glEnableVertexAttribArray gpu->glEnableVertexAttribArray
#define glVertexAttribPointer gpu->glVertexAttribPointer
#include "fixtures/uniform_write_bridge.h"
void ResetStereoPass(GLint p){SetIntegerUniform(p,uniform_locations::Slot::DirectProjectionEnabled,0);SetIntegerUniform(p,uniform_locations::Slot::NativeCameraEnabled,0);SetIntegerUniform(p,uniform_locations::Slot::ScreenDepth,0);}
#include "NativeEnvironmentCanvas.inl"
#include "RMGXRSourceBand.h"
rmgxr::source_band::Band gSourceBand;bool gSourceBandDraw=false;
GLint UniformLocation(GLint p,uniform_locations::Slot slot){return uniform_locations::Local().Get(p,slot,[](unsigned id,const char*name){return glGetUniformLocation(id,name);});}
struct ModelCardState{SkyGlState state;};
#define glBlitFramebuffer gpu->glBlitFramebuffer
#include "NativeSourceBandCapture.inl"
uint64_t gSourceBandPainted=0;
#include "NativeSourceBandSky.inl"
#undef glBlitFramebuffer

rmgxr::projective_sky::Plane gProjectiveSkyPlane;
#include "NativeProjectiveSky.inl"
#undef glDepthFunc
#undef glCopyTexSubImage2D
#undef glGenBuffers
#undef glDeleteBuffers
#undef glBufferData
#undef glEnableVertexAttribArray
#undef glVertexAttribPointer
#include "NativeCapturePixels.inl"
#define glBlitFramebuffer gpu->glBlitFramebuffer
#include "NativeFrameImageBurst.inl"
#undef glBlitFramebuffer
#undef glReadPixels
#undef glReadBuffer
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
#undef glBlendFuncSeparate
#undef glBlendEquationSeparate

#include "RMGXRNativeHudShader.h"
#include "raster_material_fixture.h"
#include "RMGXRLineGeometry.h"
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat format;format.setVersion(3,3);format.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(format);surface.create();QOpenGLContext context;context.setFormat(format);assert(context.create()&&context.makeCurrent(&surface));gpu=context.extraFunctions();gpu->initializeOpenGLFunctions();_putenv_s("RMG_XR_DIRECT_EYES","1");
 QOpenGLShaderProgram program;const auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;out vec2 uv;void main(){gl_Position=aPosition;uv=aPosition.xy/vec2(12,15)+.5;}");assert(program.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(program.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nin vec2 uv;out vec4 fragColor;uniform int detail;void main(){if(detail==1&&(uv.x<.25||uv.x>.75||uv.y<.25||uv.y>.75))discard;fragColor=detail==2?(gl_FragCoord.y>=256.0?vec4(0,0,1,1):vec4(0,1,0,1)):detail==0?vec4(.8,.8,.8,.5):vec4(0,1,0,.5);}"));assert(program.link()&&program.bind());
 const float xy[6][2]={{-1,-1},{1,-1},{-1,1},{-1,1},{1,-1},{1,1}};float positions[24];for(unsigned i=0;i<6;++i){positions[i*4]=xy[i][0]*6;positions[i*4+1]=xy[i][1]*7.5;positions[i*4+2]=0; // Captured frame2763 explicitly clears source clip Z.
positions[i*4+3]=2;}
 GLuint vao,vbo;gpu->glGenVertexArrays(1,&vao);gpu->glBindVertexArray(vao);gpu->glGenBuffers(1,&vbo);gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(positions),positions,GL_STATIC_DRAW);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);gpu->glEnableVertexAttribArray(0);
 const auto target=[&]{GLuint f,t,d;gpu->glGenFramebuffers(1,&f);gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,f);gpu->glGenTextures(1,&t);gpu->glBindTexture(GL_TEXTURE_2D,t);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,129,97,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gpu->glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t,0);gpu->glGenRenderbuffers(1,&d);gpu->glBindRenderbuffer(GL_RENDERBUFFER,d);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,129,97);gpu->glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,d);assert(gpu->glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);return f;};
 const GLuint source=target();for(auto&f:gEyeFramebuffers[0])f=target();
 // Capture an early eight-pixel sky strip from the actual shader, despite
 // a later terrain-filled source framebuffer. No scene RGB may leak in.
 {QOpenGLShaderProgram strip;const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=vec4((aPosition.xy/320.-1.)*aPosition.w,0,aPosition.w);}");
 assert(strip.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(strip.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 c;uniform int uRMGXRHudPass;void main(){c=vec4(.1,.3,.9,uRMGXRHudPass==2?1:0);}"));assert(strip.link()&&strip.bind());
 VI.width=320;VI.height=240;gDP.colorImage.address=42;gSourceBand={};gSourceBand.serial=gDirectSerial;gSourceBand.color=42;gSourceBand.valid=true;gSourceBand.width=320;gSourceBand.height=240;gSourceBand.bounds={8,8,311,16};gSourceBandDraw=true;
 const float quad[]{8,8,0,1,311,8,0,1,8,16,0,1,8,16,0,1,311,8,0,1,311,16,0,1};gpu->glBindVertexArray(vao);gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(quad),quad,GL_STREAM_DRAW);gpu->glBindFramebuffer(GL_FRAMEBUFFER,source);gpu->glViewport(0,0,129,97);gpu->glClearColor(0,1,0,1);gpu->glClear(GL_COLOR_BUFFER_BIT);gpu->glScissor(0,0,1,1);gpu->glEnable(GL_SCISSOR_TEST);
 CaptureSourceBand([&]{gpu->glDrawArrays(GL_TRIANGLES,0,6);},false);assert(gBandCaptured==gDirectSerial);gpu->glDisable(GL_SCISSOR_TEST);assert(CopyCapturedSourceBand(gEyeFramebuffers[0][0],129));gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,gEyeFramebuffers[0][0]);unsigned char pixel[4]{};gpu->glReadPixels(64,64,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]>=24&&pixel[0]<=27&&pixel[1]>=75&&pixel[1]<=78&&pixel[2]>=228&&pixel[2]<=231&&pixel[3]==255);// Exact split sky footprint from the new capture; preserve every seam.
 ++gDirectSerial;gSourceBand.serial=gDirectSerial;gSourceBand.bounds={8,80,311,144};
 for(auto bounds:{std::array<float,4>{128,80,256,144},std::array<float,4>{8,80,128,144},std::array<float,4>{256,80,311,144}}){const float l=bounds[0],t=bounds[1],r=bounds[2],b=bounds[3];const float tile[]{l,t,0,1,r,t,0,1,l,b,0,1,l,b,0,1,r,t,0,1,r,b,0,1};gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(tile),tile,GL_STREAM_DRAW);CaptureSourceBand([&]{gpu->glDrawArrays(GL_TRIANGLES,0,6);},false);}
 assert(CopyCapturedSourceBand(gEyeFramebuffers[0][0],129));gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,gEyeFramebuffers[0][0]);for(int x:{2,48,64,104,125}){gpu->glReadPixels(x,64,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]>=24&&pixel[0]<=27&&pixel[1]>=75&&pixel[1]<=78&&pixel[2]>=228&&pixel[2]<=231&&pixel[3]==255);}
 // Exercise the actual publication and retained material across a long
 // no-sky interval, rather than merely toggling a mocked eligibility flag.
 camera::Matrix bandLens{};bandLens[0]=bandLens[5]=2;bandLens[10]=-1.002f;bandLens[11]=-1;bandLens[14]=-.2f;std::copy(bandLens.begin(),bandLens.end(),&gSP.matrix.projection[0][0]);std::fill_n(&gSP.matrix.modelView[0][0][0],16,0.f);for(unsigned i:{0,5,10,15})(&gSP.matrix.modelView[0][0][0])[i]=1;
 for(auto&eye:gNativeClipFromGameView)eye=bandLens;gSourceBand={};for(auto bounds:{std::array<float,4>{128,80,256,144},std::array<float,4>{8,80,128,144},std::array<float,4>{256,80,311,144}})gSourceBand.Observe(gDirectSerial,42,320,240,bounds,bandLens.data());PublishSourceBandSky();assert(gRetainedMixedSky.valid&&gRetainedMixedSky.painted&&gRetainedMixedSky.edgeFill==3);
 camera::Matrix inverseBand;assert(camera_policy::Inverse(bandLens.data(),inverseBand));
 for(unsigned frame=0;frame<901;++frame){EndRetainedMixedFrame(true,true);assert(gRetainedMixedSky.valid);if(frame%300==0){for(auto eye:gEyeFramebuffers[0]){gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,eye);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT);}RenderRetainedMixedSky(inverseBand);assert(gRetainedMixedSky.painted);for(auto eye:gEyeFramebuffers[0]){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,eye);gpu->glReadPixels(64,64,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[2]>=228&&pixel[3]==255);}}}
 EndRetainedMixedFrame(true,false);assert(!gRetainedMixedSky.valid);DestroyEnvironmentCanvas();gSourceBandPainted=0;
 DestroySourceBandCapture();gSourceBandDraw=false;gDirectSerial=1;canvasAllocations=canvasChecks=canvasLocationQueries=0;
 gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(positions),positions,GL_STREAM_DRAW);program.bind();gpu->glBindFramebuffer(GL_FRAMEBUFFER,source);std::cout<<"Early source sky GPU PASS: eight-pixel original shader strip independent of later green terrain and source scissor; opaque RGB retained\n";
 }

 const auto clear=[&](GLuint f){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glDisable(GL_SCISSOR_TEST);gpu->glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(.1f,.2f,.3f,1);gpu->glClearDepthf(.35f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);};
 const auto read=[&](GLuint f){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);std::vector<unsigned char>pixels(129*97*4);gpu->glReadPixels(0,0,129,97,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());float depth;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(std::abs(depth-.35f)<.0001f);return pixels;};
 {
 // Export actual pixels, preserving BOTH framebuffer read-buffer state and
 // hostile pack/PBO state. Top-down rows and alpha are independently checked.
 clear(source);gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(0,49,129,48);gpu->glClearColor(1,0,0,.4f);gpu->glClear(GL_COLOR_BUFFER_BIT);gpu->glDisable(GL_SCISSOR_TEST);
 GLuint pack;gpu->glGenBuffers(1,&pack);gpu->glBindBuffer(GL_PIXEL_PACK_BUFFER,pack);gpu->glBufferData(GL_PIXEL_PACK_BUFFER,256,nullptr,GL_STREAM_READ);
 gpu->glPixelStorei(GL_PACK_ALIGNMENT,8);gpu->glPixelStorei(GL_PACK_ROW_LENGTH,7);gpu->glPixelStorei(GL_PACK_SKIP_ROWS,2);gpu->glPixelStorei(GL_PACK_SKIP_PIXELS,3);
 gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,source);gpu->glReadBuffer(GL_NONE);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,gEyeFramebuffers[0][0]);
 const std::string prefix="Tests/XR/results/comparison-pixel-fixture";
 assert(DumpComparisonTarget(prefix,source,129,97));assert(!DumpComparisonTarget(prefix,source,8193,97));
 GLint saved=0;gpu->glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&saved);assert(GLuint(saved)==gEyeFramebuffers[0][0]);gpu->glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&saved);assert(GLuint(saved)==pack);
 gpu->glGetIntegerv(GL_PACK_ALIGNMENT,&saved);assert(saved==8);gpu->glGetIntegerv(GL_PACK_ROW_LENGTH,&saved);assert(saved==7);gpu->glGetIntegerv(GL_PACK_SKIP_ROWS,&saved);assert(saved==2);gpu->glGetIntegerv(GL_PACK_SKIP_PIXELS,&saved);assert(saved==3);
 gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,source);gpu->glGetIntegerv(GL_READ_BUFFER,&saved);assert(saved==GL_NONE);gpu->glReadBuffer(GL_COLOR_ATTACHMENT0);
 gpu->glBindBuffer(GL_PIXEL_PACK_BUFFER,0);gpu->glDeleteBuffers(1,&pack);gpu->glPixelStorei(GL_PACK_ALIGNMENT,4);gpu->glPixelStorei(GL_PACK_ROW_LENGTH,0);gpu->glPixelStorei(GL_PACK_SKIP_ROWS,0);gpu->glPixelStorei(GL_PACK_SKIP_PIXELS,0);
 {std::ifstream file(prefix+".ppm",std::ios::binary);std::string head(14,' ');file.read(head.data(),14);assert(head=="P6\n129 97\n255\n");unsigned char rgb[3]{};file.read(reinterpret_cast<char*>(rgb),3);assert(rgb[0]==255&&rgb[1]==0&&rgb[2]==0);}
 {std::ifstream file(prefix+"-alpha.pgm",std::ios::binary);std::string head(14,' ');file.read(head.data(),14);assert(head=="P5\n129 97\n255\n");unsigned char a=0;file.read(reinterpret_cast<char*>(&a),1);assert(a==102);}
 std::cout<<"Frame comparison GPU PASS: actual top-down RGB/alpha files, bounded dimensions, framebuffer/per-target read buffer/PBO/pack state restored\n";
 }
 clear(source);const auto desktop=read(source);camera::Matrix projection{};projection[0]=projection[5]=1;projection[10]=-1.002f;projection[11]=-1;projection[14]=-.2f;std::copy(projection.begin(),projection.end(),&gSP.matrix.projection[0][0]);
 unsigned captures=0,orientations=0;auto draw=[&]{++captures;gpu->glDrawArrays(GL_TRIANGLES,0,6);};
 for(float yaw:{-3.14159265f,-2.35619449f,-1.57079633f,-.78539816f,0.f,.78539816f,1.57079633f,2.35619449f,3.14159265f})for(float pitch:{-1.57079633f,-.78539816f,0.f,.78539816f,1.57079633f}){
  camera::Matrix y{},x{};y[0]=y[10]=std::cos(yaw);y[2]=-std::sin(yaw);y[8]=std::sin(yaw);y[5]=y[15]=1;x[0]=x[15]=1;x[5]=x[10]=std::cos(pitch);x[6]=std::sin(pitch);x[9]=-std::sin(pitch);auto view=camera::Multiply(y,x);
  for(unsigned eye=0;eye<2;++eye){auto moved=view;moved[12]=eye?.4f:-.4f;moved[13]=.2f;moved[14]=.3f;gNativeClipFromGameView[eye]=camera::Multiply(projection,moved);clear(gEyeFramebuffers[0][eye]);}
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,source);gpu->glViewport(2,3,120,90);program.bind();gpu->glBindVertexArray(vao);gpu->glUniform1i(program.uniformLocation("detail"),0);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);gpu->glDisable(GL_BLEND);gpu->glEnable(GL_CULL_FACE);gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(2,3,120,90);gpu->glBlendEquationSeparate(GL_FUNC_ADD,GL_FUNC_ADD);gpu->glBlendFuncSeparate(GL_ONE,GL_ZERO,GL_ZERO,GL_ONE);
  // A saved/manual class must not be repainted through the automatic canvas,
  // whose ray-only projection bypasses that class's native world transform.
  for(unsigned mode:{8U,9U,10U}){
   const auto sourceBefore=read(source),leftBefore=read(gEyeFramebuffers[0][0]),rightBefore=read(gEyeFramebuffers[0][1]);
   gpu->glBindFramebuffer(GL_FRAMEBUFFER,source);program.bind();const unsigned beforeManual=captures;
   rmgxr::hunter_profile::Rule rule;rule.mode=mode;rule.scale=.0625f;rule.distance=2;rmgxr::manual_draw::Arm(rule);
   {rmgxr::manual_draw::Scope chosen;assert(!DrawEnvironmentCanvas(program.programId(),draw));}
   assert(captures==beforeManual&&read(source)==sourceBefore&&read(gEyeFramebuffers[0][0])==leftBefore&&read(gEyeFramebuffers[0][1])==rightBefore);
   gpu->glBindFramebuffer(GL_FRAMEBUFFER,source);program.bind();
  }
  const unsigned before=captures;assert(DrawEnvironmentCanvas(program.programId(),draw));assert(captures==before+1);GLint f,active,viewport[4],eq;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);assert(GLuint(f)==source);gpu->glGetIntegerv(GL_CURRENT_PROGRAM,&active);assert(GLuint(active)==program.programId());gpu->glGetIntegerv(GL_VIEWPORT,viewport);assert(viewport[0]==2&&viewport[1]==3&&viewport[2]==120&&viewport[3]==90);gpu->glGetIntegerv(GL_BLEND_EQUATION_RGB,&eq);assert(eq==GL_FUNC_ADD);assert(gpu->glIsEnabled(GL_CULL_FACE)&&gpu->glIsEnabled(GL_DEPTH_TEST)&&gpu->glIsEnabled(GL_SCISSOR_TEST)&&!gpu->glIsEnabled(GL_BLEND));
  std::vector<unsigned char>left;for(unsigned eye=0;eye<2;++eye){auto pixels=read(gEyeFramebuffers[0][eye]);for(unsigned i=0;i<pixels.size();i+=4){assert(std::abs(int(pixels[i])-115)<=2);assert(std::abs(int(pixels[i+1])-128)<=2);assert(pixels[i+3]==255);}if(eye==0)left=pixels;else assert(pixels==left);}assert(read(source)==desktop);
  // Actual captured artwork is sky above / green ground below. A cube repeats
  // the ground onto ceiling faces; the cylindrical mapping must never do so.
  for(auto target:gEyeFramebuffers[0])clear(target);gpu->glBindFramebuffer(GL_FRAMEBUFFER,source);program.bind();gpu->glBindVertexArray(vao);gpu->glUniform1i(program.uniformLocation("detail"),2);assert(DrawEnvironmentCanvas(program.programId(),draw));
  sky::RayMatrix oracle;assert(sky::Unproject(gNativeClipFromGameView[0],oracle));auto colors=read(gEyeFramebuffers[0][0]);unsigned checked=0;
  for(unsigned py=0;py<97;++py)for(unsigned px=0;px<129;++px){const float nx=(px+.5f)*2/129-1,ny=(py+.5f)*2/97-1;float ray[3]{};for(unsigned r=0;r<3;++r)ray[r]=oracle[r]*nx+oracle[4+r]*ny+oracle[8+r];if(std::abs(ray[1])<.02f*std::sqrt(ray[0]*ray[0]+ray[2]*ray[2]))continue;const unsigned i=(py*129+px)*4;assert(colors[i]<3);if(ray[1]>0){assert(colors[i+2]>252&&colors[i+1]<3);}else{assert(colors[i+1]>252&&colors[i+2]<3);}++checked;}assert(checked>11000);
  assert(read(source)==desktop);++orientations;
 }
 // A fresh partial detail draw must preserve background outside its coverage,
 // rather than compositing the old scratch background again.
 for(auto target:gEyeFramebuffers[0])clear(target);gpu->glBindFramebuffer(GL_FRAMEBUFFER,source);program.bind();gpu->glBindVertexArray(vao);gpu->glUniform1i(program.uniformLocation("detail"),0);assert(DrawEnvironmentCanvas(program.programId(),draw));
 gpu->glUniform1i(program.uniformLocation("detail"),1);assert(DrawEnvironmentCanvas(program.programId(),draw));auto detail=read(gEyeFramebuffers[0][0]);bool unchanged=false,green=false;for(unsigned i=0;i<detail.size();i+=4){unchanged|=std::abs(int(detail[i])-115)<=2;green|=detail[i+1]>180&&detail[i]<70;}assert(unchanged&&green);assert(read(source)==desktop);
 const unsigned beforeRejected=captures;gpu->glBindFramebuffer(GL_FRAMEBUFFER,source);program.bind();gpu->glBlendEquationSeparate(GL_FUNC_REVERSE_SUBTRACT,GL_FUNC_ADD);assert(!DrawEnvironmentCanvas(program.programId(),draw));assert(captures==beforeRejected);GLint restored;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&restored);assert(GLuint(restored)==source);gpu->glBlendEquationSeparate(GL_FUNC_ADD,GL_FUNC_ADD);
 // Pixel evidence is opt-in AND Inspector-triggered, with pack/read state
 // restored and a two-draw export cap. It cannot become a normal-frame readback.
 _putenv_s("RMG_XR_CANVAS_DIAGNOSTICS","Tests/XR/results");
 for(unsigned sample=1;sample<=3;++sample)for(const char*tag:{"source-canvas","left-eye"})for(const char*ext:{".ppm","-alpha.pgm"}){const auto name="Tests/XR/results/canvas-1-"+std::to_string(sample)+"-"+tag+ext;std::remove(name.c_str());}
 GLuint pack;gpu->glGenBuffers(1,&pack);gpu->glBindBuffer(GL_PIXEL_PACK_BUFFER,pack);gpu->glBufferData(GL_PIXEL_PACK_BUFFER,64,nullptr,GL_STREAM_READ);gpu->glPixelStorei(GL_PACK_ALIGNMENT,8);gpu->glPixelStorei(GL_PACK_ROW_LENGTH,31);gpu->glPixelStorei(GL_PACK_SKIP_ROWS,2);gpu->glPixelStorei(GL_PACK_SKIP_PIXELS,3);
 rmgxr::inspector::ArmRoute(nullptr,+[](void*,const rmgxr::inspector::RouteOutcome&){},123,1);
 {rmgxr::inspector::RouteScope scope;for(unsigned n=0;n<3;++n)assert(DrawEnvironmentCanvas(program.programId(),draw));}
 GLint packState;gpu->glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&packState);assert(GLuint(packState)==pack);gpu->glGetIntegerv(GL_PACK_ALIGNMENT,&packState);assert(packState==8);gpu->glGetIntegerv(GL_PACK_ROW_LENGTH,&packState);assert(packState==31);gpu->glGetIntegerv(GL_PACK_SKIP_ROWS,&packState);assert(packState==2);gpu->glGetIntegerv(GL_PACK_SKIP_PIXELS,&packState);assert(packState==3);
 for(unsigned sample=1;sample<=2;++sample){std::ifstream pixels("Tests/XR/results/canvas-1-"+std::to_string(sample)+"-source-canvas.ppm",std::ios::binary);std::string magic;unsigned w,h,maximum;pixels>>magic>>w>>h>>maximum;assert(magic=="P6"&&w==512&&h==512&&maximum==255);pixels.get();unsigned char rgb[3];pixels.read(reinterpret_cast<char*>(rgb),3);assert(rgb[0]==0&&rgb[1]==0&&rgb[2]==0);pixels.seekg(0,std::ios::end);assert(pixels.tellg()>std::streamoff(512*512*3));}
 assert(!std::ifstream("Tests/XR/results/canvas-1-3-source-canvas.ppm").good());
 gpu->glBindBuffer(GL_PIXEL_PACK_BUFFER,0);gpu->glDeleteBuffers(1,&pack);gpu->glPixelStorei(GL_PACK_ALIGNMENT,4);gpu->glPixelStorei(GL_PACK_ROW_LENGTH,0);gpu->glPixelStorei(GL_PACK_SKIP_ROWS,0);gpu->glPixelStorei(GL_PACK_SKIP_PIXELS,0);_putenv_s("RMG_XR_CANVAS_DIAGNOSTICS","");
 std::cout<<"Canvas pixel evidence GPU PASS:actual RGBA exports, capture-only opt-in, two-draw cap, exact pack-buffer/row/skip restoration\n";
 // Captured translated far canvas: same image repeats one exact source period.
 QOpenGLShaderProgram panels;const auto panelVertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;out vec2 uv;void main(){gl_Position=aPosition;uv=vec2((gl_VertexID==1||gl_VertexID==4||gl_VertexID==5)?1:0,(gl_VertexID==2||gl_VertexID==3||gl_VertexID==5)?1:0);}");assert(panels.addShaderFromSourceCode(QOpenGLShader::Vertex,panelVertex.c_str()));assert(panels.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nin vec2 uv;out vec4 c;void main(){c=vec4(uv.x<.5?1:0,uv.y<.5?.3:.8,uv.x<.5?0:1,1);}"));assert(panels.link()&&panels.bind());
 const camera::Matrix panelLens{1.81065369f,0,0,0,0,2.41419983f,0,0,0,0,-1.0015564f,-1,0,0,-20.015625f,0};std::copy(panelLens.begin(),panelLens.end(),&gSP.matrix.projection[0][0]);const float period=(6590.77832f+6590.78027f)/6000;unsigned panelViews=0;
 for(float lift:{0.f,1.3521248f,-2.8204918f})for(float bank:{0.f,.1822045f,-.1822045f,-1.57079633f,1.57079633f,3.14159265f})for(float yaw:{-3.14159265f,-1.57079633f,0.f,1.57079633f,3.14159265f})for(float pitch:{-1.4f,-.7f,0.f,.7f,1.4f})for(float scroll:{-1.f,-.50584f,-.500385f,0.f,.25f,1.f}){
  if(lift!=0&&((bank!=0&&bank!=.1822045f)||(scroll!=-.50584f&&scroll!=.25f)))continue;
  if(bank!=0&&(std::abs(pitch)==.7f||(scroll!=-.50584f&&scroll!=.25f)))continue;
  gEnvironmentCanvasRoll={std::cos(bank),std::sin(bank)};
  camera::Matrix y{},x{};y[0]=y[10]=std::cos(yaw);y[2]=-std::sin(yaw);y[8]=std::sin(yaw);y[5]=y[15]=1;x[0]=x[15]=1;x[5]=x[10]=std::cos(pitch);x[6]=std::sin(pitch);x[9]=-std::sin(pitch);const auto view=camera::Multiply(y,x);
  for(unsigned eye=0;eye<2;++eye){auto moved=view;moved[12]=eye?.4f:-.4f;moved[13]=.2f;moved[14]=.3f;gNativeClipFromGameView[eye]=camera::Multiply(panelLens,moved);}
  std::vector<unsigned char>first;
  for(float copy:{scroll,scroll+1}){
   const float verticalScroll=lift+(scroll<-.5f?-.472542f:scroll<0?-.444319f:0.f);
   gEnvironmentCanvasBounds={-6590.78027f/6000+copy*period,6590.77832f/6000+copy*period,-4077.05005f/6000+verticalScroll,16878.2031f/6000+verticalScroll};const auto domain=gEnvironmentCanvasBounds;gEnvironmentCanvasPhase=-(domain[0]+domain[1])/(2*period);
   for(unsigned i=0;i<6;++i){const float x=(xy[i][0]<0?domain[0]:domain[1])*6000,y=(xy[i][1]<0?domain[2]:domain[3])*6000;positions[i*4]=std::cos(bank)*x-std::sin(bank)*panelLens[0]/panelLens[5]*y;positions[i*4+1]=std::sin(bank)*panelLens[5]/panelLens[0]*x+std::cos(bank)*y;positions[i*4+2]=5989.32275f;positions[i*4+3]=6000;}gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferSubData(GL_ARRAY_BUFFER,0,sizeof(positions),positions);
   for(auto f:gEyeFramebuffers[0])clear(f);gpu->glBindFramebuffer(GL_FRAMEBUFFER,source);gpu->glViewport(2,3,120,90);panels.bind();gpu->glBindVertexArray(vao);const unsigned before=captures;assert(DrawEnvironmentCanvas(panels.programId(),draw)&&captures==before+1);auto image=read(gEyeFramebuffers[0][0]);assert(read(gEyeFramebuffers[0][1])==image);assert(read(source)==desktop);
   for(unsigned i=0;i<image.size();i+=4)assert(image[i]+image[i+2]>=252&&image[i+3]==255);
   if(first.empty())first=image;else for(unsigned i=0;i<image.size();++i)assert(std::abs(int(image[i])-int(first[i]))<=2);
   // Independent ray/phase oracle: exclude only checker filter boundaries.
   sky::RayMatrix ray;assert(sky::Unproject(gNativeClipFromGameView[0],ray));const float repeats=std::clamp(std::floor(3.14159265359f/std::atan(period*.5f/panelLens[0])+.5f),1.f,64.f);unsigned checked=0;
   for(unsigned py=0;py<97;++py)for(unsigned px=0;px<129;++px){float d[3]{};const float nx=(px+.5f)*2/129-1,ny=(py+.5f)*2/97-1;for(unsigned r=0;r<3;++r)d[r]=ray[r]*nx+ray[4+r]*ny+ray[8+r];const float dx=std::cos(bank)*d[0]+std::sin(bank)*d[1],dy=-std::sin(bank)*d[0]+std::cos(bank)*d[1];d[0]=dx;d[1]=dy;const float horizontal=std::sqrt(d[0]*d[0]+d[2]*d[2]);const float angle=horizontal>.000001f?std::atan2(d[0],-d[2]):0;float u=angle*repeats/6.28318530718f+.5f+gEnvironmentCanvasPhase;u-=std::floor(u);const float v=std::clamp((panelLens[5]*d[1]/std::max(horizontal,.000001f)-domain[2])/(domain[3]-domain[2]),0.f,1.f);if(std::abs(u-.5f)<.02f||u<.02f||u>.98f||std::abs(v-.5f)<.02f)continue;const auto at=(py*129+px)*4;assert(u<.5f?image[at]>252:image[at+2]>252);assert(std::abs(int(image[at+1])-(v<.5f?77:204))<=2);++checked;}assert(checked>8000);
  }++panelViews;
 }
 assert(panelViews==460);gEnvironmentCanvasPhase=0;gEnvironmentCanvasRoll={1,0};std::cout<<"Translated panel canvas GPU PASS:460 yaw/pitch/scroll/bank/lift views including captured roll and above/below-axis canvases, +/-90 and180 degrees; identical periodic copies/no holes in both eyes, independent ray-phase-color oracle, head/IPD ignored, depth/source preserved\n";
 // Screen-edited raster with varying W: exercise the original-output path,
 // not nativeClip*rawPosition, which cannot form XY*W with one matrix.
 QOpenGLShaderProgram screen;auto screenVertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;out vec2 uv;void main(){gl_Position=vec4((aPosition.xy/320.0-1.0)*aPosition.w,aPosition.z*aPosition.w,aPosition.w);uv=vec2(aPosition.x/320.0,(89.1628265-aPosition.y)/79.1628265);}");
 assert(screen.addShaderFromSourceCode(QOpenGLShader::Vertex,screenVertex.c_str()));assert(screen.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nin vec2 uv;out vec4 color;void main(){color=vec4(.2+.6*uv.x,.3+.5*uv.y,.8,1);}"));assert(screen.link());
 gSP.viewport.vscale[0]=160;gSP.viewport.vscale[1]=110;gSP.viewport.vtrans[0]=160;gSP.viewport.vtrans[1]=120;
 gEnvironmentRasterCanvasDraw=true;gEnvironmentCanvasBounds={-1,319.75f/160-1,(120-89.1628265f)/110,1};gEnvironmentCanvasPhase=0;gEnvironmentCanvasRoll={1,0};
 std::copy(panelLens.begin(),panelLens.end(),&gSP.matrix.projection[0][0]);
 for(unsigned i=0;i<6;++i){positions[i*4]=xy[i][0]<0?0:319.75f;positions[i*4+1]=xy[i][1]<0?89.1628265f:10;positions[i*4+2]=0;positions[i*4+3]=i%2?73.4491501f:4.00006151f;}
 gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferSubData(GL_ARRAY_BUFFER,0,sizeof(positions),positions);unsigned screenViews=0;
 for(float yaw:{-3.14159265f,-1.57079633f,0.f,1.57079633f,3.14159265f})for(float pitch:{-1.57079633f,0.f,1.57079633f}){
  camera::Matrix y{},x{};y[0]=y[10]=std::cos(yaw);y[2]=-std::sin(yaw);y[8]=std::sin(yaw);y[5]=y[15]=1;x[0]=x[15]=1;x[5]=x[10]=std::cos(pitch);x[6]=std::sin(pitch);x[9]=-std::sin(pitch);auto view=camera::Multiply(y,x);
  for(unsigned eye=0;eye<2;++eye){auto moved=view;moved[12]=eye?.4f:-.4f;moved[13]=.2f;moved[14]=.3f;gNativeClipFromGameView[eye]=camera::Multiply(panelLens,moved);clear(gEyeFramebuffers[0][eye]);}
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,source);screen.bind();gpu->glBindVertexArray(vao);const auto before=captures;assert(DrawEnvironmentCanvas(screen.programId(),draw)&&captures==before+1);const auto image=read(gEyeFramebuffers[0][0]);assert(image==read(gEyeFramebuffers[0][1]));assert(read(source)==desktop);
  for(unsigned i=0;i<image.size();i+=4){assert(image[i+2]>190);assert(image[i+3]==255);}
  if(screenViews==0){
   gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,gEnvironmentCanvasFramebuffer);
   for(unsigned qx:{128U,384U})for(unsigned qy:{128U,384U}){
    const float px=(qx+.5f)/gEnvironmentCanvasSize,py=(qy+.5f)/gEnvironmentCanvasSize;float u=0,v=0;bool found=false;
    for(unsigned t=0;t<6&&!found;t+=3){const auto edge=[](float ax,float ay,float bx,float by,float x,float y){return (bx-ax)*(y-ay)-(by-ay)*(x-ax);};
     float tx[3],ty[3];for(unsigned j=0;j<3;++j){tx[j]=(xy[t+j][0]+1)*.5f;ty[j]=(xy[t+j][1]+1)*.5f;}
     const float area=edge(tx[0],ty[0],tx[1],ty[1],tx[2],ty[2]);const float bary[]{edge(tx[1],ty[1],tx[2],ty[2],px,py)/area,edge(tx[2],ty[2],tx[0],ty[0],px,py)/area,edge(tx[0],ty[0],tx[1],ty[1],px,py)/area};
     if(bary[0]<0||bary[1]<0||bary[2]<0)continue;float weight=0;
     for(unsigned j=0;j<3;++j){const auto i=t+j;const float w=bary[j]/positions[i*4+3];weight+=w;u+=w*positions[i*4]/320;v+=w*(89.1628265f-positions[i*4+1])/79.1628265f;}u/=weight;v/=weight;found=true;
    }
    assert(found);unsigned char pixel[4]{};gpu->glReadPixels(qx,qy,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(std::abs(int(pixel[0])-int(std::lround((.2f+.6f*u)*255)))<=2);assert(std::abs(int(pixel[1])-int(std::lround((.3f+.5f*v)*255)))<=2);
   }
  }++screenViews;
 }assert(screenViews==15);gEnvironmentRasterCanvasDraw=false;
 std::cout<<"Raster sky GPU PASS:15 yaw/pitch views, varying reciprocal W preserved through original shader, both eyes covered, head/IPD/depth/source invariant\n";
 // Full-raster scrolling procedural texrect: live source shader fills both
 // eyes beyond the source window, without IPD parallax or changing desktop.
 {
  QOpenGLShaderProgram wrapped;const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;out vec2 uv;uniform vec2 scroll;void main(){gl_Position=vec4(aPosition.xy/320.-1.,0,1);uv=aPosition.xy*.25+scroll;}");
  assert(wrapped.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(wrapped.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nin vec2 uv;out vec4 c;void main(){c=vec4(.2+.15*cos(uv.x*6.2831853/32.),.7+.1*sin(uv.y*6.2831853/32.),.8,1);}"));assert(wrapped.link());
  const camera::Matrix sourceLens{1.46168518f,0,0,0,0,1.94891357f,0,0,0,0,-1.00784302f,-1,0,0,-64.2509766f,0};std::copy(sourceLens.begin(),sourceLens.end(),&gSP.matrix.projection[0][0]);
  gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=200;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=150;
  gEnvironmentRasterCanvasDraw=true;gEnvironmentCanvasBounds={-1,1,-1,1};gEnvironmentCanvasRoll={1,0};gEnvironmentCanvasPhase=0;gEnvironmentCanvasLens={};
  float saved[24];std::copy(positions,positions+24,saved);for(unsigned i=0;i<6;++i){positions[i*4]=xy[i][0]<0?0:400;positions[i*4+1]=xy[i][1]<0?300:0;positions[i*4+2]=0;positions[i*4+3]=1;}gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferSubData(GL_ARRAY_BUFFER,0,sizeof(positions),positions);
  unsigned views=0;for(float yaw:{-3.14159265f,-1.57079633f,0.f,1.57079633f,3.14159265f})for(float pitch:{-1.4f,0.f,1.4f}){
   camera::Matrix y{},x{};y[0]=y[10]=std::cos(yaw);y[2]=-std::sin(yaw);y[8]=std::sin(yaw);y[5]=y[15]=1;x[0]=x[15]=1;x[5]=x[10]=std::cos(pitch);x[6]=std::sin(pitch);x[9]=-std::sin(pitch);const auto view=camera::Multiply(y,x);
   for(unsigned eye=0;eye<2;++eye){auto moved=view;moved[12]=eye?10:-10;moved[13]=7;gNativeClipFromGameView[eye]=camera::Multiply(sourceLens,moved);}
   std::vector<unsigned char>previous;
   for(float phase:{0.f,8.f}){
    for(auto f:gEyeFramebuffers[0])clear(f);gpu->glBindFramebuffer(GL_FRAMEBUFFER,source);wrapped.bind();gpu->glUniform2f(wrapped.uniformLocation("scroll"),833.6875f+phase,765.46875f);gpu->glBindVertexArray(vao);const unsigned before=captures;assert(DrawEnvironmentCanvas(wrapped.programId(),draw)&&captures==before+1);
    auto image=read(gEyeFramebuffers[0][0]);assert(image==read(gEyeFramebuffers[0][1])&&read(source)==desktop);
    for(unsigned i=0;i<image.size();i+=4){assert(image[i]>=10&&image[i+1]>140&&image[i+2]>195&&image[i+3]==255);}
    if(previous.empty())previous=image;else assert(previous!=image);
   }++views;
  }
  // Reproduce the reported pole fan with ordinary edge clamping, then require
  // the new wrapped-raster cap to remove all azimuth-dependent rays there.
  camera::Matrix up{};up[0]=up[15]=1;up[6]=1;up[9]=-1;
  for(unsigned eye=0;eye<2;++eye)gNativeClipFromGameView[eye]=camera::Multiply(sourceLens,up);
  for(bool cap:{false,true}){
   rmgxr::mixed_raster::poleFill=cap;for(auto f:gEyeFramebuffers[0])clear(f);gpu->glBindFramebuffer(GL_FRAMEBUFFER,source);wrapped.bind();gpu->glUniform2f(wrapped.uniformLocation("scroll"),833.6875f,765.46875f);gpu->glBindVertexArray(vao);assert(DrawEnvironmentCanvas(wrapped.programId(),draw));
   const auto image=read(gEyeFramebuffers[0][0]);assert(image==read(gEyeFramebuffers[0][1])&&read(source)==desktop);unsigned low=255,high=0;
   for(auto q:{std::array<unsigned,2>{40,48},{88,48},{64,24},{64,72},{47,31},{81,65},{47,65},{81,31}}){const auto i=(q[1]*129+q[0])*4;low=std::min(low,unsigned(image[i]));high=std::max(high,unsigned(image[i]));assert(image[i+3]==255);}
   if(cap)assert(high-low<=2);else assert(high-low>20);
   assert(DumpComparisonTarget(cap?"Tests/XR/results/wrapped-pole-fixed":"Tests/XR/results/wrapped-pole-fan",gEyeFramebuffers[0][0],129,97));
  }
  rmgxr::mixed_raster::poleFill=false;
  std::cout<<"Wrapped sky pole GPU PASS: original edge clamp reproduces radial fan; capped ring has <=2 red-level spread vs >20 before; both eyes/source/depth retained\n";
  // A100-ST viewport is not a whole32-ST material. Cropping96 ST inside
  // that live source makes the two capture edges match at every scroll phase.
  unsigned worstOld=0;
  for(float phase:{0.f,8.f,16.f})for(bool periodic:{false,true}){
   rmgxr::mixed_raster::poleFill=true;rmgxr::mixed_raster::periodicRaster=periodic;gEnvironmentCanvasBounds={-1,1,-1,1};gEnvironmentCanvasPhase=0;
   if(periodic)assert(rmgxr::mixed_raster::RasterMaterialWindow({.32f,0},1,gEnvironmentCanvasBounds,gEnvironmentCanvasPhase));
   for(unsigned eye=0;eye<2;++eye)gNativeClipFromGameView[eye]=sourceLens;for(auto f:gEyeFramebuffers[0])clear(f);
   gpu->glBindFramebuffer(GL_FRAMEBUFFER,source);wrapped.bind();gpu->glUniform2f(wrapped.uniformLocation("scroll"),833.6875f+phase,765.46875f);gpu->glBindVertexArray(vao);assert(DrawEnvironmentCanvas(wrapped.programId(),draw));assert(read(source)==desktop);
   gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,gEnvironmentCanvasFramebuffer);unsigned char left[4]{},right[4]{};gpu->glReadPixels(0,gEnvironmentCanvasSize/2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,left);gpu->glReadPixels(gEnvironmentCanvasSize-1,gEnvironmentCanvasSize/2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,right);
   const unsigned difference=unsigned(std::abs(int(left[0])-int(right[0])));if(periodic)assert(difference<=2);else worstOld=std::max(worstOld,difference);
   auto image=read(gEyeFramebuffers[0][0]);assert(image==read(gEyeFramebuffers[0][1]));for(unsigned i=0;i<image.size();i+=4)assert(image[i+3]==255);
  }
  assert(worstOld>10);rmgxr::mixed_raster::periodicRaster=rmgxr::mixed_raster::poleFill=false;
  std::cout<<"Wrapped raster continuity GPU PASS:100-ST crop reproduces edge mismatch;96-ST complete material window matches both edges within2 levels at3 animated phases; both eyes covered, source/depth unchanged\n";
  std::copy(saved,saved+24,positions);gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferSubData(GL_ARRAY_BUFFER,0,sizeof(positions),positions);gSP.viewport.vscale[0]=160;gSP.viewport.vscale[1]=110;gSP.viewport.vtrans[0]=160;gSP.viewport.vtrans[1]=120;std::copy(panelLens.begin(),panelLens.end(),&gSP.matrix.projection[0][0]);gEnvironmentRasterCanvasDraw=false;
  std::cout<<"Wrapped texrect sky GPU PASS:captured400x300 affine raster and UV scroll;15 yaw/pitch views, both eyes full coverage, phase changes live, no IPD translation, source/depth unchanged, one scratch callback\n";
 }
 // A factored lens must not use the rotated projection-slot diagonal as FOV.
 gEnvironmentRasterCanvasDraw=false;gEnvironmentCanvasBounds={-3,3,-3.75f,3.75f};gEnvironmentCanvasRoll={1,0};gEnvironmentCanvasPhase=0;
 gEnvironmentCanvasLens={1.3f,1.8f};
 gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(positions),positions,GL_STATIC_DRAW);
 for(unsigned eye=0;eye<2;++eye)gNativeClipFromGameView[eye]=projection;
 std::vector<unsigned char>stable;
 for(float diagonal:{1.3f,.3f,-.8f,-1.3f}){
  gSP.matrix.projection[0][0]=diagonal;gSP.matrix.projection[1][1]=diagonal;gSP.matrix.projection[2][1]=diagonal;
  for(auto f:gEyeFramebuffers[0])clear(f);gpu->glBindFramebuffer(GL_FRAMEBUFFER,source);program.bind();gpu->glBindVertexArray(vao);gpu->glUniform1i(program.uniformLocation("detail"),2);
  assert(DrawEnvironmentCanvas(program.programId(),draw));const auto image=read(gEyeFramebuffers[0][0]);
  if(stable.empty())stable=image;else assert(image==stable);
  assert(image==read(gEyeFramebuffers[0][1]));assert(read(source)==desktop);
 }
 gEnvironmentCanvasLens={};
 std::cout<<"Factored sky lens GPU PASS: changing camera-slot diagonal/tilt cannot change coverage scale, both eyes and original desktop/depth retained\n";
 // All repeated views use one allocation/completeness check and four owned
 // uniform queries. Destruction/recreation and resize must invalidate correctly.
 assert(canvasLocationQueries==5&&canvasAllocations==1&&canvasChecks==1);
 DestroyEnvironmentCanvas();assert(!gEnvironmentCanvasComplete&&gEnvironmentCanvasUniforms.rays==-1);
 assert(CreateEnvironmentCanvas(512));assert(canvasLocationQueries==10&&canvasAllocations==2&&canvasChecks==2);
 for(unsigned repeat=0;repeat<100;++repeat)assert(CreateEnvironmentCanvas(512));assert(canvasLocationQueries==10&&canvasAllocations==2&&canvasChecks==2);
 assert(CreateEnvironmentCanvas(1024));assert(canvasLocationQueries==10&&canvasAllocations==3&&canvasChecks==3);
 std::cout<<"Canvas resource GPU PASS: warm draws do zero repeated allocation/FBO checks or owned uniform lookups; resize/recreation reset correctly\n";
 DestroyEnvironmentCanvas();assert(!gEnvironmentCanvasProgram&&!gEnvironmentCanvasTexture&&!gEnvironmentCanvasFramebuffer);
 failCanvasFboOnce=true;assert(!CreateEnvironmentCanvas(512));assert(!gEnvironmentCanvasProgram&&!gEnvironmentCanvasTexture&&!gEnvironmentCanvasFramebuffer&&!gEnvironmentCanvasComplete&&gEnvironmentCanvasUniforms.canvas==-1);
 assert(CreateEnvironmentCanvas(512));DestroyEnvironmentCanvas();
 std::cout<<"Canvas allocation failure GPU PASS: zero FBO declines, partial resources/locations cleared, next creation recovers\n";assert(gpu->glGetError()==GL_NO_ERROR);
 std::cout<<"Upright sky/ground oracle GPU PASS:45 yaw/pitch views, blue above horizon/green below incl poles; no cube-face inversion\n";
 std::cout<<"Environment canvas GPU PASS:45 full yaw/pitch views incl poles/seams; both eyes covered without gaps/double alpha, translation/IPD ignored, scratch cleared per live draw, partial layers preserve background, source color/depth and GL state unchanged; teardown\n";
 // Captured two-layer sky has meaningful RGB where combiner alpha is zero.
 // The proved RGB-copy mode must preserve that gradient, not a HUD cutout.
 {
 QOpenGLShaderProgram mixed;
 const auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;out vec2 uv;void main(){uv=aPosition.xy*.5+.5;gl_Position=aPosition;gl_Position.xy=(aPosition.xy*vec2(160,-120)+vec2(160,120)*aPosition.w-vec2(320)*aPosition.w)/320.;}");
 assert(mixed.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));
 const auto fragment=std::string("#version 330 core\n#define lowp\nin vec2 uv;out vec4 fragColor;out vec4 fragColor1;\n")+rmgxr::hud_shader::Declaration()+"void main(){float cloud=step(.4,uv.x)*step(uv.x,.6);vec4 clampedColor=vec4(mix(vec3(.05,.2,.7),vec3(1),cloud),cloud*.6);\n"+rmgxr::hud_shader::Capture()+"fragColor=clampedColor;fragColor1=vec4(0);\n"+rmgxr::hud_shader::Resolve()+"}";
 assert(mixed.addShaderFromSourceCode(QOpenGLShader::Fragment,fragment.c_str()));assert(mixed.link());
 gSP.matrix.modelView[0][0][0]=gSP.matrix.modelView[0][1][1]=gSP.matrix.modelView[0][2][2]=gSP.matrix.modelView[0][3][3]=1;
 camera::Matrix lens{};lens[0]=1.81065369f;lens[5]=2.41419983f;lens[10]=-1.00099182f;lens[11]=-1;lens[14]=-20.0099945f;
 gSP.viewport.vscale[0]=160;gSP.viewport.vscale[1]=120;gSP.viewport.vtrans[0]=160;gSP.viewport.vtrans[1]=120;
 rmgxr::mixed_raster::opaqueCapture=true;gEnvironmentRasterCanvasDraw=true;gEnvironmentCanvasLens={lens[0],lens[5]};gEnvironmentCanvasRoll={1,0};gEnvironmentCanvasPhase=0;
 const auto publishMixed=[&]{camera::Matrix inverse;assert(camera::InversePerspective(lens.data(),inverse));camera::Matrix saved{};std::copy(&gSP.matrix.projection[0][0],&gSP.matrix.projection[0][0]+16,saved.begin());std::copy(lens.begin(),lens.end(),&gSP.matrix.projection[0][0]);rmgxr::eye_clear::Notify();RenderRetainedMixedSky(inverse);std::copy(saved.begin(),saved.end(),&gSP.matrix.projection[0][0]);};
 unsigned views=0,polePixels=0,authoredPixels=0;
 for(float bottom:{-.99f,-.59375f,-2.34936523f,.5f})for(float yaw:{-3.14159265f,-1.57079633f,0.f,1.57079633f,3.14159265f})for(float pitch:{-1.4f,-.7f,0.f,.7f,1.4f}){
  camera::Matrix y{},x{};y[0]=y[10]=std::cos(yaw);y[2]=-std::sin(yaw);y[8]=std::sin(yaw);y[5]=y[15]=1;x[0]=x[15]=1;x[5]=x[10]=std::cos(pitch);x[6]=std::sin(pitch);x[9]=-std::sin(pitch);
  const auto view=camera::Multiply(y,x);for(unsigned eye=0;eye<2;++eye){auto moved=view;moved[12]=eye?.4f:-.4f;moved[13]=.2f;gNativeClipFromGameView[eye]=camera::Multiply(lens,moved);}
  gEnvironmentCanvasBounds={-1,.990631104f,bottom,1};
  for(unsigned j=0;j<6;++j){positions[j*4]=xy[j][0]<0?-1:.990631104f;positions[j*4+1]=xy[j][1]<0?bottom:1;positions[j*4+2]=.045776f;positions[j*4+3]=1;}
  gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(positions),positions,GL_DYNAMIC_DRAW);
  for(auto f:gEyeFramebuffers[0])clear(f);gpu->glBindFramebuffer(GL_FRAMEBUFFER,source);gpu->glViewport(2,3,120,90);mixed.bind();gpu->glBindVertexArray(vao);
  assert(DrawEnvironmentCanvas(mixed.programId(),draw));publishMixed();
  for(auto f:gEyeFramebuffers[0]){const auto image=read(f);for(unsigned j=0;j<image.size();j+=4)assert(image[j+2]>=176&&image[j+3]==255);
   // Use actual inverse eye rays, not Euler-angle labels: composed yaw and
   // pitch can roll the view rather than point its centre at the pole.
   sky::RayMatrix ray;assert(sky::Unproject(gNativeClipFromGameView[0],ray));
   const float repetitions=std::floor(3.14159265359f/std::atan((gEnvironmentCanvasBounds[1]+1)*.5f/lens[0])+.5f);
   for(unsigned py=0;py<97;++py)for(unsigned px=0;px<129;++px){
    const float nx=(px+.5f)*2/129-1,ny=(py+.5f)*2/97-1;
    const float dx=ray[0]*nx+ray[4]*ny+ray[8],dy=ray[1]*nx+ray[5]*ny+ray[9],dz=ray[2]*nx+ray[6]*ny+ray[10];
    const float horizontal=std::hypot(dx,dz),raw=(lens[5]*dy/std::max(horizontal,.000001f)+1)*.5f;const unsigned j=(py*129+px)*4;
    if(raw<=-.201f||raw>=1.201f){assert(image[j]<=15&&image[j+1]>=49&&image[j+1]<=53&&image[j+2]>=176&&image[j+2]<=180);++polePixels;}
    if(raw>.02f&&raw<.98f){float u=(horizontal>.000001f?std::atan2(dx,-dz):0)*repetitions/6.28318530718f+.5f;u-=std::floor(u);const float sourceU=u*.995315552f;
     if(sourceU>.42f&&sourceU<.58f){assert(image[j]>=252&&image[j+1]>=252&&image[j+2]>=252);++authoredPixels;}
    }
   }
  }
  assert(read(source)==desktop);GLint value=-1;gpu->glGetUniformiv(mixed.programId(),mixed.uniformLocation("uRMGXRHudPass"),&value);assert(value==0);++views;
 }
 assert(views==100&&polePixels>10000&&authoredPixels>1000);
 // Nonintegral viewport crop of a genuinely periodic material. Compare against
 // its global angular harmonic, including copy joins, rather than restarting
 // the viewport image or using compositor fract() as the expected answer.
 QOpenGLShaderProgram material;
 assert(material.addShaderFromSourceCode(QOpenGLShader::Vertex,rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;layout(location=2)in vec2 aTexCoord;out vec2 uv;void main(){uv=aTexCoord;gl_Position=aPosition;gl_Position.xy=(aPosition.xy*vec2(160,-120)+vec2(160,120)*aPosition.w-vec2(320)*aPosition.w)/320.;}").c_str()));
 const auto materialFragment=std::string("#version 330 core\n#define lowp\nin vec2 uv;out vec4 fragColor;out vec4 fragColor1;uniform float pan;uniform int verticalCheck;\n")+rmgxr::hud_shader::Declaration()+"void main(){float a=uv.x*6.28318530718/64.0+pan;vec4 clampedColor=verticalCheck!=0?vec4(.4+.2*cos(uv.y*6.28318530718/32.0),.4+.1*sin(uv.y*6.28318530718/32.0),.7,0):vec4(.4+.25*cos(a),.4+.25*sin(a),.7,0);\n"+rmgxr::hud_shader::Capture()+"fragColor=clampedColor;fragColor1=vec4(0);\n"+rmgxr::hud_shader::Resolve()+"}";
 assert(material.addShaderFromSourceCode(QOpenGLShader::Fragment,materialFragment.c_str()));assert(material.link());
 unsigned materialPixels=0;
 for(float period:{.8f,3.2f})for(float pan:{-1.f,0.f,1.7f})for(float yaw:{-2.7f,0.f,2.7f}){
  camera::Matrix view{};view[0]=view[10]=std::cos(yaw);view[2]=-std::sin(yaw);view[8]=std::sin(yaw);view[5]=view[15]=1;
  for(unsigned eye=0;eye<2;++eye){auto moved=view;moved[12]=eye?.3f:-.3f;gNativeClipFromGameView[eye]=camera::Multiply(lens,moved);}
  std::array<rmgxr::mixed_raster::Point,6> points{};
  for(unsigned j=0;j<6;++j){const float x=xy[j][0]<0?-1:.990631104f,y=xy[j][1]<0?-.59375f:1;positions[j*4]=x;positions[j*4+1]=y;positions[j*4+2]=.045776f;positions[j*4+3]=1;points[j]={x,y,.045776f,1,1,0,(x+1)*64/period,y*32};}
  gEnvironmentCanvasBounds={-1,.990631104f,-.59375f,1};gEnvironmentCanvasPhase=0;
  assert(rmgxr::mixed_raster::MaterialPeriodWindow(points,6,false,false,1,1,0,0,true,gEnvironmentCanvasBounds,gEnvironmentCanvasPhase,true));
  const float domain=gEnvironmentCanvasBounds[1]+1;const float periods=std::round(domain/period);assert(std::abs(domain-periods*period)<.00001f);auto expanded=rmgxr::mixed_raster::LiveQuad(points,gEnvironmentCanvasBounds[1]);rmgxr::mixed_raster::liveVertices=&expanded;
  gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(positions),positions,GL_DYNAMIC_DRAW);
  for(auto f:gEyeFramebuffers[0])clear(f);gpu->glBindFramebuffer(GL_FRAMEBUFFER,source);gpu->glViewport(2,3,120,90);material.bind();material.setUniformValue("pan",pan);gpu->glBindVertexArray(vao);assert(DrawEnvironmentCanvas(material.programId(),draw));publishMixed();
  const float repeats=std::round(3.14159265359f/std::atan(domain*.5f/lens[0]));
  for(unsigned eye=0;eye<2;++eye){const auto image=read(gEyeFramebuffers[0][eye]);sky::RayMatrix ray;assert(sky::Unproject(gNativeClipFromGameView[eye],ray));
   for(unsigned py=40;py<57;++py)for(unsigned px=0;px<129;++px){const float nx=(px+.5f)*2/129-1,ny=(py+.5f)*2/97-1;const float dx=ray[0]*nx+ray[4]*ny+ray[8],dz=ray[2]*nx+ray[6]*ny+ray[10];const float angle=std::atan2(dx,-dz);const float a=angle*repeats*periods+6.28318530718f/period+pan;const unsigned j=(py*129+px)*4;
    assert(std::abs(int(image[j])-255*(.4f+.25f*std::cos(a)))<6);assert(std::abs(int(image[j+1])-255*(.4f+.25f*std::sin(a)))<6);assert(image[j+3]==255);++materialPixels;
   }
  }
  rmgxr::mixed_raster::liveVertices=nullptr;assert(read(source)==desktop);
 }
 // Camera-dependent T crops must not progressively reveal a static tile.
 // Compare changing original crop/slope against one complete material period.
 unsigned verticalPixels=0;
 for(float bottom:{-.2f,-.425f,-2.35f})for(float tSlope:{-10.f,25.f,100.f}){
  std::array<rmgxr::mixed_raster::Point,6>points{};for(unsigned j=0;j<6;++j){const float x=xy[j][0]<0?-1:.990631104f,y=xy[j][1]<0?bottom:1;points[j]={x,y,.045776f,1,1,0,(x+1)*80,y*tSlope+17};}
  gEnvironmentCanvasBounds={-1,.990631104f,bottom,1};assert(rmgxr::mixed_raster::MaterialPeriodWindow(points,6,false,false,1,1,0,0,true,gEnvironmentCanvasBounds,gEnvironmentCanvasPhase,true));assert(rmgxr::mixed_raster::VerticalMaterialWindow(points,1,0,true,0,32,gEnvironmentCanvasBounds));
  const auto live=rmgxr::mixed_raster::LiveQuad(points,gEnvironmentCanvasBounds[1],&gEnvironmentCanvasBounds);rmgxr::mixed_raster::liveVertices=&live;
  for(unsigned eye=0;eye<2;++eye)gNativeClipFromGameView[eye]=lens;
  for(auto f:gEyeFramebuffers[0])clear(f);gpu->glBindFramebuffer(GL_FRAMEBUFFER,source);gpu->glViewport(2,3,120,90);material.bind();material.setUniformValue("verticalCheck",1);gpu->glBindVertexArray(vao);assert(DrawEnvironmentCanvas(material.programId(),draw));publishMixed();
  for(auto f:gEyeFramebuffers[0]){const auto image=read(f);for(unsigned y=35;y<62;++y)for(unsigned x=0;x<129;++x){const float nx=(x+.5f)*2/129-1,ny=(y+.5f)*2/97-1;const float v=.5f+.5f*ny/std::sqrt(1+nx*nx/(lens[0]*lens[0]));const float expected=255*(.4f+.2f*std::cos(v*6.28318530718f));assert(std::abs(int(image[(y*129+x)*4])-expected)<4);const float expectedG=255*(.4f+.1f*std::sin((tSlope>0?v:1-v)*6.28318530718f));assert(std::abs(int(image[(y*129+x)*4+1])-expectedG)<4);++verticalPixels;}}
  rmgxr::mixed_raster::liveVertices=nullptr;assert(read(source)==desktop);
 }
 assert(verticalPixels==62694);std::cout<<"Vertical material GPU PASS:62694 pixels across nine original crop/slope configurations match complete material interval, no progressive cloud reveal; source unchanged\n";
 // Reproduce the audited alternating order: old sky -> foreground ->
 // late current sky. Late capture must NOT paint over either eye foreground.
 std::array<std::vector<unsigned char>,2>foreground;
 for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_FRAMEBUFFER,gEyeFramebuffers[0][eye]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glClearColor(.8f,.1f,.2f,1);gpu->glClear(GL_COLOR_BUFFER_BIT);foreground[eye]=read(gEyeFramebuffers[0][eye]);}
 std::array<rmgxr::mixed_raster::LiveVertex,6>late{};for(unsigned j=0;j<6;++j){auto&v=late[j];const float x=gEnvironmentCanvasBounds[xy[j][0]<0?0:1],y=gEnvironmentCanvasBounds[xy[j][1]<0?2:3];v.position[0]=x;v.position[1]=y;v.position[2]=.045776f;v.position[3]=1;for(float&c:v.color)c=1;v.uv[0]=(x+1)*80;v.uv[1]=y*100+17;}
 rmgxr::mixed_raster::liveVertices=&late;
 gpu->glBindFramebuffer(GL_FRAMEBUFFER,source);material.bind();gpu->glBindVertexArray(vao);assert(DrawEnvironmentCanvas(material.programId(),draw));assert(gRetainedMixedSky.pendingCalibration);rmgxr::mixed_raster::liveVertices=nullptr;
 for(unsigned eye=0;eye<2;++eye)assert(read(gEyeFramebuffers[0][eye])==foreground[eye]);
 // A source boundary fallback can fill only untouched far depth, never
 // overwrite existing near world pixels even if its paint flag was reset.
 for(auto f:gEyeFramebuffers[0]){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(2,2,1,1);gpu->glDepthMask(GL_TRUE);gpu->glClearDepthf(1);gpu->glClear(GL_DEPTH_BUFFER_BIT);gpu->glDisable(GL_SCISSOR_TEST);}
 gRetainedMixedSky.painted=false;CompleteDeferredMixedSky();assert(gRetainedMixedSky.painted);for(unsigned eye=0;eye<2;++eye){const auto image=read(gEyeFramebuffers[0][eye]);const unsigned corner=(2*129+2)*4;assert(image[corner+2]>=176&&image[corner+3]==255);for(unsigned j=0;j<image.size();++j)if(j<corner||j>=corner+4)assert(image[j]==foreground[eye][j]);}
 // Next acquired pair uses one normal path for the deferred material.
 for(auto f:gEyeFramebuffers[0])clear(f);publishMixed();assert(!gRetainedMixedSky.pendingCalibration);for(auto f:gEyeFramebuffers[0]){const auto image=read(f);for(unsigned j=0;j<image.size();j+=4)assert(image[j+2]>=176&&image[j+3]==255);}
 std::cout<<"Deferred mixed sky GPU PASS: audited late source capture preserves foreground in both eyes; far-depth publication fallback cannot overwrite near world; next acquired pair presents once through common path\n";
 // Static-camera regression: a same-sized offscreen producer has a
 // different view camera and appears before the live sky on alternating frames.
 // It must neither consume calibration nor paint the environment material.
 const unsigned mainTarget=gDP.colorImage.address,producerTarget=mainTarget+154624;
 camera::Matrix pitch{};pitch[0]=pitch[15]=1;pitch[5]=pitch[10]=std::cos(.65f);pitch[6]=std::sin(.65f);pitch[9]=-std::sin(.65f);const auto sceneP=camera::Multiply(lens,pitch);camera::Matrix sceneInverse;assert(camera::InversePerspective(lens.data(),sceneInverse));
 std::copy(sceneP.begin(),sceneP.end(),&gSP.matrix.projection[0][0]);for(auto f:gEyeFramebuffers[0])clear(f);rmgxr::eye_clear::Notify();gRetainedMixedSky.pendingCalibration=true;RenderRetainedMixedSky(sceneInverse);std::array<std::vector<unsigned char>,2>reference{{read(gEyeFramebuffers[0][0]),read(gEyeFramebuffers[0][1])}};
 for(unsigned frame=0;frame<12;++frame){for(auto f:gEyeFramebuffers[0])clear(f);rmgxr::eye_clear::Notify();const auto oldView=gRetainedMixedSky.view;
  if(frame%2==0){gDP.colorImage.address=producerTarget;std::copy(lens.begin(),lens.end(),&gSP.matrix.projection[0][0]);RenderRetainedMixedSky(sceneInverse);assert(!gRetainedMixedSky.painted&&gRetainedMixedSky.view==oldView);}
  gDP.colorImage.address=mainTarget;gRetainedMixedSky.pendingCalibration=true;std::copy(sceneP.begin(),sceneP.end(),&gSP.matrix.projection[0][0]);RenderRetainedMixedSky(sceneInverse);assert(gRetainedMixedSky.painted);for(unsigned eye=0;eye<2;++eye)assert(read(gEyeFramebuffers[0][eye])==reference[eye]);
 }
 // Additional targets become eligible only after an actual material update.
 auto targetProof=gRetainedMixedSky;assert(!targetProof.HasTarget(producerTarget));targetProof.ObserveTarget(producerTarget);assert(targetProof.HasTarget(mainTarget)&&targetProof.HasTarget(producerTarget));
 std::cout<<"Mixed sky target GPU PASS:12 static-camera frames with alternating same-size offscreen producer stay byte-identical in both eyes; producer cannot paint or consume calibration, observed material targets remain eligible\n";
 // Captured bug: the SAME camera alternates P=L*V/root=I and P=L/root=V.
 // The previous P-only basis made stationary clouds alternate orientation.
 camera::Matrix rootIdentity{};rootIdentity[0]=rootIdentity[5]=rootIdentity[10]=rootIdentity[15]=1;
 std::copy(rootIdentity.begin(),rootIdentity.end(),&gSP.matrix.modelView[0][0][0]);std::copy(sceneP.begin(),sceneP.end(),&gSP.matrix.projection[0][0]);gRetainedMixedSky.pendingCalibration=true;for(auto f:gEyeFramebuffers[0])clear(f);rmgxr::eye_clear::Notify();RenderRetainedMixedSky(sceneInverse);
 const std::array<std::vector<unsigned char>,2>cameraReference{{read(gEyeFramebuffers[0][0]),read(gEyeFramebuffers[0][1])}};
 for(unsigned frame=0;frame<16;++frame){std::copy((frame%2?lens:sceneP).begin(),(frame%2?lens:sceneP).end(),&gSP.matrix.projection[0][0]);std::copy((frame%2?pitch:rootIdentity).begin(),(frame%2?pitch:rootIdentity).end(),&gSP.matrix.modelView[0][0][0]);
  for(auto f:gEyeFramebuffers[0])clear(f);rmgxr::eye_clear::Notify();RenderRetainedMixedSky(sceneInverse);assert(gRetainedMixedSky.painted);
  for(unsigned eye=0;eye<2;++eye){const auto image=read(gEyeFramebuffers[0][eye]);for(unsigned j=0;j<image.size();++j)assert(std::abs(int(image[j])-int(cameraReference[eye][j]))<=1);}
 }
 std::copy(rootIdentity.begin(),rootIdentity.end(),&gSP.matrix.modelView[0][0][0]);
 std::cout<<"Camera storage GPU PASS:16 stationary frames alternating projection-folded and root-modelview camera produce same pixels in both eyes (one-LSB raster allowance), with no fresh material/calibration masking the bug\n";
 // Check the actual scratch border, not just low-resolution eye samples:
 // quarter-pixel source rounding must not leave a transparent black column.
 gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,gEnvironmentCanvasFramebuffer);unsigned char edges[8]{};
 gpu->glReadPixels(0,gEnvironmentCanvasSize/2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,edges);gpu->glReadPixels(gEnvironmentCanvasSize-1,gEnvironmentCanvasSize/2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,edges+4);
 assert(edges[3]==255&&edges[7]==255);for(unsigned c=0;c<3;++c)assert(std::abs(int(edges[c])-int(edges[c+4]))<4);
 // World-only frames with no sky callback retain the OWNED proved material,
 // reproject it using the current camera, and never alter source/depth state.
 camera::Matrix skyInverse;assert(camera::InversePerspective(lens.data(),skyInverse));std::copy(lens.begin(),lens.end(),&gSP.matrix.projection[0][0]);RenderRetainedMixedSky(skyInverse);assert(gRetainedMixedSky.cameraValid);
 EndRetainedMixedFrame(true,true);assert(gRetainedMixedSky.valid&&!gRetainedMixedSky.live&&!gRetainedMixedSky.painted);
 for(float yaw:{-.8f,0.f,.8f}){camera::Matrix rotate{};rotate[0]=rotate[10]=std::cos(yaw);rotate[2]=-std::sin(yaw);rotate[8]=std::sin(yaw);rotate[5]=rotate[15]=1;const auto cameraP=camera::Multiply(lens,rotate);std::copy(cameraP.begin(),cameraP.end(),&gSP.matrix.projection[0][0]);gRetainedMixedSky.painted=false;
  for(auto f:gEyeFramebuffers[0])clear(f);gpu->glBindFramebuffer(GL_FRAMEBUFFER,source);const auto savedSource=read(source);const auto before=gDirectPairs;RenderRetainedMixedSky(skyInverse);assert(gRetainedMixedSky.painted&&gDirectPairs==before);
  for(auto f:gEyeFramebuffers[0]){const auto image=read(f);for(unsigned j=0;j<image.size();j+=4)assert(image[j+2]>=176&&image[j+3]==255);}assert(read(source)==savedSource);
 }
 // Reproduce an actual eye clear in the SAME source frame after live sky.
 // The old live=true early-return left freshly cleared eyes black.
 gRetainedMixedSky.live=true;gRetainedMixedSky.painted=true;for(auto f:gEyeFramebuffers[0])clear(f);rmgxr::eye_clear::Notify();assert(gRetainedMixedSky.live&&!gRetainedMixedSky.painted);RenderRetainedMixedSky(skyInverse);assert(gRetainedMixedSky.painted);
 for(auto f:gEyeFramebuffers[0]){const auto image=read(f);for(unsigned j=0;j<image.size();j+=4)assert(image[j+2]>=176&&image[j+3]==255);}
 const auto seeded=gRetainedMixedSky;EndRetainedMixedFrame(true,false);assert(!gRetainedMixedSky.valid);gRetainedMixedSky=seeded;for(unsigned i=0;i<601;++i)EndRetainedMixedFrame(true,true);assert(!gRetainedMixedSky.valid);
 std::cout<<"Mixed sky retention GPU PASS: owned material survives missing sky draw, three live world-camera rotations, both-eye coverage, source/depth preserved; UI and bounded-age invalidation; exact periodic scratch border opaque/matching\n";
 assert(materialPixels==78948);std::cout<<"Material period GPU PASS:78948 both-eye pixels across eighteen pan/yaw views match continuous global material harmonic, extended full-material period incl sub-period viewport, desktop unchanged\n";
 rmgxr::mixed_raster::opaqueCapture=false;gEnvironmentRasterCanvasDraw=false;DestroyEnvironmentCanvas();
 std::cout<<"Mixed raster sky GPU PASS:100 source-height/yaw/pitch views, finite blue poles despite white edge stripe, both eyes cover rear/poles without void, zero-alpha gradient RGB retained, HUD mode reset, source/depth unchanged\n";
 }


 // Real GL_LINES through the same production native vertex wrapper used by
 // the drawer. Source clip endpoints share one tick; each eye uses its view.
 {
 const float endpoints[8]={-.6f,0,1.8039999f,2,.6f,0,1.8039999f,2};
 gpu->glBindVertexArray(vao);gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(endpoints),endpoints,GL_DYNAMIC_DRAW);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);gpu->glEnableVertexAttribArray(0);
 program.bind();program.setUniformValue("detail",0);gpu->glDisable(GL_DEPTH_TEST);gpu->glDisable(GL_BLEND);gpu->glDisable(GL_SCISSOR_TEST);gpu->glLineWidth(1);
 camera::Matrix lens{};lens[0]=lens[5]=1;lens[10]=-1.002f;lens[11]=-1;lens[14]=-.2f;camera::Matrix inv;assert(camera::InversePerspective(lens.data(),inv));
 unsigned lit[2]{};float centre[2]{};
 for(unsigned eye=0;eye<2;++eye){clear(gEyeFramebuffers[0][eye]);gpu->glViewport(0,0,129,97);program.bind();camera::Matrix moved{};moved[0]=moved[5]=moved[10]=moved[15]=1;moved[12]=eye?.15f:-.15f;const auto transform=camera::Multiply(camera::Multiply(lens,moved),inv);
  gpu->glUniform1i(program.uniformLocation("uRMGXRDirectProjectionEnabled"),1);gpu->glUniform1i(program.uniformLocation("uRMGXRNativeCameraEnabled"),1);gpu->glUniform4fv(program.uniformLocation("uRMGXRNativeClipFromGameClip"),4,transform.data());gpu->glDrawArrays(GL_LINES,0,2);
  const auto image=read(gEyeFramebuffers[0][eye]);for(unsigned y=0;y<97;++y)for(unsigned x=0;x<129;++x)if(image[(y*129+x)*4]>190){++lit[eye];centre[eye]+=x;}assert(lit[eye]>20);centre[eye]/=lit[eye];
 }
 assert(centre[1]-centre[0]>8);gpu->glUniform1i(program.uniformLocation("uRMGXRDirectProjectionEnabled"),0);gpu->glUniform1i(program.uniformLocation("uRMGXRNativeCameraEnabled"),0);assert(read(source)==desktop);assert(gpu->glGetError()==GL_NO_ERROR);
 std::cout<<"World line GPU PASS: actual GL_LINES/native vertex wrapper, both eyes visible with independent eye disparity; original source pixels retained\n";
 }


 {
 const auto allocations=canvasAllocations;CancelFrameImageBurst();CaptureFrameImageBoundary();assert(canvasAllocations==allocations);
 GLuint cache;gpu->glGenTextures(1,&cache);gpu->glBindTexture(GL_TEXTURE_2D,cache);std::vector<unsigned char>color(4*4*4,128);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,4,4,0,GL_RGBA,GL_UNSIGNED_BYTE,color.data());gRetainedMixedSky.valid=true;gRetainedMixedSky.texture=cache;gRetainedMixedSky.size=4;
 gHudFramebuffer=source;gHudWidth=129;gHudHeight=97;ArmFrameImageBurst("Tests/XR/results/sky-burst-fixture");gFrameHasDraws=true;
 for(unsigned frame=0;frame<8;++frame){++gDirectSerial;for(unsigned eye=0;eye<2;++eye){gpu->glBindFramebuffer(GL_FRAMEBUFFER,gEyeFramebuffers[0][eye]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glClearColor(eye?.1f:.8f,eye?.8f:.1f,.2f,1);gpu->glClear(GL_COLOR_BUFFER_BIT);}
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,source);gpu->glViewport(0,0,129,97);const auto before=read(source);CaptureFrameImageBoundary();assert(gFrameImageBurst.index==frame+1&&read(source)==before);GLint draw=0;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&draw);assert(GLuint(draw)==source);const auto index=gFrameImageBurst.index;CaptureFrameImageBoundary();assert(gFrameImageBurst.index==index);
 }
 assert(!gFrameImageBurst.remaining);for(const auto&tag:{"left","right","material","hud"}){std::ifstream in(std::string("Tests/XR/results/sky-burst-fixture-burst-00-")+tag+".ppm",std::ios::binary);std::string line;std::getline(in,line);assert(line=="P6");std::getline(in,line);assert(line=="256 256");std::getline(in,line);assert(line=="255");unsigned char px[3]{};in.read(reinterpret_cast<char*>(px),3);assert(std::abs(int(px[0])-(std::string(tag)=="left"?204:(std::string(tag)=="right"||std::string(tag)=="hud")?26:128))<=1);}
 // HUD-only source boundaries must be sampled even without new eye geometry.
 gTargetsReady=false;gFrameHasDraws=false;gDirectHudDraws=3;++gDirectSerial;ArmFrameImageBurst("Tests/XR/results/hud-only-burst-fixture");gpu->glBindFramebuffer(GL_FRAMEBUFFER,source);gpu->glViewport(0,0,129,97);const auto beforeHudOnly=read(source);CaptureFrameImageBoundary();assert(gFrameImageBurst.index==1&&read(source)==beforeHudOnly);
 {std::ifstream log("Tests/XR/results/hud-only-burst-fixture-burst.jsonl");std::string line,last;while(std::getline(log,line))last=line;assert(last.find("\"saved_mask\":17")!=std::string::npos&&last.find("\"eye_current\":false")!=std::string::npos&&last.find("\"hud_draws\":3")!=std::string::npos);}
 {std::ifstream picture("Tests/XR/results/hud-only-burst-fixture-burst-00-hud.ppm",std::ios::binary);std::string header;std::getline(picture,header);assert(header=="P6");}
 CancelFrameImageBurst();gDirectHudDraws=0;gTargetsReady=true;gFrameHasDraws=true;
 std::cout<<"HUD-only burst GPU PASS: current HUD/flat sampled with no new eye geometry or eye target, saved_mask17, stale eye/material excluded, source pixels unchanged\n";
 gHudFramebuffer=0;gHudWidth=gHudHeight=0;gpu->glDeleteTextures(1,&cache);gRetainedMixedSky={};assert(gpu->glGetError()==GL_NO_ERROR);std::cout<<"Frame pixel burst GPU PASS:eight256-square flat/left/right/material samples, exact color/orientation, source/depth/state retained, duplicate-serial/off-state no allocation, bounded completion\n";
 }

 {
 // Production late sky-layer draw: all yaw directions, original shader alpha,
 // no color clear, preserved near depth, restored depth function, desktop intact.
 using namespace rmgxr::projective_sky;
 Sample points[3]={ {-.466629028/.773162842,550.417603/.773162842,.773162842,14.59375,39.75,{.5f,0,.5f}},
 {1075.02417/1023.27203,550.417603/1023.27203,1023.27203,-57.9375,-252.125,{.5f,0,.5f}},
 {-1075.78601/1023.14288,550.417603/1023.14288,1023.14288,242.875,-156.03125,{.5f,0,.5f}} };
 assert(Recover(points,3,gProjectiveSkyPlane));gProjectiveSkyPlane.depthLayer=true;gProjectiveSkyPlane.sourceFx=1.7045f;gProjectiveSkyPlane.sourceFy=2.27266f;
 gProjectiveSkyPlane.alphaPeak=.7843138f;gProjectiveSkyPlane.fadeLow=.35;gProjectiveSkyPlane.fadeHigh=1;
 QOpenGLShaderProgram layer;
 const auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;layout(location=1)in vec4 aColor;layout(location=2)in vec2 aTexCoord;out vec4 tint;out vec2 uv;void main(){gl_Position=vec4((aPosition.xy/320.-1.)*aPosition.w,aPosition.z*aPosition.w,aPosition.w);tint=aColor;uv=aTexCoord;}");
 assert(layer.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));
 const auto fragment=rmgxr::DirectProjectionFragment("#version 330 core\nin vec4 tint;in vec2 uv;out vec4 c;float writeDepth();float writeDepth(){return .1;}void main(){c=vec4(.5+.25*sin(uv.x),.5+.25*sin(uv.y),.8,tint.a);gl_FragDepth=writeDepth();}");
 assert(layer.addShaderFromSourceCode(QOpenGLShader::Fragment,fragment.c_str()));assert(layer.link());
 VI.width=320;VI.height=240;clear(source);const auto sourceBefore=read(source);
 camera::Matrix lens{};lens[0]=lens[5]=1;lens[10]=-1.002f;lens[11]=-1;lens[14]=-.2f;
 unsigned views=0;
 for(unsigned variant=0;variant<3;++variant){
  if(variant){Sample signedPoints[3]={ {-.446777344,2500.63623,variant==1?-.456542969:0.,-46.625,-45.25,{1,1,1}}, {-1078.1311,2500.63623,1023.51318,135.9375,-284.28125,{1,1,1}}, {1075.16528,2500.63623,1023.83105,-178.25,-315.6875,{1,1,1}} };
   assert(RecoverHomogeneous(signedPoints,gProjectiveSkyPlane));gProjectiveSkyPlane.depthLayer=true;gProjectiveSkyPlane.sourceFx=1.7045f;gProjectiveSkyPlane.sourceFy=2.27266f;gProjectiveSkyPlane.alphaPeak=.7843138f;gProjectiveSkyPlane.fadeLow=.68;gProjectiveSkyPlane.fadeHigh=1;
  }
 for(float yaw:{-3.14159265f,-1.5707963f,0.f,1.5707963f,3.14159265f})for(float pitch:{-.6f,-1.2f}){
  camera::Matrix y{},x{};y[0]=y[10]=std::cos(yaw);y[2]=-std::sin(yaw);y[8]=std::sin(yaw);y[5]=y[15]=1;
  x[0]=x[15]=1;x[5]=x[10]=std::cos(pitch);x[6]=std::sin(pitch);x[9]=-std::sin(pitch);
  const auto clip=camera::Multiply(lens,camera::Multiply(x,y));
  for(unsigned eye=0;eye<2;++eye){gNativeClipFromGameView[eye]=clip;gNativeClipFromGameView[eye][12]=eye?.5f:-.5f;
   clear(gEyeFramebuffers[0][eye]);gpu->glClearDepthf(1);gpu->glClear(GL_DEPTH_BUFFER_BIT);gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(61,45,7,7);gpu->glClearDepthf(.35f);gpu->glClear(GL_DEPTH_BUFFER_BIT);gpu->glDisable(GL_SCISSOR_TEST);
  }
  gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,source);layer.bind();gpu->glEnable(GL_BLEND);gpu->glBlendEquation(GL_FUNC_ADD);gpu->glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);gpu->glDepthFunc(GL_LESS);gpu->glDepthMask(GL_TRUE);
  ++gDirectSerial;gProjectiveSkyPlane.layerKey=100+variant;assert(DrawProjectiveSky(layer.programId()));const auto publishedPairs=gDirectPairs;assert(DrawProjectiveSky(layer.programId())&&gDirectPairs==publishedPairs);GLint func=0;gpu->glGetIntegerv(GL_DEPTH_FUNC,&func);assert(func==GL_LESS);GLboolean mask=0;gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);assert(mask==GL_TRUE);
  const auto left=read(gEyeFramebuffers[0][0]),right=read(gEyeFramebuffers[0][1]);assert(left==right);
  unsigned changed=0;for(unsigned i=0;i<left.size();i+=4)if(left[i]>30||left[i+1]>55)++changed;assert(changed>1000);
  const auto center=(48*129+64)*4;assert(std::abs(int(left[center])-26)<=1&&std::abs(int(left[center+1])-51)<=1&&std::abs(int(left[center+2])-77)<=1);assert(read(source)==sourceBefore);++views;
 }
 }
 assert(gpu->glGetError()==GL_NO_ERROR);DestroyProjectiveSky();
 std::cout<<"Fading sky layer GPU PASS:"<<views<<" all-azimuth/pitch views, identical eyes despite IPD, live UV/alpha, near world occlusion/depth and desktop preserved, no color clear, depth function/mask restored\n";
 }


 // Early I-material RGB-copy sky, live opaque capture without retained frames.
 {
  const camera::Matrix lens{1.3f,0,0,0,0,1.73333333f,0,0,0,0,-1.001f,-1,0,0,-.2f,0};
  QOpenGLShaderProgram ramp;
  auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;out float intensity;void main(){intensity=(.78125+aPosition.y*(13.8273926/488.25))/16.;gl_Position=vec4((aPosition.x-320.)/320.,(aPosition.y-320.)/320.,0,1);}");
  assert(ramp.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));
  const auto fs=std::string("#version 330 core\n#define lowp\nin float intensity;layout(location=0)out vec4 fragColor;layout(location=1)out vec4 fragColor1;\n")+rmgxr::hud_shader::Declaration()+"void main(){vec4 clampedColor=vec4(mix(vec3(.698039234,.82745105,1),vec3(.2,0,0),intensity),intensity);\n"+rmgxr::hud_shader::Capture()+"fragColor=clampedColor;fragColor1=vec4(0);\n"+rmgxr::hud_shader::Resolve()+"}";
  assert(ramp.addShaderFromSourceCode(QOpenGLShader::Fragment,fs.c_str()));assert(ramp.link()&&ramp.bind());
  gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;std::copy_n(raster_material_fixture::sky1Projection,16,&gSP.matrix.projection[0][0]);camera::Matrix pure;assert(camera::InverseCameraProjection(&gSP.matrix.projection[0][0],pure,true));
  gEnvironmentRasterCanvasDraw=true;gEnvironmentCanvasBounds={-.8625f,.8625f,-.866666667f,.866666667f};gEnvironmentCanvasLens={1/pure[0],1/pure[5]};gEnvironmentCanvasRoll={1,0};gEnvironmentCanvasPhase=0;rmgxr::mixed_raster::opaqueCapture=false;rmgxr::mixed_raster::opaqueLive=true;rmgxr::mixed_raster::poleFill=true;
  const float rectangle[4][4]={{21.25,0,0,1},{298.5,0,0,1},{21.25,488.25,0,1},{298.5,488.25,0,1}};gpu->glBindVertexArray(vao);gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(rectangle),rectangle,GL_STREAM_DRAW);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);
  unsigned sourceCalls=0,scratchCalls=0;auto drawRamp=[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);if(GLuint(f)==source)++sourceCalls;else ++scratchCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);};
  auto sourceState=[&]{clear(source);gpu->glViewport(0,0,129,97);gpu->glDisable(GL_DEPTH_TEST);gpu->glDepthMask(GL_FALSE);gpu->glDisable(GL_BLEND);gpu->glDisable(GL_CULL_FACE);gpu->glDisable(GL_SCISSOR_TEST);gpu->glBindVertexArray(vao);ramp.bind();};
  sourceState();drawRamp();const auto reference=read(source);assert(reference[(48*129+32)*4]>60);unsigned views=0;
  for(float yaw:{-2.f,0.f,2.f})for(float pitch:{-1.4f,0.f,1.4f}){camera::Matrix y{},x{};y[0]=y[10]=std::cos(yaw);y[2]=-std::sin(yaw);y[8]=std::sin(yaw);y[5]=y[15]=1;x[0]=x[15]=1;x[5]=x[10]=std::cos(pitch);x[6]=std::sin(pitch);x[9]=-std::sin(pitch);auto v=camera::Multiply(y,x);for(unsigned eye=0;eye<2;++eye){auto moved=v;moved[12]=eye?.4f:-.4f;gNativeClipFromGameView[eye]=camera::Multiply(lens,moved);clear(gEyeFramebuffers[0][eye]);}
   sourceState();sourceCalls=scratchCalls=0;assert(DrawEnvironmentCanvas(ramp.programId(),drawRamp));assert(!gRetainedMixedSky.valid);drawRamp();assert(sourceCalls==1&&scratchCalls==1&&read(source)==reference);
   for(auto f:gEyeFramebuffers[0]){auto image=read(f);for(unsigned i=0;i<image.size();i+=4)assert(unsigned(image[i])+image[i+1]+image[i+2]>60&&image[i+3]==255);}++views;
  }
  rmgxr::mixed_raster::opaqueLive=rmgxr::mixed_raster::poleFill=false;gEnvironmentRasterCanvasDraw=false;gEnvironmentCanvasLens={};
  std::cout<<"Live intensity sky GPU PASS:9yaw/pitch views, both eyes covered through poles, RGB despite texture alpha, no retained frames, source once/pixel-identical\n";
 }

}
