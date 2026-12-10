#include "RMGXRUniformLocations.h"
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
gSPInfo gSP{};gDPInfo gDP{};u8*RDRAM=nullptr;u8*HEADER=nullptr;u32 RDRAMSize=0;
namespace sky=rmgxr::sky;
QOpenGLExtraFunctions*gpu=nullptr;
GLuint gHudFramebuffer=0;uint64_t gDirectHudDraws=0;
unsigned kEyeWidth=129,kEyeHeight=97,gRenderBank=0;
bool gNativeCamera=true,gExternalTargets=true,gSeenStereoGeometryThisFrame=false,gFrameHasDraws=false,available=true,clearPending=true;
uint64_t gDirectSerial=1,gDirectPairs=0;int ensures=0;
std::array<std::array<GLuint,2>,1>gEyeFramebuffers{};
std::array<sky::Matrix,2>gNativeClipFromGameView{};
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
#include "RMGXR2DSemantics.h"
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
#include "NativeSkyState.inl"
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
#define glClearDepth gpu->glClearDepthf
#include "NativeSourceDepthClear.inl"
#undef glClearDepth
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
 QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(fmt);surface.create();QOpenGLContext ctx;ctx.setFormat(fmt);assert(ctx.create()&&ctx.makeCurrent(&surface));gpu=ctx.extraFunctions();gpu->initializeOpenGLFunctions();_putenv_s("RMG_XR_DIRECT_EYES","1");VI.width=320;VI.height=236;clearPending=false;
 GLuint fbo[3],tex[3],depth[3];gpu->glGenFramebuffers(3,fbo);gpu->glGenTextures(3,tex);gpu->glGenRenderbuffers(3,depth);
 for(int i=0;i<3;++i){gpu->glBindTexture(GL_TEXTURE_2D,tex[i]);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,kEyeWidth,kEyeHeight,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[i]);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[i],0);gpu->glBindRenderbuffer(GL_RENDERBUFFER,depth[i]);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,kEyeWidth,kEyeHeight);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth[i]);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);gpu->glClearColor(1,1,1,1);gpu->glClearDepthf(.7);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
 gEyeFramebuffers[0]={fbo[0],fbo[1]};QOpenGLShaderProgram p;auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nuniform float sourceDepth;void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(p*2.0-1.0,sourceDepth,1);}");assert(p.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(p.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nuniform vec4 sourceColor;out vec4 c;void main(){c=sourceColor;}"));assert(p.link()&&p.bind());p.setUniformValue("sourceColor",QVector4D(0,0,0,.5));GLuint vao;gpu->glGenVertexArrays(1,&vao);gpu->glBindVertexArray(vao);
 gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(5,6,70,50);gpu->glScissor(10,11,2,2);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);gpu->glEnable(GL_SCISSOR_TEST);gpu->glEnable(GL_CULL_FACE);gpu->glEnable(GL_BLEND);gpu->glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
 std::vector<GLint>targets;auto draw=[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);targets.push_back(f);gpu->glDrawArrays(GL_TRIANGLES,0,3);};DrawEyeVeil(p.programId(),draw,true,0);assert(targets.size()==3&&targets[0]==GLint(fbo[0])&&targets[1]==GLint(fbo[1])&&targets[2]==GLint(fbo[2]));assert(gFrameHasDraws&&gDirectPairs==1);
 assert(gpu->glIsEnabled(GL_DEPTH_TEST)&&gpu->glIsEnabled(GL_SCISSOR_TEST)&&gpu->glIsEnabled(GL_CULL_FACE)&&gpu->glIsEnabled(GL_BLEND));GLboolean mask;gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);assert(mask);GLint vp[4];gpu->glGetIntegerv(GL_VIEWPORT,vp);assert(vp[0]==5&&vp[1]==6&&vp[2]==70&&vp[3]==50);
 for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);for(int x:{1,64,127})for(int y:{1,48,95}){unsigned char pixel[4];gpu->glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]>=126&&pixel[0]<=129);float z;gpu->glReadPixels(x,y,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-.7)<.0001);}}
 // Reuse the same live solid-draw path for an early opaque framebuffer base.
 // Sky color fills all eye corners while existing depth remains untouched;
 // a subsequent ordinary depth-tested foreground draw must still be visible.
 targets.clear();p.setUniformValue("sourceColor",QVector4D(.48f,.62f,.65f,1));
 gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);DrawEyeVeil(p.programId(),draw,true,0);
 assert(targets.size()==3);
 for(auto f:{fbo[0],fbo[1]}){
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);
  for(int x:{1,64,127})for(int y:{1,48,95}){unsigned char pixel[4];gpu->glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(std::abs(int(pixel[0])-122)<=1&&std::abs(int(pixel[1])-158)<=1&&std::abs(int(pixel[2])-166)<=1);float z;gpu->glReadPixels(x,y,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-.7)<.0001);}
  p.setUniformValue("sourceColor",QVector4D(0,1,0,1));gpu->glViewport(0,0,kEyeWidth,kEyeHeight);gpu->glDisable(GL_CULL_FACE);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LESS);gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(60,40,10,10);gpu->glDrawArrays(GL_TRIANGLES,0,3);
  unsigned char pixel[4];gpu->glReadPixels(64,44,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[1]==255&&pixel[0]==0);
  gpu->glReadPixels(1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(std::abs(int(pixel[0])-122)<=1);
 }
 std::cout<<"Opaque early color-base GPU PASS: full eye color, stored depth retained, subsequent depth-tested foreground visible\n";
 // A later source layer may be farther than an earlier already drawn pass.
 // Reproduce stale eye-depth occlusion, then execute the production reset.
 p.setUniformValue("sourceDepth",.8f);p.setUniformValue("sourceColor",QVector4D(1,0,0,1));
 for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glViewport(0,0,kEyeWidth,kEyeHeight);gpu->glScissor(60,40,10,10);gpu->glEnable(GL_SCISSOR_TEST);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthMask(GL_TRUE);gpu->glDrawArrays(GL_TRIANGLES,0,3);unsigned char pixel[4];gpu->glReadPixels(64,44,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[1]==255&&pixel[0]==0);}
 gpu->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo[2]);gpu->glViewport(5,6,70,50);gpu->glScissor(10,11,2,2);gpu->glDepthMask(GL_FALSE);gpu->glClearDepthf(.25);
 ClearEyeDepthFromSource();GLint restored;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&restored);assert(restored==GLint(fbo[2]));gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);assert(!mask&&gpu->glIsEnabled(GL_SCISSOR_TEST));float value;gpu->glGetFloatv(GL_DEPTH_CLEAR_VALUE,&value);assert(std::abs(value-.25)<.0001);gpu->glGetIntegerv(GL_VIEWPORT,vp);assert(vp[0]==5&&vp[1]==6&&vp[2]==70&&vp[3]==50);
 for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);unsigned char pixel[4];gpu->glReadPixels(64,44,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[1]==255&&pixel[0]==0);gpu->glReadPixels(1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(std::abs(int(pixel[0])-122)<=1);gpu->glReadPixels(64,44,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&value);assert(std::abs(value-1)<.0001);gpu->glViewport(0,0,kEyeWidth,kEyeHeight);gpu->glScissor(60,40,10,10);gpu->glDepthMask(GL_TRUE);gpu->glDrawArrays(GL_TRIANGLES,0,3);gpu->glReadPixels(64,44,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]==255&&pixel[1]==0);}
 // No target acquisition or GL mutation before first eye draw / in flat mode.
 gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gFrameHasDraws=false;ClearEyeDepthFromSource();gFrameHasDraws=true;gExternalTargets=false;ClearEyeDepthFromSource();gExternalTargets=true;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&restored);assert(restored==GLint(fbo[2]));
 std::cout<<"Source depth-layer reset GPU PASS: reproduced stale-depth obstruction; live reset preserves colors, restores GL state and admits later farther foreground in both eyes; no acquisition\n";
 // Actual capture: main292x214 VI, visible scissor2,0,290,216. The solid
 // rect is full-visible despite two-pixel side insets. Test the rectangle wrapper.
 VI.width=292;VI.height=214;gDP.scissor.ulx=2;gDP.scissor.uly=0;gDP.scissor.lrx=290;gDP.scissor.lry=216;
 QOpenGLShaderProgram inset;auto insetVertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aRectPosition;void main(){gl_Position=vec4(aRectPosition.xy/320.0-1.0,0,1);}");assert(inset.addShaderFromSourceCode(QOpenGLShader::Vertex,insetVertex.c_str()));assert(inset.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 fragColor;uniform float fade;void main(){fragColor=vec4(0,0,0,fade);}"));assert(inset.link()&&inset.bind());
 const float pixels[]={2,0,0,1,290,0,0,1,2,216,0,1,290,216,0,1};GLuint quad,vbo;gpu->glGenVertexArrays(1,&quad);gpu->glBindVertexArray(quad);gpu->glGenBuffers(1,&vbo);gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(pixels),pixels,GL_STATIC_DRAW);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);gpu->glEnableVertexAttribArray(0);
 for(float fade:{.5f,1.f}){
  for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(0,1,1,1);gpu->glClearDepthf(.6f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(3,4,100,80);gpu->glEnable(GL_DEPTH_TEST);gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(10,10,2,2);gpu->glEnable(GL_CULL_FACE);gpu->glEnable(GL_BLEND);gpu->glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);inset.setUniformValue("fade",fade);
  unsigned callbacks=0;auto drawInset=[&]{++callbacks;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);};DrawEyeVeil(inset.programId(),drawInset,false,0);assert(callbacks==3);
  for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);std::vector<unsigned char>image(kEyeWidth*kEyeHeight*4);gpu->glReadPixels(0,0,kEyeWidth,kEyeHeight,GL_RGBA,GL_UNSIGNED_BYTE,image.data());for(unsigned i=0;i<image.size();i+=4){assert(image[i]==0);assert(std::abs(int(image[i+1])-int(255*(1-fade)))<=1);assert(std::abs(int(image[i+2])-int(255*(1-fade)))<=1);}gpu->glReadPixels(64,44,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&value);assert(std::abs(value-.6f)<.0001f);}
 }
 // Captured320x240 source-near IA fade: texture-modulated alpha, visible
 // scissor14..306/230, world eye depth retained and one source callback.
 VI.width=320;VI.height=240;gDP.scissor.ulx=gDP.scissor.uly=14;gDP.scissor.lrx=306;gDP.scissor.lry=230;
 QOpenGLShaderProgram maskShader;auto maskVertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aRectPosition;out vec2 uv;void main(){uv=aRectPosition.xy/vec2(320,240)*.9375;gl_Position=vec4(aRectPosition.xy/320.0-1.0,.0122070312,1);}");assert(maskShader.addShaderFromSourceCode(QOpenGLShader::Vertex,maskVertex.c_str()));assert(maskShader.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nin vec2 uv;uniform sampler2D image;out vec4 fragColor;void main(){fragColor=vec4(0,0,0,texture(image,uv).r*.501960814);}"));assert(maskShader.link()&&maskShader.bind());
 const float maskVertices[]={0,0,0,1,320,0,0,1,0,240,0,1,320,240,0,1};gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(maskVertices),maskVertices,GL_STATIC_DRAW);
 GLuint maskTexture;gpu->glGenTextures(1,&maskTexture);gpu->glActiveTexture(GL_TEXTURE0);gpu->glBindTexture(GL_TEXTURE_2D,maskTexture);const unsigned char white[]={255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255};gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,white);gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);maskShader.setUniformValue("image",0);
 for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(0,1,1,1);gpu->glClearDepthf(.6f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
 gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(3,4,100,80);gpu->glEnable(GL_DEPTH_TEST);gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(10,10,2,2);gpu->glEnable(GL_CULL_FACE);unsigned maskCalls=0;DrawEyeVeil(maskShader.programId(),[&]{++maskCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0);assert(maskCalls==3);
 for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);std::vector<unsigned char>image(kEyeWidth*kEyeHeight*4);gpu->glReadPixels(0,0,kEyeWidth,kEyeHeight,GL_RGBA,GL_UNSIGNED_BYTE,image.data());for(unsigned i=0;i<image.size();i+=4){assert(image[i]==0);assert(std::abs(int(image[i+1])-127)<=1);assert(std::abs(int(image[i+2])-127)<=1);}gpu->glReadPixels(64,44,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&value);assert(std::abs(value-.6f)<.0001f);}gpu->glDeleteTextures(1,&maskTexture);assert(gpu->glGetError()==GL_NO_ERROR);
 // Source camera-origin mask: actual homogeneous W and letterboxed coverage.
 QOpenGLShaderProgram shade;auto shadeVertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aRectPosition;void main(){vec2 raster=aRectPosition.xy*vec2(160,-120)+aRectPosition.ww*vec2(160,120);gl_Position=vec4(raster/320.-aRectPosition.ww,aRectPosition.zw);}");assert(shade.addShaderFromSourceCode(QOpenGLShader::Vertex,shadeVertex.c_str()));assert(shade.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 c;void main(){c=vec4(0,0,0,.5);}"));assert(shade.link()&&shade.bind());
 gDP.scissor.ulx=0;gDP.scissor.uly=24;gDP.scissor.lrx=319;gDP.scissor.lry=216;
 const float shadeVertices[]={-50.9994049f,-45.8994598f,50.7186279f,50.9979248f,50.9994049f,-45.8994598f,50.7186279f,50.9979248f,-50.9994049f,45.8994598f,50.7186279f,50.9979248f,50.9994049f,45.8994598f,50.7186279f,50.9979248f};gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(shadeVertices),shadeVertices,GL_STATIC_DRAW);
 for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearColor(0,1,1,1);gpu->glClearDepthf(.6f);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
 gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[2]);gpu->glViewport(3,4,100,80);gpu->glEnable(GL_DEPTH_TEST);gpu->glEnable(GL_SCISSOR_TEST);gpu->glScissor(10,10,2,2);unsigned shadeCalls=0;DrawEyeVeil(shade.programId(),[&]{++shadeCalls;gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0);assert(shadeCalls==3);
 for(auto f:{fbo[0],fbo[1]}){gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);std::vector<unsigned char>pixels(kEyeWidth*kEyeHeight*4);gpu->glReadPixels(0,0,kEyeWidth,kEyeHeight,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());for(unsigned i=0;i<pixels.size();i+=4){if(!(pixels[i]==0&&std::abs(int(pixels[i+1])-128)<=1&&std::abs(int(pixels[i+2])-128)<=1)){std::cerr<<"shade pixel "<<i/4<<" rgba "<<int(pixels[i])<<","<<int(pixels[i+1])<<","<<int(pixels[i+2])<<","<<int(pixels[i+3])<<" error "<<gpu->glGetError()<<"\n";assert(false);}}gpu->glReadPixels(64,44,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&value);assert(std::abs(value-.6f)<.0001f);}
 std::cout<<"Homogeneous camera mask GPU PASS: visible scissor fills both whole eyes, source callback once and depth retained\n";
 std::cout<<"Source-near textured veil GPU PASS:captured320x240 quad/14px aperture/.50196 alpha, full eye coverage without finite plane, source once, depth retained\n";
 std::cout<<"Inset solid veil GPU PASS:captured292x214/216-line raster +2px scissor, all pixels/corners opaque black or single half-alpha fade, eye depth retained, three original callbacks\n";
 std::cout<<"Actual eye veil GPU PASS: both complete eyes/corners covered, single half-alpha blend without HUD doubling, depth unchanged, original once and exact GL depth/cull/scissor/viewport restore\n";
}
