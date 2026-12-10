#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>
#include "RMGXRPrimitiveSurface.h"
#include "fixtures/readonly_decal.h"
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat f;f.setVersion(3,3);f.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface s;s.setFormat(f);s.create();QOpenGLContext c;c.setFormat(f);assert(c.create()&&c.makeCurrent(&s));auto*g=c.extraFunctions();g->initializeOpenGLFunctions();
 struct Api{QOpenGLExtraFunctions*g;void GetIntegerv(GLenum p,GLint*v){g->glGetIntegerv(p,v);}void GetFloatv(GLenum p,GLfloat*v){g->glGetFloatv(p,v);}GLboolean IsEnabled(GLenum p){return g->glIsEnabled(p);}void Enable(GLenum p){g->glEnable(p);}void Disable(GLenum p){g->glDisable(p);}void PolygonOffset(float f,float u){g->glPolygonOffset(f,u);}void DepthFunc(GLenum v){g->glDepthFunc(v);}void DepthMask(GLboolean v){g->glDepthMask(v);}}api{g};
 QOpenGLShaderProgram p;assert(p.addShaderFromSourceCode(QOpenGLShader::Vertex,"#version 330 core\nuniform float z;void main(){vec2 v[3]=vec2[3](vec2(-1,-1),vec2(3,-1),vec2(-1,3));gl_Position=vec4(v[gl_VertexID],z,1);}"));assert(p.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nuniform vec4 color;out vec4 outColor;void main(){outColor=color;gl_FragDepth=gl_FragCoord.z;}"));assert(p.link()&&p.bind());
 GLuint fb,t[2],vao;g->glGenFramebuffers(1,&fb);g->glBindFramebuffer(GL_FRAMEBUFFER,fb);g->glGenTextures(2,t);for(int i=0;i<2;++i){g->glBindTexture(GL_TEXTURE_2D,t[i]);g->glTexImage2D(GL_TEXTURE_2D,0,i?GL_DEPTH_COMPONENT24:GL_RGBA8,8,8,0,i?GL_DEPTH_COMPONENT:GL_RGBA,i?GL_FLOAT:GL_UNSIGNED_BYTE,nullptr);g->glFramebufferTexture2D(GL_FRAMEBUFFER,i?GL_DEPTH_ATTACHMENT:GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t[i],0);}assert(g->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);g->glGenVertexArrays(1,&vao);g->glBindVertexArray(vao);g->glViewport(0,0,8,8);g->glEnable(GL_DEPTH_TEST);
 auto draw=[&](float depth,bool red){p.setUniformValue("z",2*depth-1);p.setUniformValue("color",QVector4D(red?1:0,red?0:1,0,1));g->glDrawArrays(GL_TRIANGLES,0,3);};
 auto pixel=[&](bool red){unsigned char v[4];g->glReadPixels(4,4,1,1,GL_RGBA,GL_UNSIGNED_BYTE,v);assert(v[red?0:1]==255&&v[red?1:0]==0);float d;g->glReadPixels(4,4,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&d);assert(std::abs(d-.99154204f)<.000001f);};
 auto reset=[&]{g->glDisable(GL_POLYGON_OFFSET_FILL);g->glDepthMask(GL_TRUE);g->glClearDepthf(1);g->glClear(GL_DEPTH_BUFFER_BIT);g->glDepthFunc(GL_LESS);draw(.99154204f,false);};
 reset();draw(.99154204f,true);pixel(false); // Coplanar LESS failure.
 for(bool enabled:{false,true})for(bool write:{false,true}){
  reset();g->glDepthMask(write?GL_TRUE:GL_FALSE);g->glPolygonOffset(3,7);if(enabled)g->glEnable(GL_POLYGON_OFFSET_FILL);else g->glDisable(GL_POLYGON_OFFSET_FILL);
  {rmgxr::primitive_surface::DepthBias<Api> guard(&api,true);draw(.99154204f+1e-6f,true);pixel(true);}
  GLint state;GLfloat f,u;g->glGetIntegerv(GL_DEPTH_FUNC,&state);assert(state==GL_LESS);g->glGetIntegerv(GL_DEPTH_WRITEMASK,&state);assert(state==int(write));assert(bool(g->glIsEnabled(GL_POLYGON_OFFSET_FILL))==enabled);g->glGetFloatv(GL_POLYGON_OFFSET_FACTOR,&f);g->glGetFloatv(GL_POLYGON_OFFSET_UNITS,&u);assert(f==3&&u==7);
  // A real occluder still wins: never show the decal through a nearer surface.
  reset();{rmgxr::primitive_surface::DepthBias<Api> guard(&api,true);draw(.999f,true);}pixel(false);
 }
 reset();{rmgxr::primitive_surface::DepthBias<Api> guard(&api,false);draw(.99487174f,true);}pixel(false);
 {
  namespace f=readonly_decal_fixture;namespace cam=rmgxr::camera;
  QOpenGLShaderProgram actual;assert(actual.addShaderFromSourceCode(QOpenGLShader::Vertex,"#version 330 core\nuniform vec4 points[6];uniform mat4 clip;void main(){gl_Position=clip*points[gl_VertexID];}"));assert(actual.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nuniform vec4 paint;out vec4 color;void main(){color=paint;gl_FragDepth=gl_FragCoord.z;}"));assert(actual.link()&&actual.bind());
  for(unsigned i=0;i<2;++i){g->glBindTexture(GL_TEXTURE_2D,t[i]);g->glTexImage2D(GL_TEXTURE_2D,0,i?GL_DEPTH_COMPONENT24:GL_RGBA8,256,192,0,i?GL_DEPTH_COMPONENT:GL_RGBA,i?GL_FLOAT:GL_UNSIGNED_BYTE,nullptr);}g->glViewport(0,0,256,192);
  auto load=[&](const auto&points){g->glUniform4fv(actual.uniformLocation("points"),6,reinterpret_cast<const float*>(points.data()));};
  unsigned reproduced=0;
  for(float offset:{-.003f,-.0015f,-.0005f,0.f,.0005f,.0015f,.003f}){
   cam::Matrix pan{};pan[0]=pan[5]=pan[10]=pan[15]=1;pan[12]=offset;pan[13]=offset*.3f;const auto matrix=cam::Multiply(pan,f::nativeClip);
   auto render=[&](bool bias){g->glBindFramebuffer(GL_FRAMEBUFFER,fb);g->glDisable(GL_SCISSOR_TEST);g->glDisable(GL_CULL_FACE);g->glDisable(GL_BLEND);g->glDisable(GL_POLYGON_OFFSET_FILL);g->glDepthRangef(0,1);g->glEnable(GL_DEPTH_TEST);g->glDepthFunc(GL_LESS);g->glDepthMask(GL_TRUE);g->glClearColor(0,0,0,0);g->glClearDepthf(1);g->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);actual.bind();g->glUniformMatrix4fv(actual.uniformLocation("clip"),1,GL_FALSE,matrix.data());actual.setUniformValue("paint",QVector4D(0,0,1,1));
    for(auto*base:{&f::draw290,&f::draw292,&f::draw294}){load(*base);g->glDrawArrays(GL_TRIANGLES,0,6);}
    std::vector<float> before(256*192),after(256*192);g->glReadPixels(0,0,256,192,GL_DEPTH_COMPONENT,GL_FLOAT,before.data());
    g->glDepthMask(GL_FALSE);g->glEnable(GL_BLEND);g->glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);actual.setUniformValue("paint",QVector4D(1,0,0,.75f));load(f::draw527);
    {rmgxr::primitive_surface::DepthBias<Api>guard(&api,bias);g->glDrawArrays(GL_TRIANGLES,0,6);}
    GLint func,mask;g->glGetIntegerv(GL_DEPTH_FUNC,&func);g->glGetIntegerv(GL_DEPTH_WRITEMASK,&mask);assert(func==GL_LESS&&!mask&&!g->glIsEnabled(GL_POLYGON_OFFSET_FILL));
    g->glReadPixels(0,0,256,192,GL_DEPTH_COMPONENT,GL_FLOAT,after.data());assert(before==after);
    std::vector<unsigned char>out(256*192*4);g->glReadPixels(0,0,256,192,GL_RGBA,GL_UNSIGNED_BYTE,out.data());return out;
   };
   const auto old=render(false),fixed=render(true);unsigned visible=0,missing=0;for(unsigned i=0;i<256*192;++i)if(fixed[i*4]>180){++visible;if(old[i*4]<10)++missing;assert(fixed[i*4+2]>=62&&fixed[i*4+2]<=65);}assert(visible>300);reproduced+=missing>10;
  }
  assert(reproduced>0);std::cout<<"Captured readonly logo GPU PASS:3 exact backing slices +coplanar alpha logo across7 subpixel poses; old depth holes reproduced, full overlay retained, backing depth and GL state unchanged\n";
 }
 assert(g->glGetError()==GL_NO_ERROR);std::cout<<"coplanar depth bias with explicit fragment depth passed; depth unchanged, caller state restored, nearer occluder preserved\n";
}
