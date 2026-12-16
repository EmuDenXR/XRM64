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
#include "RMGXRDirectRasterMapping.h"
#include "RMGXRNativeCameraMath.h"
QOpenGLExtraFunctions* gpu=nullptr;
GLuint gHudFramebuffer=0;
unsigned gHudWidth=128,gHudHeight=96;
uint64_t gDirectHudDraws=0,gDirectSerial=1;
VIInfo VI = [] { VIInfo v{}; v.width=320; v.height=236; return v; }();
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
 const auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec2 pos;void main(){vec2 raw=vec2((pos.x-160.0)/160.0,1.0-pos.y/120.0);gl_Position=vec4(raw*vec2(.5,-.375)+vec2(-.5,-.625),0,1)*30.0;}");
 assert(p.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));
 assert(p.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 color;void main(){color=vec4(1,0,0,.5);}"));assert(p.link()&&p.bind());
 GLuint fbo[2],tex[2];gpu->glGenFramebuffers(2,fbo);gpu->glGenTextures(2,tex);
 for(int i=0;i<2;++i){gpu->glBindTexture(GL_TEXTURE_2D,tex[i]);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,128,96,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
  gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[i]);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[i],0);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
  gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT);}
 gHudFramebuffer=fbo[0];gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);
 GLuint vao,vbo;gpu->glGenVertexArrays(1,&vao);gpu->glBindVertexArray(vao);gpu->glGenBuffers(1,&vbo);gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);
 const float vertices[]={22,28,298,28,160,96};gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);gpu->glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,nullptr);gpu->glEnableVertexAttribArray(0);
 gpu->glViewport(0,0,128,96);gpu->glScissor(0,0,128,96);gpu->glEnable(GL_SCISSOR_TEST);gpu->glEnable(GL_DEPTH_TEST);gpu->glEnable(GL_CULL_FACE);gpu->glDisable(GL_BLEND);gpu->glDepthMask(GL_TRUE);
 gpu->glBlendFuncSeparate(GL_ONE,GL_ZERO,GL_ONE,GL_ZERO);
 std::vector<GLint> targets;
 DrawHud(p.programId(),[&]{GLint f;gpu->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&f);targets.push_back(f);gpu->glDrawArrays(GL_TRIANGLES,0,3);},false,0);
 assert((targets==std::vector<GLint>{GLint(fbo[0]),GLint(fbo[1])})&&gDirectHudDraws==1);
 assert(gpu->glIsEnabled(GL_DEPTH_TEST)&&gpu->glIsEnabled(GL_CULL_FACE)&&gpu->glIsEnabled(GL_SCISSOR_TEST)&&!gpu->glIsEnabled(GL_BLEND));
 GLint value;gpu->glGetIntegerv(GL_BLEND_SRC_RGB,&value);assert(value==GL_ONE);gpu->glGetIntegerv(GL_BLEND_DST_ALPHA,&value);assert(value==GL_ZERO);
 GLboolean mask;gpu->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);assert(mask);
 GLint viewport[4];gpu->glGetIntegerv(GL_VIEWPORT,viewport);assert(viewport[2]==128&&viewport[3]==96);
 gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);unsigned char pixel[4];gpu->glReadPixels(64,72,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
 assert(pixel[0]>=127&&pixel[0]<=129&&pixel[1]==0&&pixel[2]==0&&pixel[3]>=127&&pixel[3]<=129);
 gpu->glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[3]==0);gpu->glReadPixels(64,24,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[3]==0);
 gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[1]);gpu->glReadPixels(64,72,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]==0);
 assert(gpu->glGetError()==GL_NO_ERROR);
 // Match GLideN64's viewport/quarter-pixel packing before our direct wrapper.
 // A second local viewport transform shrinks this icon and fails the width oracle.
 QOpenGLShaderProgram localProgram;auto localVs=rmgxr::DirectProjectionVertex("#version 330 core\nuniform vec4 clipRect;uniform vec4 rasterRect;uniform int screenRect;void main(){vec2 q=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);vec2 n=mix(clipRect.xy,clipRect.zw,q);vec2 pixel=screenRect!=0?mix(rasterRect.xy,rasterRect.zw,q):floor((n*vec2(22.5,-22.5)+vec2(208.5,31.5))*4.)*.25;gl_Position=vec4(pixel/320.-1.,0,1);}");assert(localProgram.addShaderFromSourceCode(QOpenGLShader::Vertex,localVs.c_str()));assert(localProgram.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nuniform vec4 testColor;out vec4 c;void main(){c=testColor;}"));assert(localProgram.link()&&localProgram.bind());
 VI.height=240;gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);gpu->glDisable(GL_SCISSOR_TEST);gpu->glClearColor(0,0,0,0);gpu->glClear(GL_COLOR_BUFFER_BIT);gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glViewport(0,0,640,640);gpu->glScissor(186,9,45,45);gpu->glEnable(GL_SCISSOR_TEST);
 localProgram.setUniformValue("clipRect",QVector4D(-.638f,-.638f,.638f,.638f));localProgram.setUniformValue("testColor",QVector4D(0,0,1,1));
 DrawHud(localProgram.programId(),[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0);
 // Adjacent standard HUD icon with the same authored pixel height and width.
 gpu->glDisable(GL_SCISSOR_TEST);localProgram.setUniformValue("screenRect",1);localProgram.setUniformValue("rasterRect",QVector4D(152.5f,17.25f,181.f,45.75f));localProgram.setUniformValue("testColor",QVector4D(0,1,0,1));
 DrawHud(localProgram.programId(),[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0);
 gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);unsigned blueWidth=0,greenWidth=0;for(unsigned x=0;x<128;++x){gpu->glReadPixels(x,83,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);blueWidth+=pixel[2]>250;greenWidth+=pixel[1]>250;}assert(blueWidth>=10&&std::abs(int(blueWidth)-int(greenWidth))<=1);
 // Wide label outside the local +/-1 icon bounds, clipped by the source scissor.
 gpu->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);gpu->glEnable(GL_SCISSOR_TEST);localProgram.setUniformValue("screenRect",0);localProgram.setUniformValue("clipRect",QVector4D(-2.f,.8f,2.f,1.f));localProgram.setUniformValue("testColor",QVector4D(1,1,1,1));
 DrawHud(localProgram.programId(),[&]{gpu->glDrawArrays(GL_TRIANGLE_STRIP,0,4);},false,0);
 gpu->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo[0]);gpu->glReadPixels(83,91,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]==255&&pixel[1]==255&&pixel[2]==255);gpu->glReadPixels(70,91,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[3]==0);gpu->glReadPixels(95,91,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[3]==0);
 std::cout<<"Local viewport HUD GPU PASS: production viewport/quarter-pixel packing applied once; blue width matches neighboring standard HUD icon; wide local label uses same HUD and source scissor\n";
 std::cout<<"Zelda action-button viewport + actual DrawHud GPU PASS: upright top-screen geometry; cropped VI 320x236 with negative-Y 319x240 quantized ortho bubble at correct screen position; transparent background, premultiplied half-alpha, original desktop draw, exact depth/cull/blend/viewport restoration\n";
}
