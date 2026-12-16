#include "gDP.h"
#include "gSP.h"
#include "VI.h"
#include "GBI.h"
#include "RMGXRNativeOverlayPolicy.h"
gSPInfo gSP{};
gDPInfo gDP{};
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
#include "RMGXRDirectProjectionShader.h"
#include "RMGXRNativeHudShader.h"
#include "RMGXRDirectRasterMapping.h"
#include "RMGXRNativeCameraMath.h"
QOpenGLExtraFunctions* gpu=nullptr;
GLuint gHudFramebuffer=0;
unsigned gHudWidth=128,gHudHeight=96;
uint64_t gDirectHudDraws=0,gDirectSerial=1;
VIInfo VI = [] { VIInfo v{}; v.width=320; v.height=240; return v; }();
namespace camera=rmgxr::camera;
namespace raster_mapping=rmgxr::raster_mapping;
bool EnsureTargets(bool hud){assert(hud);return true;}
void ResetStereoPass(GLint p){rmgxr::uniform_locations::Local().SetInteger(unsigned(p),rmgxr::uniform_locations::Slot::DirectProjectionEnabled,0,[](unsigned id,const char*n){return gpu->glGetUniformLocation(id,n);},[](int l,int v){gpu->glUniform1i(l,v);});}
#define LOG(...) ((void)0)
#define glGetIntegerv gpu->glGetIntegerv
#define glGetBooleanv gpu->glGetBooleanv
#define glIsEnabled gpu->glIsEnabled
#define glGetUniformLocation gpu->glGetUniformLocation
#define glBindFramebuffer gpu->glBindFramebuffer
#define glViewport gpu->glViewport
#define glDisable gpu->glDisable
#define glEnable gpu->glEnable
#define glDepthMask gpu->glDepthMask
#define glBlendFuncSeparate gpu->glBlendFuncSeparate
#define glScissor gpu->glScissor
#define glUniform4fv gpu->glUniform4fv
#define glUniform1i gpu->glUniform1i
#include "fixtures/uniform_write_bridge.h"
#define glGetFloatv gpu->glGetFloatv
#define glColorMask gpu->glColorMask
#define glClearColor gpu->glClearColor
#define glClearDepth gpu->glClearDepthf
#define glClear gpu->glClear
#include "fixtures/native_hud_draw.h"
#undef glGetFloatv
#undef glColorMask
#undef glClearColor
#undef glClearDepth
#undef glClear
#undef glGetIntegerv
#undef glGetBooleanv
#undef glIsEnabled
#undef glGetUniformLocation
#undef glBindFramebuffer
#undef glViewport
#undef glDisable
#undef glEnable
#undef glDepthMask
#undef glBlendFuncSeparate
#undef glScissor
#undef glUniform4fv
#undef glUniform1i
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);
 QOffscreenSurface surface;surface.setFormat(fmt);surface.create();QOpenGLContext context;context.setFormat(fmt);
 assert(context.create()&&context.makeCurrent(&surface));gpu=context.extraFunctions();gpu->initializeOpenGLFunctions();
 _putenv_s("RMG_XR_DIRECT_EYES","1");QOpenGLShaderProgram p;
 const auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec2 pos;uniform float sourceDepth;void main(){gl_Position=vec4((pos-vec2(320.0))/320.0,sourceDepth,1);}");
 assert(p.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));
 const std::string fragment=R"GLSL(#version 330 core
#define lowp
layout(location=0,index=0)out vec4 fragColor;
layout(location=0,index=1)out vec4 fragColor1;
uniform sampler2D icon;uniform int solid;uniform vec4 solidColor;
uniform int uBlendAlphaMode;uniform int uCvgDest;
)GLSL"+std::string(rmgxr::hud_shader::Declaration())+R"GLSL(
void main(){
 vec4 clampedColor=solid!=0?solidColor:texture(icon,vec2((gl_FragCoord.x-56.0)/16.0,(gl_FragCoord.y-76.0)/16.0));
 float cvg=1.0;vec4 lastFragColor=vec4(0.0);
)GLSL"+std::string(rmgxr::hud_shader::Capture())+R"GLSL(
 // Model N64 coverage selection and premultiplied blender output before the
 // actual dual-source ShaderBlenderAlpha implementation extracted from source.
 clampedColor.a=cvg;fragColor=vec4(clampedColor.rgb*rmgxrHudColor.a,1.0);
)GLSL"+R"GLSL(if (uBlendAlphaMode != 2) {							
  lowp vec4 srcAlpha = vec4(cvg, cvg, 1.0, 0.0);		
  lowp vec4 dstFactorAlpha = vec4(1.0, 1.0, 0.0, 1.0);	
  if (uBlendAlphaMode == 0)							
    dstFactorAlpha[0] = 0.0;							
  fragColor1.a = dstFactorAlpha[uCvgDest];				
  fragColor.a = srcAlpha[uCvgDest] + lastFragColor.a * fragColor1.a;
} else fragColor.a = clampedColor.a;					
)GLSL"+std::string(rmgxr::hud_shader::Resolve())+"}\n";
 assert(p.addShaderFromSourceCode(QOpenGLShader::Fragment,fragment.c_str()));assert(p.link()&&p.bind());p.setUniformValue("uBlendAlphaMode",0);p.setUniformValue("uCvgDest",0);
 GLuint hudDepth=0;gpu->glGenRenderbuffers(1,&hudDepth);gpu->glBindRenderbuffer(GL_RENDERBUFFER,hudDepth);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,128,96);
 GLuint fbo[2],tex[2];gpu->glGenFramebuffers(2,fbo);gpu->glGenTextures(2,tex);
 for(int i=0;i<2;++i){gpu->glBindTexture(GL_TEXTURE_2D,tex[i]);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,128,96,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[i]);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[i],0);if(i==0)gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,hudDepth);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
  gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT);}
 gHudFramebuffer=fbo[0];gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);
 GLuint vao,vbo;gpu->glGenVertexArrays(1,&vao);gpu->glBindVertexArray(vao);gpu->glGenBuffers(1,&vbo);gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);
 GLuint icon=0;gpu->glGenTextures(1,&icon);gpu->glActiveTexture(GL_TEXTURE0);gpu->glBindTexture(GL_TEXTURE_2D,icon);
 std::vector<unsigned char>rgba(16*16*4,0);for(int y=4;y<12;++y)for(int x=4;x<12;++x){auto at=(y*16+x)*4;rgba[at]=255;rgba[at+3]=128;}
 gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,16,16,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);gpu->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);p.setUniformValue("icon",0);
 const float vertices[]={140,10,180,10,140,50,180,50};gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);gpu->glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,nullptr);gpu->glEnableVertexAttribArray(0);
 gpu->glViewport(0,0,128,96);gpu->glScissor(0,0,128,96);gpu->glEnable(GL_SCISSOR_TEST);gpu->glEnable(GL_DEPTH_TEST);gpu->glEnable(GL_CULL_FACE);gpu->glDisable(GL_BLEND);gpu->glDepthMask(GL_TRUE);
 gpu->glBlendFuncSeparate(GL_ONE,GL_ZERO,GL_ONE,GL_ZERO);
 std::vector<GLint> targets;
 DrawHud(p.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);targets.push_back(f);gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true);
 assert((targets==std::vector<GLint>{GLint(fbo[0]),GLint(fbo[1])})&&gDirectHudDraws==1);
 assert(gpu->glIsEnabled(GL_DEPTH_TEST)&&gpu->glIsEnabled(GL_CULL_FACE)&&gpu->glIsEnabled(GL_SCISSOR_TEST)&&!gpu->glIsEnabled(GL_BLEND));
 GLint value;gpu->glGetIntegerv(GL_BLEND_SRC_RGB,&value);assert(value==GL_ONE);gpu->glGetIntegerv(GL_BLEND_DST_ALPHA,&value);assert(value==GL_ZERO);
 GLboolean mask;gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);assert(mask);
 GLint viewport[4];gpu->glGetIntegerv(GL_VIEWPORT,viewport);assert(viewport[2]==128&&viewport[3]==96);
 gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);unsigned char pixel[4];gpu->glReadPixels(64,84,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
 assert(pixel[0]>=127&&pixel[0]<=129&&pixel[1]==0&&pixel[2]==0&&pixel[3]>=127&&pixel[3]<=129);
 gpu->glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[3]==0);
 gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(64,84,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]==0);
 gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(57,77,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[3]==0);

 GLint hudPass=9;gpu->glGetUniformiv(p.programId(),gpu->glGetUniformLocation(p.programId(),"uRMGXRHudPass"),&hudPass);assert(hudPass==0);
 auto clear=[&]{gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);};
 auto draw=[&](bool hud){DrawHud(p.programId(),[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,1,hud);};
 auto read=[&](int x,int y){std::array<unsigned char,4>v{};gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,v.data());return v;};
 // Default pass deliberately preserves the original coverage alpha: this is
 // the regression's black rectangle, reproduced with the actual blender code.
 clear();draw(false);assert(read(57,77)[3]==255);
 clear();draw(true);assert(read(57,77)[3]==0);assert(read(64,84)[0]>=127&&read(64,84)[0]<=129);
 // Opaque black icon details remain opaque; no RGB color-key removal.
 for(int y=4;y<12;++y)for(int x=4;x<12;++x){auto at=(y*16+x)*4;rgba[at]=0;rgba[at+3]=255;}
 gpu->glBindTexture(GL_TEXTURE_2D,icon);gpu->glTexSubImage2D(GL_TEXTURE_2D,0,0,0,16,16,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());clear();draw(true);auto black=read(64,84);assert(black[0]==0&&black[3]==255&&read(57,77)[3]==0);
 // The full-screen pause background is authored at alpha 140/255, not 1.
 const float full[]={0,0,320,0,0,240,320,240};gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(full),full,GL_STATIC_DRAW);
 p.setUniformValue("solid",1);gpu->glUniform4f(gpu->glGetUniformLocation(p.programId(),"solidColor"),0,0,0,140.f/255);clear();draw(true);auto shade=read(64,40);assert(shade[0]==0&&shade[3]>=139&&shade[3]<=141);
 gpu->glGetUniformiv(p.programId(),gpu->glGetUniformLocation(p.programId(),"uRMGXRHudPass"),&hudPass);assert(hudPass==0);
 assert(gpu->glGetError()==GL_NO_ERROR);
 // Original depth-backed HUD draws can intentionally reject later black
 // layers at equal depth. Painter-only HUD reproduces the missing background.
 p.bind();p.setUniformValue("solid",1);const float whole[]={0,0,320,0,0,240,320,240};
 gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(whole),whole,GL_STATIC_DRAW);
 auto depthSequence=[&](bool retain){
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glDepthMask(GL_TRUE);gpu->glClearDepthf(1);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glViewport(0,0,128,96);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LESS);gpu->glDepthMask(GL_TRUE);gpu->glDisable(GL_SCISSOR_TEST);
  p.setUniformValue("sourceDepth",.2f);p.setUniformValue("solidColor",QVector4D(.1,.6,.2,1));DrawHud(p.programId(),[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,retain);
  p.setUniformValue("solidColor",QVector4D(0,0,0,1));DrawHud(p.programId(),[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,retain);
  gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);unsigned char px[4];gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);if(retain)assert(px[1]>=152&&px[1]<=154);else assert(px[1]==0);
  if(retain){p.setUniformValue("sourceDepth",0.f);p.setUniformValue("solidColor",QVector4D(1,1,1,1));DrawHud(p.programId(),[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0,true,true);gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(64,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);assert(px[0]==255&&px[1]==255&&px[2]==255);}
 };
 depthSequence(false);depthSequence(true);
 std::cout<<"HUD source-depth GPU PASS: reproduced black overwrite without depth; equal-depth black rejected with original LESS, nearer text visible, alpha unchanged\n";
 std::cout<<"Actual combiner coverage-alpha + DrawHud GPU PASS: reproduced opaque border with pass OFF, transparent border ON, original black ink retained, pause alpha 140 retained, uniform reset before desktop; icon detail retained, icon border transparent, whole HUD outside icon transparent; transparent background, premultiplied half-alpha, original desktop draw, exact depth/cull/blend/viewport restoration\n";
}
