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
#include <cstdio>
#include <fstream>
#include "gSP.h"
#include "VI.h"
#include "N64.h"
#include "RMGXRNativeSkyMath.h"
#include "RMGXRTiledPanorama.h"
#include "RMGXRPerfTiming.h"
gSPInfo gSP{};gDPInfo gDP{};u8*RDRAM=nullptr;u8*HEADER=nullptr;u32 RDRAMSize=0;
namespace sky=rmgxr::sky;
QOpenGLExtraFunctions*gpu=nullptr;
unsigned canvasLocationQueries=0,canvasAllocations=0,canvasChecks=0;
GLint CountCanvasLocation(GLuint p,const char*n){if(std::string(n)=="canvas"||std::string(n)=="canvasDomain"||std::string(n)=="canvasLens"||std::string(n)=="rays")++canvasLocationQueries;return gpu->glGetUniformLocation(p,n);}
void CountCanvasStorage(GLenum target,GLint level,GLint format,GLsizei width,GLsizei height,GLint border,GLenum pixelFormat,GLenum type,const void*data){++canvasAllocations;gpu->glTexImage2D(target,level,format,width,height,border,pixelFormat,type,data);}
GLenum CountCanvasCheck(GLenum target){++canvasChecks;return gpu->glCheckFramebufferStatus(target);}
bool failCanvasFboOnce=false;
void GenCanvasFbo(GLsizei n,GLuint*ids){if(failCanvasFboOnce){for(GLsizei i=0;i<n;++i)ids[i]=0;failCanvasFboOnce=false;}else gpu->glGenFramebuffers(n,ids);}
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
#include "fixtures/uniform_write_bridge.h"
#define glGenBuffers gpu->glGenBuffers
#define glDeleteBuffers gpu->glDeleteBuffers
#define glBufferData gpu->glBufferData
#define glEnableVertexAttribArray gpu->glEnableVertexAttribArray
#define glVertexAttribPointer gpu->glVertexAttribPointer
#include "NativeEnvironmentCanvas.inl"
#include "RMGXRProjectiveSky.h"
rmgxr::projective_sky::Plane gProjectiveSkyPlane;
#define glDepthFunc gpu->glDepthFunc
#include "NativeProjectiveSky.inl"
#undef glDepthFunc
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
#undef glBlendFuncSeparate
#undef glBlendEquationSeparate


#undef glGenBuffers
#undef glDeleteBuffers
#undef glBufferData
#undef glEnableVertexAttribArray
#undef glVertexAttribPointer
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat format;format.setVersion(3,3);format.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(format);surface.create();QOpenGLContext context;context.setFormat(format);assert(context.create()&&context.makeCurrent(&surface));gpu=context.extraFunctions();gpu->initializeOpenGLFunctions();_putenv_s("RMG_XR_DIRECT_EYES","1");
 QOpenGLShaderProgram program;
 const auto vertex=rmgxr::DirectProjectionVertex(R"(#version 330 core
 layout(location=0)in vec4 aPosition;layout(location=1)in vec4 aColor;layout(location=2)in vec2 aTexCoord;layout(location=4)in vec4 aModify;
 out vec2 uv;out vec4 shade;
 void main(){gl_Position=aPosition;if(aModify.x!=0.0)gl_Position.xy*=gl_Position.w;if(aModify.y!=0.0)gl_Position.z*=gl_Position.w;gl_Position.xy=gl_Position.xy/320.0-gl_Position.ww;uv=aTexCoord;shade=aColor;}
 )");
 assert(program.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));
 assert(program.addShaderFromSourceCode(QOpenGLShader::Fragment,R"(#version 330 core
 in vec2 uv;in vec4 shade;out vec4 fragColor;void main(){fragColor=vec4(fract(uv*.0625),shade.b,1);}
 )"));assert(program.link()&&program.bind());
 const auto target=[&]{GLuint f,t,d;gpu->glGenFramebuffers(1,&f);gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,f);gpu->glGenTextures(1,&t);gpu->glBindTexture(GL_TEXTURE_2D,t);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,129,97,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gpu->glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t,0);gpu->glGenRenderbuffers(1,&d);gpu->glBindRenderbuffer(GL_RENDERBUFFER,d);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,129,97);gpu->glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,d);assert(gpu->glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);return f;};
 const GLuint desktop=target();for(auto&f:gEyeFramebuffers[0])f=target();
 const auto clear=[&](GLuint f){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glColorMask(1,1,1,1);gpu->glClearColor(.1,.2,.3,1);gpu->glClearDepthf(.35);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);};
 const auto read=[&](GLuint f){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);std::vector<unsigned char>p(129*97*4);gpu->glReadPixels(0,0,129,97,GL_RGBA,GL_UNSIGNED_BYTE,p.data());float depth=0;gpu->glReadPixels(64,48,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(std::abs(depth-.35f)<.00001);return p;};
 clear(desktop);const auto before=read(desktop);
 VI.width=320;VI.height=240;camera::Matrix projection{};projection[0]=projection[5]=1;projection[10]=-1.002;projection[11]=-1;projection[14]=-.2;std::copy(projection.begin(),projection.end(),&gSP.matrix.projection[0][0]);
 gProjectiveSkyPlane.q={0,.2,.3};gProjectiveSkyPlane.s={3,2,1};gProjectiveSkyPlane.t={-1,4,2};gProjectiveSkyPlane.lo={.1,.2,.3};gProjectiveSkyPlane.hi={.8,.8,.8};gProjectiveSkyPlane.intercept={.2,.3,.4};
 GLuint vao,buffer;gpu->glGenVertexArrays(1,&vao);gpu->glGenBuffers(1,&buffer);
 unsigned checked=0;
 for(unsigned mode:{0U,1U}){
  gProjectiveSkyPlane.pieces.reset();if(mode){auto pieces=std::make_shared<rmgxr::projective_sky::Pieces>();pieces->field={static_cast<const rmgxr::projective_sky::Field&>(gProjectiveSkyPlane),static_cast<const rmgxr::projective_sky::Field&>(gProjectiveSkyPlane)};pieces->seam={1,1,0};pieces->field[1].q[0]+=.002;pieces->field[1].q[1]+=.002;pieces->field[1].s[0]+=.2;pieces->field[1].s[1]+=.2;pieces->field[1].t[0]-=.3;pieces->field[1].t[1]-=.3;gProjectiveSkyPlane.pieces=pieces;}
 for(float pitch:{0.f,.5f,1.3f,1.57079633f,-.7f}){
  camera::Matrix view{};view[0]=view[15]=1;view[5]=view[10]=std::cos(pitch);view[6]=std::sin(pitch);view[9]=-std::sin(pitch);
  for(unsigned eye=0;eye<2;++eye){auto moved=view;moved[12]=eye?5:-5;moved[13]=4;moved[14]=3;gNativeClipFromGameView[eye]=camera::Multiply(projection,moved);clear(gEyeFramebuffers[0][eye]);}
  gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,desktop);gpu->glBindVertexArray(vao);gpu->glBindBuffer(GL_ARRAY_BUFFER,buffer);gpu->glViewport(3,4,29,31);gpu->glEnable(GL_DEPTH_TEST);gpu->glEnable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glColorMask(GL_FALSE,GL_TRUE,GL_FALSE,GL_TRUE);program.bind();
  assert(DrawProjectiveSky(program.programId()));GLint actual=0;gpu->glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&actual);assert(GLuint(actual)==buffer);gpu->glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&actual);assert(GLuint(actual)==vao);gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&actual);assert(GLuint(actual)==desktop);assert(gpu->glIsEnabled(GL_DEPTH_TEST)&&gpu->glIsEnabled(GL_SCISSOR_TEST));GLboolean depth=0,mask[4];gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&depth);gpu->glGetBooleanv(GL_COLOR_WRITEMASK,mask);assert(depth&&mask[0]==0&&mask[1]&&mask[2]==0&&mask[3]);
  const auto left=read(gEyeFramebuffers[0][0]),right=read(gEyeFramebuffers[0][1]);assert(left==right);assert(read(desktop)==before);
  // Independent per-pixel projective oracle, including a view through zenith.
  sky::RayMatrix rays;assert(sky::Unproject(gNativeClipFromGameView[0],rays));
  for(int y=10;y<90;y+=11)for(int x=10;x<120;x+=13){const double nx=2.*(x+.5)/129-1,ny=2.*(y+.5)/97-1;const rmgxr::projective_sky::V3 d{rays[0]*nx+rays[4]*ny+rays[8],rays[1]*nx+rays[5]*ny+rays[9],rays[2]*nx+rays[6]*ny+rays[10]},h{d[0],d[1],-d[2]};const auto&field=gProjectiveSkyPlane.pieces?gProjectiveSkyPlane.pieces->field[rmgxr::projective_sky::Dot(gProjectiveSkyPlane.pieces->seam,h)>=0?0:1]:static_cast<const rmgxr::projective_sky::Field&>(gProjectiveSkyPlane);const double q=rmgxr::projective_sky::Dot(field.q,h);if(q<.01)continue;double u=rmgxr::projective_sky::Dot(field.s,h)/q*.0625,v=rmgxr::projective_sky::Dot(field.t,h)/q*.0625;u-=std::floor(u);v-=std::floor(v);const auto i=(y*129+x)*4;assert(std::abs(left[i]/255.-u)<.015);assert(std::abs(left[i+1]/255.-v)<.015);++checked;}
 }
 }
 assert(checked>400&&gDirectPairs==10);DestroyProjectiveSky();assert(!gProjectiveSkyVao&&!gProjectiveSkyVbo);std::cout<<"Projective sky GPU PASS: "<<checked<<" analytic single/piecewise UV samples, seam and zenith, IPD/translation invariance, GL state and eye depth, unchanged desktop\n";
}
