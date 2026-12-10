#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include "RMGXRUniformLocations.h"
#include "RMGXRDirectProjectionShader.h"
#include <cassert>
#include <iostream>
#include "RMGXRModelBackdrop.h"
#include "RMGXRDirectRasterMapping.h"
namespace model_backdrop=rmgxr::model_backdrop;namespace camera=rmgxr::camera;namespace raster_mapping=rmgxr::raster_mapping;
QOpenGLExtraFunctions*gpu=nullptr;
struct {struct {unsigned address=7;}colorImage;}gDP;
struct {struct {float projection[4][4]{};}matrix;struct {float vscale[3]{16,16,.5f},vtrans[3]{32,32,.5f};}viewport;}gSP;
struct {unsigned width=64,height=64;}VI;
struct Buffer{float m_scale=1;}fb;
struct Buffers{Buffer*findBuffer(unsigned){return &fb;}}buffers;
Buffers&frameBufferList(){return buffers;}
namespace overlay {struct {rmgxr::model_backdrop::Pending modelBackdrop;}gSharedPhase;}
unsigned kEyeWidth=64,kEyeHeight=64,gRenderBank=0;
bool gNativeCamera=true,gExternalTargets=true,gTargetsReady=true,gFrameHasDraws=false;
std::uint64_t gDirectSerial=1,gDirectPairs=0;
std::array<std::array<GLuint,2>,1>gEyeFramebuffers{};
std::array<camera::Matrix,2>gDirectProjection{};
bool EnsureTargets(){return true;}bool ClearTargetsIfNeeded(){return true;}
namespace uniform_locations=rmgxr::uniform_locations;
void SetIntegerUniform(GLint program,uniform_locations::Slot slot,int value){const char*name=slot==uniform_locations::Slot::NativeCameraEnabled?"uRMGXRNativeCameraEnabled":"uRMGXRDirectProjectionEnabled";gpu->glUniform1i(gpu->glGetUniformLocation(program,name),value);}
void ResetStereoPass(GLint program){SetIntegerUniform(program,uniform_locations::Slot::NativeCameraEnabled,0);SetIntegerUniform(program,uniform_locations::Slot::DirectProjectionEnabled,0);}
#define LOG(...) ((void)0)
#define glActiveTexture gpu->glActiveTexture
#define glAttachShader gpu->glAttachShader
#define glBindBuffer gpu->glBindBuffer
#define glBindFramebuffer gpu->glBindFramebuffer
#define glBindTexture gpu->glBindTexture
#define glBindVertexArray gpu->glBindVertexArray
#define glBlendFuncSeparate gpu->glBlendFuncSeparate
#define glBlitFramebuffer gpu->glBlitFramebuffer
#define glBufferData gpu->glBufferData
#define glCheckFramebufferStatus gpu->glCheckFramebufferStatus
#define glColorMask gpu->glColorMask
#define glCompileShader gpu->glCompileShader
#define glCreateProgram gpu->glCreateProgram
#define glCreateShader gpu->glCreateShader
#define glDeleteBuffers gpu->glDeleteBuffers
#define glDeleteFramebuffers gpu->glDeleteFramebuffers
#define glDeleteProgram gpu->glDeleteProgram
#define glDeleteShader gpu->glDeleteShader
#define glDeleteTextures gpu->glDeleteTextures
#define glDeleteVertexArrays gpu->glDeleteVertexArrays
#define glDepthMask gpu->glDepthMask
#define glDisable gpu->glDisable
#define glDrawArrays gpu->glDrawArrays
#define glEnable gpu->glEnable
#define glEnableVertexAttribArray gpu->glEnableVertexAttribArray
#define glFramebufferTexture2D gpu->glFramebufferTexture2D
#define glGenBuffers gpu->glGenBuffers
#define glGenFramebuffers gpu->glGenFramebuffers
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
#define glReadBuffer gpu->glReadBuffer
#define glShaderSource gpu->glShaderSource
#define glTexImage2D gpu->glTexImage2D
#define glTexParameteri gpu->glTexParameteri
#define glUniform1i gpu->glUniform1i
#define glUniform4fv gpu->glUniform4fv
#define glUseProgram gpu->glUseProgram
#define glVertexAttribPointer gpu->glVertexAttribPointer
#define glViewport gpu->glViewport
#include "NativeSkyState.inl"
#include "NativeModelBackdrop.inl"
#include "NativeModelMask.inl"
#undef glActiveTexture
#undef glAttachShader
#undef glBindBuffer
#undef glBindFramebuffer
#undef glBindTexture
#undef glBindVertexArray
#undef glBlendFuncSeparate
#undef glBlitFramebuffer
#undef glBufferData
#undef glCheckFramebufferStatus
#undef glColorMask
#undef glCompileShader
#undef glCreateProgram
#undef glCreateShader
#undef glDeleteBuffers
#undef glDeleteFramebuffers
#undef glDeleteProgram
#undef glDeleteShader
#undef glDeleteTextures
#undef glDeleteVertexArrays
#undef glDepthMask
#undef glDisable
#undef glDrawArrays
#undef glEnable
#undef glEnableVertexAttribArray
#undef glFramebufferTexture2D
#undef glGenBuffers
#undef glGenFramebuffers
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
#undef glReadBuffer
#undef glShaderSource
#undef glTexImage2D
#undef glTexParameteri
#undef glUniform1i
#undef glUniform4fv
#undef glUseProgram
#undef glVertexAttribPointer
#undef glViewport
struct Vertex{float x,y,z,w;unsigned modify=0;};
struct Params{Vertex*vertices;unsigned verticesCount=3,elementsCount=0,elementsType=0;void*elements=nullptr;};
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat format;format.setVersion(3,3);format.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(format);surface.create();QOpenGLContext context;context.setFormat(format);assert(context.create()&&context.makeCurrent(&surface));gpu=context.extraFunctions();gpu->initializeOpenGLFunctions();
 GLuint textures[3],fbo[3],depth[3];gpu->glGenTextures(3,textures);gpu->glGenFramebuffers(3,fbo);gpu->glGenRenderbuffers(3,depth);
 for(unsigned i=0;i<3;++i){gpu->glBindTexture(GL_TEXTURE_2D,textures[i]);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,64,64,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[i]);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,textures[i],0);gpu->glBindRenderbuffer(GL_RENDERBUFFER,depth[i]);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,64,64);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth[i]);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);gpu->glClearColor(0,0,0,0);gpu->glClearDepthf(.7);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
 gEyeFramebuffers[0]={fbo[0],fbo[1]};gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(3,4,50,51);gpu->glEnable(GL_BLEND);gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(4,5,10,11);gpu->glEnable(GL_DEPTH_TEST);
 auto&pending=overlay::gSharedPhase.modelBackdrop;assert(!pending.Observe(7,64,64,{16,16,48,48},true,false));assert(pending.Observe(7,64,64,{16,16,48,48},false,true));
 unsigned calls=0;auto original=[&]{++calls;GLint target;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);assert(target==GLint(fbo[2]));gpu->glDisable(GL_SCISSOR_TEST);gpu->glClearColor(1,0,0,1);gpu->glClear(GL_COLOR_BUFFER_BIT);gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(0,32,64,32);gpu->glClearColor(0,1,0,1);gpu->glClear(GL_COLOR_BUFFER_BIT);gpu->glScissor(4,5,10,11);};
 assert(!CaptureModelCard(original,true,0)&&calls==0);assert(!CaptureModelCard(original,false,1)&&calls==0);assert(CaptureModelCard(original,false,0)&&calls==1&&gModelCardReady);
 GLint target,vp[4];gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);gpu->glGetIntegerv(GL_VIEWPORT,vp);assert(target==GLint(fbo[2])&&vp[0]==3&&vp[1]==4&&vp[2]==50&&vp[3]==51);assert(gpu->glIsEnabled(GL_BLEND)&&gpu->glIsEnabled(GL_SCISSOR_TEST)&&gpu->glIsEnabled(GL_DEPTH_TEST));
 float p[]{2.36107969f,0,0,0,0,2.41419983f,0,0,0,0,-.984115303f,-.977996826f,0,0,-1.88766479f,37.9999847f};std::copy(p,p+16,&gSP.matrix.projection[0][0]);
 Vertex vertices[]{{4,0,-5,35},{8,1,-3,37},{-8,5,2,42},{1,1,-20,-1},{1,1,200,1},{1,1,-200,1}};Params params{vertices,6};std::array<camera::Matrix,2>native{};for(auto&m:native)m[0]=m[5]=m[10]=m[15]=1;
 AttachModelCard(params,native);assert(!gModelCardReady&&gFrameHasDraws&&gDirectPairs==1&&calls==1);
 gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);assert(target==GLint(fbo[2]));assert(gpu->glIsEnabled(GL_BLEND)&&gpu->glIsEnabled(GL_SCISSOR_TEST)&&gpu->glIsEnabled(GL_DEPTH_TEST));
 for(auto eye:gEyeFramebuffers[0]){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,eye);unsigned char pixel[4];gpu->glReadPixels(32,16,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[1]==255&&pixel[0]==0);gpu->glReadPixels(32,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]==255&&pixel[1]==0);float z;gpu->glReadPixels(32,32,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-.7f)<.0001f);}
 // Live vignette mask must follow the same stage, not an independent HUD.
 _putenv_s("RMG_XR_DIRECT_EYES","1");QOpenGLShaderProgram maskProgram;auto maskVertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aRectPosition;void main(){gl_Position=vec4(aRectPosition.xy/32.-1.,0,1);}");assert(maskProgram.addShaderFromSourceCode(QOpenGLShader::Vertex,maskVertex.c_str()));assert(maskProgram.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nin vec2 rmgxrSourceRaster;out vec4 c;void main(){float a=step(4.,length(rmgxrSourceRaster-vec2(32)));c=vec4(0,0,0,a);}"));assert(maskProgram.link()&&maskProgram.bind());
 GLuint maskVao,maskVbo;gpu->glGenVertexArrays(1,&maskVao);gpu->glGenBuffers(1,&maskVbo);gpu->glBindVertexArray(maskVao);gpu->glBindBuffer(GL_ARRAY_BUFFER,maskVbo);const float maskQuad[]{16,16,0,1,48,16,0,1,16,48,0,1,48,48,0,1};gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(maskQuad),maskQuad,GL_STATIC_DRAW);gpu->glEnableVertexAttribArray(0);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,16,nullptr);
 gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo[2]);gpu->glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);pending.mask=true;unsigned maskCalls=0;auto maskDraw=[&]{++maskCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);};
 assert(!DrawModelMask(maskProgram.programId(),maskDraw,true,0)&&maskCalls==0);assert(DrawModelMask(maskProgram.programId(),maskDraw,false,0)&&maskCalls==3);assert(gModelMaskStage.masked);
 for(auto eye:gEyeFramebuffers[0]){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,eye);unsigned char pixel[4];gpu->glReadPixels(2,2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]==0&&pixel[1]==0&&pixel[2]==0);gpu->glReadPixels(32,32,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]+pixel[1]>200);float z;gpu->glReadPixels(32,32,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-.7f)<.0001f);}
 GLint maskNative;gpu->glGetUniformiv(maskProgram.programId(),gpu->glGetUniformLocation(maskProgram.programId(),"uRMGXRNativeCameraEnabled"),&maskNative);assert(maskNative==0);assert(gpu->glIsEnabled(GL_SCISSOR_TEST)&&gpu->glIsEnabled(GL_DEPTH_TEST));
 ++gDirectSerial;assert(!DrawModelMask(maskProgram.programId(),maskDraw,false,0)&&maskCalls==3);--gDirectSerial;
 // Actual 5x source storage exceeds the retired 2048 dimension cap.
 VI.width=640;VI.height=480;fb.m_scale=5;
 gpu->glBindTexture(GL_TEXTURE_2D,textures[2]);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,3200,2400,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gpu->glBindRenderbuffer(GL_RENDERBUFFER,depth[2]);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,3200,2400);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
 auto largeSource=[&]{++calls;gpu->glDisable(GL_SCISSOR_TEST);gpu->glClearColor(0,0,1,1);gpu->glClear(GL_COLOR_BUFFER_BIT);gpu->glEnable(GL_SCISSOR_TEST);};
 pending.Reset();pending.Observe(7,640,480,{0,120,640,300},true,false);assert(pending.Observe(7,640,480,{0,120,640,300},false,true));assert(CaptureModelCard(largeSource,false,0)&&calls==2);assert(gModelCardWidth==3200&&gModelCardHeight==900);
 gSP.viewport.vscale[0]=230;gSP.viewport.vscale[1]=90;gSP.viewport.vtrans[0]=320;gSP.viewport.vtrans[1]=210;AttachModelCard(params,native);assert(!gModelCardReady&&gDirectPairs==3);
 for(auto eye:gEyeFramebuffers[0]){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,eye);unsigned char pixel[4];gpu->glReadPixels(32,32,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]==0&&pixel[1]==0&&pixel[2]==255);}
 assert(gpu->glGetError()==GL_NO_ERROR);DestroyModelCard();std::cout<<"Model backdrop GPU PASS: source once, cropped composed pixels, both-eye source viewport/orientation, preserved depth and GL state\n";
}
