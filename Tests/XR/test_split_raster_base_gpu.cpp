#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include "RMGXRSplitRasterBaseGpu.h"
#include <cassert>
#include <iostream>
#include <vector>
struct Api {QOpenGLExtraFunctions*g;
 void GetIntegerv(GLenum p,GLint*v){g->glGetIntegerv(p,v);}
 void GetBooleanv(GLenum p,GLboolean*v){g->glGetBooleanv(p,v);}
 GLboolean IsEnabled(GLenum p){return g->glIsEnabled(p);}
 void Disable(GLenum p){g->glDisable(p);}
 void Enable(GLenum p){g->glEnable(p);}
 void ColorMaski(GLuint i,GLboolean a,GLboolean b,GLboolean c,GLboolean d){g->glColorMaski(i,a,b,c,d);}
 void DepthMask(GLboolean a){g->glDepthMask(a);}
 void UseProgram(GLuint p){g->glUseProgram(p);}
 void BindVertexArray(GLuint p){g->glBindVertexArray(p);}
 void BindFramebuffer(GLenum p,GLuint v){g->glBindFramebuffer(p,v);}
 void Viewport(GLint a,GLint b,GLsizei c,GLsizei d){g->glViewport(a,b,c,d);}
 void Uniform4fv(GLint a,GLsizei b,const GLfloat*c){g->glUniform4fv(a,b,c);}
 void Uniform3fv(GLint a,GLsizei b,const GLfloat*c){g->glUniform3fv(a,b,c);}
 GLint GetUniformLocation(GLuint a,const char*b){return g->glGetUniformLocation(a,b);}
 void DrawArrays(GLenum a,GLint b,GLsizei c){g->glDrawArrays(a,b,c);}
};
int main(int argc,char**argv){using namespace rmgxr;QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(fmt);surface.create();QOpenGLContext ctx;ctx.setFormat(fmt);assert(ctx.create()&&ctx.makeCurrent(&surface));auto*g=ctx.extraFunctions();g->initializeOpenGLFunctions();
 QOpenGLShaderProgram p;assert(p.addShaderFromSourceCode(QOpenGLShader::Vertex,split_base::Vertex));assert(p.addShaderFromSourceCode(QOpenGLShader::Fragment,split_base::Fragment));assert(p.link());
 constexpr unsigned w=96,h=72;GLuint f[3],t[6],vao;g->glGenFramebuffers(3,f);g->glGenTextures(6,t);g->glGenVertexArrays(1,&vao);
 for(unsigned i=0;i<3;++i){g->glBindFramebuffer(GL_FRAMEBUFFER,f[i]);for(unsigned j=0;j<2;++j){g->glBindTexture(GL_TEXTURE_2D,t[2*i+j]);g->glTexImage2D(GL_TEXTURE_2D,0,j?GL_DEPTH_COMPONENT24:GL_RGBA8,w,h,0,j?GL_DEPTH_COMPONENT:GL_RGBA,j?GL_FLOAT:GL_UNSIGNED_BYTE,nullptr);g->glFramebufferTexture2D(GL_FRAMEBUFFER,j?GL_DEPTH_ATTACHMENT:GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t[2*i+j],0);}assert(g->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);g->glClearColor(.7,.2,.1,1);g->glClearDepthf(.7);g->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
 split_base::Pair pair;pair.Observe(1,320,240,{0,0,320,73},{.322580636f,.580645144f,.774193525f,1},true);pair.Observe(1,320,240,{0,73,320,240},{.290322572f,.516129017f,.516129017f,1},true);assert(pair.complete);
 camera::Matrix lens{1.6f,0,0,0,0,2.1f,0,0,0,0,-1.01f,-1,0,0,-20,0},inverse;assert(camera::InversePerspective(lens.data(),inverse));unsigned pixels=0;
 for(float pitch:{-1.4f,0.f,1.4f})for(float yaw:{-3.f,0.f,3.f})for(float roll:{-.6f,.6f}){
  camera::Matrix rx{},ry{},rz{};for(auto*m:{&rx,&ry,&rz})(*m)[0]=(*m)[5]=(*m)[10]=(*m)[15]=1;rx[5]=rx[10]=std::cos(pitch);rx[6]=std::sin(pitch);rx[9]=-std::sin(pitch);ry[0]=ry[10]=std::cos(yaw);ry[2]=-std::sin(yaw);ry[8]=std::sin(yaw);rz[0]=rz[5]=std::cos(roll);rz[1]=std::sin(roll);rz[4]=-std::sin(roll);
  std::array<std::array<float,3>,2>planes{};for(unsigned eye=0;eye<2;++eye){auto rotation=camera::Multiply(rx,camera::Multiply(ry,rz));rotation[12]=eye?.032f:-.032f;rotation[13]=3;rotation[14]=7;assert(split_base::Plane(inverse,camera::Multiply(lens,rotation),1-2*73.f/240,planes[eye]));}for(unsigned k=0;k<3;++k)assert(std::abs(planes[0][k]-planes[1][k])<1e-5f);
  g->glBindFramebuffer(GL_READ_FRAMEBUFFER,f[1]);g->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,f[2]);g->glUseProgram(0);g->glBindVertexArray(0);g->glViewport(1,2,30,40);g->glEnable(GL_DEPTH_TEST);g->glEnable(GL_SCISSOR_TEST);g->glScissor(2,3,4,5);g->glEnable(GL_BLEND);g->glEnable(GL_CLIP_DISTANCE0);g->glColorMaski(0,0,1,0,1);g->glColorMaski(1,1,0,1,0);g->glDepthMask(GL_TRUE);
  Api api{g};split_base::Paint(api,p.programId(),vao,{f[0],f[1]},w,h,planes,pair);
  GLint v[4]{},q=0;g->glGetIntegerv(GL_VIEWPORT,v);assert(v[0]==1&&v[1]==2&&v[2]==30&&v[3]==40);g->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&q);assert(GLuint(q)==f[2]);g->glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&q);assert(GLuint(q)==f[1]);g->glGetIntegerv(GL_CURRENT_PROGRAM,&q);assert(q==0);g->glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&q);assert(q==0);assert(g->glIsEnabled(GL_DEPTH_TEST)&&g->glIsEnabled(GL_SCISSOR_TEST)&&g->glIsEnabled(GL_BLEND)&&g->glIsEnabled(GL_CLIP_DISTANCE0));GLboolean mask[4];g->glGetBooleanv(GL_COLOR_WRITEMASK,mask);assert(!mask[0]&&mask[1]&&!mask[2]&&mask[3]);g->glGetBooleani_v(GL_COLOR_WRITEMASK,1,mask);assert(mask[0]&&!mask[1]&&mask[2]&&!mask[3]);
  for(unsigned eye=0;eye<2;++eye){g->glBindFramebuffer(GL_READ_FRAMEBUFFER,f[eye]);std::vector<unsigned char>data(w*h*4);g->glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,data.data());for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x){const auto&plane=planes[eye];const auto&c=plane[0]*(2*(x+.5f)/w-1)+plane[1]*(2*(y+.5f)/h-1)+plane[2]>=0?pair.top:pair.bottom;for(unsigned k=0;k<4;++k)assert(std::abs(int(data[(y*w+x)*4+k])-int(std::lround(c[k]*255)))<=1);++pixels;}float z=0;g->glReadPixels(w/2,h/2,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);assert(std::abs(z-.7f)<1e-5f);}
 }
 g->glBindFramebuffer(GL_READ_FRAMEBUFFER,f[2]);unsigned char c[4];g->glReadPixels(w/2,h/2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,c);assert(std::abs(int(c[0])-179)<=1&&std::abs(int(c[1])-51)<=1&&std::abs(int(c[2])-26)<=1);assert(g->glGetError()==GL_NO_ERROR);
 std::cout<<"Split raster GPU PASS: "<<pixels<<" pixels across both eyes and 18 yaw/pitch/roll poses; full opaque coverage with authored colour boundary, zero translation/IPD parallax, source and depth unchanged, indexed masks/FBO/read/program/VAO/caps/viewport restored\n";
}
