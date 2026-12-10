#include "RMGXRCylindricalSky.h"
#include "RMGXREnvironmentMesh.h"
#include "RMGXRMixedRasterSky.h"
#include "RMGXRUniformLocations.h"
#include "RMGXRInspectorRoutes.h"
#include <QGuiApplication>
#include <QImage>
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
GLint UniformLocation(GLint p,rmgxr::uniform_locations::Slot slot){return gpu->glGetUniformLocation(p,rmgxr::uniform_locations::Names[unsigned(slot)]);}

void ResetStereoPass(GLint p){gpu->glUniform1i(gpu->glGetUniformLocation(p,"uRMGXRNativeCameraEnabled"),0);gpu->glUniform1i(gpu->glGetUniformLocation(p,"uRMGXRDirectProjectionEnabled"),0);gpu->glUniform1i(gpu->glGetUniformLocation(p,"uRMGXRScreenDepth"),0);}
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

namespace environment_mesh=rmgxr::environment_mesh;
const std::array<rmgxr::cylindrical_sky::Point,3>*gCylindricalCapTriangle=nullptr;
const std::array<rmgxr::mixed_raster::LiveVertex,6>*gCylindricalCapSample=nullptr;
camera::Matrix gEnvironmentDmaInverse{};
#define glDepthRangef gpu->glDepthRangef
#include "fixtures/uniform_write_bridge.h"
#include "NativeCylindricalCap.inl"
#undef glDepthRangef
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
#undef glReadPixels
#undef glReadBuffer
#undef glDepthFunc
#undef glCopyTexSubImage2D
#undef glGenBuffers
#undef glDeleteBuffers
#undef glBufferData
#undef glEnableVertexAttribArray
#undef glVertexAttribPointer
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat format;format.setVersion(3,3);format.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(format);surface.create();QOpenGLContext context;context.setFormat(format);assert(context.create()&&context.makeCurrent(&surface));gpu=context.extraFunctions();gpu->initializeOpenGLFunctions();
 _putenv_s("RMG_XR_DIRECT_EYES","1");
 QOpenGLShaderProgram material;const auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;layout(location=1)in vec4 aColor;layout(location=2)in vec2 aUV;out vec2 uv;out vec4 tint;void main(){gl_Position=aPosition;uv=aUV;tint=aColor;}");assert(material.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(material.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nuniform sampler2D image;in vec2 uv;in vec4 tint;out vec4 color;void main(){color=texture(image,uv)*tint;}"));assert(material.link());
 GLuint fb[3],textures[3],depth[3];gpu->glGenFramebuffers(3,fb);gpu->glGenTextures(3,textures);gpu->glGenRenderbuffers(3,depth);
 for(unsigned i=0;i<3;++i){gpu->glBindTexture(GL_TEXTURE_2D,textures[i]);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,129,97,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fb[i]);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,textures[i],0);gpu->glBindRenderbuffer(GL_RENDERBUFFER,depth[i]);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,129,97);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth[i]);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);}
 gEyeFramebuffers[0]={fb[0],fb[1]};const GLuint source=fb[2];
 auto clear=[&](GLuint f,bool mark){gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,f);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glColorMask(1,1,1,1);gpu->glClearColor(0,0,0,1);gpu->glClearDepthf(1);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);if(mark){gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(61,45,7,7);gpu->glClearColor(1,0,0,1);gpu->glClearDepthf(.35f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);gpu->glDisable(GL_SCISSOR_TEST);}};
 auto read=[&](GLuint f){GLint old=0;gpu->glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&old);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);std::vector<unsigned char>out(129*97*4);gpu->glReadPixels(0,0,129,97,GL_RGBA,GL_UNSIGNED_BYTE,out.data());gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,old);return out;};
 auto readDepth=[&](GLuint f){GLint old=0;gpu->glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&old);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);std::vector<float>out(129*97);gpu->glReadPixels(0,0,129,97,GL_DEPTH_COMPONENT,GL_FLOAT,out.data());gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,old);return out;};
 clear(source,true);const auto sourceColor=read(source);const auto sourceDepth=readDepth(source);
 GLuint image;gpu->glGenTextures(1,&image);gpu->glActiveTexture(GL_TEXTURE0);gpu->glBindTexture(GL_TEXTURE_2D,image);const unsigned char blue[4]={60,100,220,255};gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,blue);gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 const camera::Matrix p{0,0,1.00244141f,1,0,-2.41419983f,0,0,-1.81065369f,0,0,0,0,0,-60.0733185f,0};
 const camera::Matrix c{.736434519f,0,.915774047f,.913543701f,0,1.44849777f,0,0,1.65411127f,0,-.407716006f,-.406723022f,0,48.2839966f,-60.0733185f,0};
 rmgxr::cylindrical_sky::Frame frame;assert(frame.Read(p,c));gEnvironmentDmaInverse=frame.inverse;
 camera::Matrix lens{};lens[0]=lens[5]=1;lens[10]=-1.002f;lens[11]=-1;lens[14]=-.2f;
 auto queue=[&]{
  ResetCylindricalCapFrame();
  for(unsigned side=0;side<20;++side){std::array<rmgxr::cylindrical_sky::Point,6>points{};const unsigned ids[6]={0,1,2,2,1,3};
   for(unsigned i=0;i<6;++i){unsigned id=ids[i];float a=(side+id%2)*6.28318530718f/20;float q[4]={std::round(180*std::cos(a)),56.f+(id/2)*103.f,std::round(180*std::sin(a)),1};for(unsigned r=0;r<4;++r)for(unsigned k=0;k<4;++k)points[i][r]+=c[k*4+r]*q[k];}
   std::array<rmgxr::cylindrical_sky::Point,3>triangle{};std::array<unsigned,2>edge{};assert(frame.Quad(points)&&frame.Cap(points,c,triangle,edge));
   std::array<rmgxr::mixed_raster::LiveVertex,6>sample{};const float xy[6][2]={{-1,-1},{1,-1},{-1,1},{-1,1},{1,-1},{1,1}};for(unsigned i=0;i<6;++i){sample[i].position[0]=xy[i][0];sample[i].position[1]=xy[i][1];sample[i].position[3]=1;sample[i].uv[0]=sample[i].uv[1]=.5f;for(auto&v:sample[i].color)v=1;}
   gCylindricalCapTriangle=&triangle;gCylindricalCapSample=&sample;gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,source);material.bind();gpu->glBindTexture(GL_TEXTURE_2D,image);gpu->glUniform1i(material.uniformLocation("image"),0);QueueCylindricalCap(material.programId());
  }
  assert(gCylinderCapColor&&gCylinderCapMesh.size()==60);gCylindricalCapTriangle=nullptr;gCylindricalCapSample=nullptr;
 };
 for(float pitch:{0.f,-.785398163f,-1.570796327f})for(float yaw:{0.f,1.57f,3.14f,4.71f}){
  for(unsigned eye=0;eye<2;++eye)clear(fb[eye],true);const auto beforeDepth=readDepth(fb[0]);
  queue();camera::Matrix rotation{},turn{};rotation[0]=rotation[15]=1;rotation[5]=rotation[10]=std::cos(pitch);rotation[6]=std::sin(pitch);rotation[9]=-std::sin(pitch);turn[0]=turn[10]=std::cos(yaw);turn[2]=-std::sin(yaw);turn[8]=std::sin(yaw);turn[5]=turn[15]=1;
  for(unsigned eye=0;eye<2;++eye){auto view=camera::Multiply(rotation,turn);view[12]=eye?30:-30;view[13]=9;view[14]=7;gNativeClipFromGameView[eye]=camera::Multiply(lens,view);}
  gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,source);gpu->glViewport(2,3,120,90);gpu->glEnable(GL_CULL_FACE);gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(2,3,120,90);gpu->glDepthFunc(GL_LESS);gpu->glDepthRangef(.2f,.7f);gpu->glDepthMask(GL_TRUE);material.bind();FlushCylindricalCap();
  auto left=read(fb[0]);assert(left==read(fb[1])&&readDepth(fb[0])==beforeDepth&&readDepth(fb[1])==beforeDepth);assert(read(source)==sourceColor&&readDepth(source)==sourceDepth);
  const unsigned center=(48*129+64)*4;assert(left[center]==255&&left[center+1]==0);unsigned filled=0;for(unsigned i=0;i<left.size();i+=4)if(left[i]==60&&left[i+1]==100&&left[i+2]==220)++filled;assert(filled>1000);if(pitch<-1.5f)assert(filled==129*97-49);
  GLfloat range[2];gpu->glGetFloatv(GL_DEPTH_RANGE,range);assert(std::abs(range[0]-.2f)<1e-6&&std::abs(range[1]-.7f)<1e-6);GLint value=0;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&value);assert(value==GLint(source));gpu->glGetIntegerv(GL_CURRENT_PROGRAM,&value);assert(value==GLint(material.programId()));gpu->glGetIntegerv(GL_DEPTH_FUNC,&value);assert(value==GL_LESS);GLboolean mask;gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);assert(mask);assert(gpu->glIsEnabled(GL_CULL_FACE)&&gpu->glIsEnabled(GL_SCISSOR_TEST));
  if(pitch<-1.5f&&yaw==0){QImage screenshot(left.data(),129,97,QImage::Format_RGBA8888);screenshot.flipped(Qt::Vertical).save("Tests/XR/results/cylinder-zenith.png");}
 }
 clear(fb[0],false);auto empty=read(fb[0]);ResetCylindricalCapFrame();FlushCylindricalCap();assert(read(fb[0])==empty);assert(gpu->glGetError()==GL_NO_ERROR);DestroyCylindricalCap();
 std::cout<<"Cylindrical zenith GPU PASS: actual production1x1live material capture +20radial rim triangles,12pitch/yaw views; zenith fully colored/no pole texture rays; near world/source/depth/state preserved, identical eyes under translation; no prior-frame fill. Captured P/C with synthetic panels.\n";
}
