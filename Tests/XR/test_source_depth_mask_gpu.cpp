#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <cassert>
#include <iostream>
#include <vector>
#include "RMGXRDirectProjectionShader.h"
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat f;f.setVersion(3,3);f.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface s;s.setFormat(f);s.create();QOpenGLContext c;c.setFormat(f);assert(c.create()&&c.makeCurrent(&s));auto*g=c.extraFunctions();g->initializeOpenGLFunctions();_putenv_s("RMG_XR_DIRECT_EYES","1");
 struct Api{QOpenGLExtraFunctions*g;void GetIntegerv(GLenum p,GLint*v){g->glGetIntegerv(p,v);}void ActiveTexture(GLenum p){g->glActiveTexture(p);}void BindTexture(GLenum p,GLuint v){g->glBindTexture(p,v);}void GetTexParameteriv(GLenum t,GLenum p,GLint*v){g->glGetTexParameteriv(t,p,v);}void GetTexLevelParameteriv(GLenum t,GLint l,GLenum p,GLint*v){g->glGetTexLevelParameteriv(t,l,p,v);}void Uniform1i(GLint l,GLint v){g->glUniform1i(l,v);}void Uniform2f(GLint l,float x,float y){g->glUniform2f(l,x,y);}void Uniform3f(GLint l,float x,float y,float z){g->glUniform3f(l,x,y,z);}}api{g};
 auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aRectPosition;uniform float shift;void main(){gl_Position=vec4((aRectPosition.x-shift)/8-1,aRectPosition.y/8-1,0,1);}");
 auto fragment=rmgxr::DirectProjectionFragment("#version 330 core\nuniform float incoming;out vec4 fragColor;void main(){fragColor=vec4(1);gl_FragDepth=incoming;}");
 QOpenGLShaderProgram p;assert(p.addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(p.addShaderFromSourceCode(QOpenGLShader::Fragment,fragment.c_str()));assert(p.link()&&p.bind());
 const std::array<GLint,4>locations{p.uniformLocation("uRMGXRSourceDepthMask"),p.uniformLocation("uRMGXRSourceDepthImage"),p.uniformLocation("uRMGXRSourceDepthScale"),p.uniformLocation("uRMGXRSourceDepthCompare")};
 GLuint fbo[2],texture[4],vao,vbo;g->glGenFramebuffers(2,fbo);g->glGenTextures(4,texture);g->glGenVertexArrays(1,&vao);g->glBindVertexArray(vao);g->glGenBuffers(1,&vbo);g->glBindBuffer(GL_ARRAY_BUFFER,vbo);g->glEnableVertexAttribArray(0);g->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,16,nullptr);
 for(unsigned i:{0U,1U,3U}){g->glBindTexture(GL_TEXTURE_2D,texture[i]);g->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,16,16,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);}
 for(unsigned i=0;i<2;++i){g->glBindFramebuffer(GL_FRAMEBUFFER,fbo[i]);g->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture[i],0);}g->glViewport(0,0,16,16);g->glClearColor(0,0,0,0);
 auto vertices=[&](float x){float v[]={x,0,.501342773f,1,x+16,0,.501342773f,1,x,16,.501342773f,1,x+16,16,.501342773f,1};g->glBufferData(GL_ARRAY_BUFFER,sizeof(v),v,GL_STREAM_DRAW);p.setUniformValue("shift",x);};vertices(0);
 auto read=[&]{std::vector<unsigned char>v(16*16*4);g->glReadPixels(0,0,16,16,GL_RGBA,GL_UNSIGNED_BYTE,v.data());return v;};
 unsigned cases=0;
 for(GLenum format:{GL_DEPTH_COMPONENT24,GL_DEPTH_COMPONENT32F})for(GLenum function:{GL_LESS,GL_LEQUAL})for(unsigned pattern=0;pattern<4;++pattern){
  const float incoming=.501342773f;std::vector<float>d(256);for(unsigned y=0;y<16;++y)for(unsigned x=0;x<16;++x)d[y*16+x]=pattern==0?(x<8?.5f:.8f):pattern==1?incoming:pattern==2?incoming+(x<8?-1.f:1.f)/16777215.f:1;
  g->glActiveTexture(GL_TEXTURE0);g->glBindTexture(GL_TEXTURE_2D,texture[2]);g->glTexImage2D(GL_TEXTURE_2D,0,format,16,16,0,GL_DEPTH_COMPONENT,GL_FLOAT,d.data());g->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_NONE);g->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);g->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  g->glBindFramebuffer(GL_FRAMEBUFFER,fbo[0]);g->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,texture[2],0);assert(g->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);g->glClear(GL_COLOR_BUFFER_BIT);g->glEnable(GL_DEPTH_TEST);g->glDepthFunc(function);g->glDepthMask(GL_FALSE);p.setUniformValue("incoming",incoming);g->glDrawArrays(GL_TRIANGLE_STRIP,0,4);const auto reference=read();
  g->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);g->glClear(GL_COLOR_BUFFER_BIT);g->glDisable(GL_DEPTH_TEST);g->glActiveTexture(GL_TEXTURE15);g->glBindTexture(GL_TEXTURE_2D,texture[3]);g->glActiveTexture(GL_TEXTURE7);
  {rmgxr::source_depth_mask::Scope<Api> mask(&api,locations,texture[2],1,1,incoming,function);assert(mask.Active());g->glDrawArrays(GL_TRIANGLE_STRIP,0,4);}
  const auto masked=read();if(reference!=masked){unsigned ra=0,ma=0;for(unsigned i=0;i<256;++i){ra+=reference[i*4]>0;ma+=masked[i*4]>0;}std::cerr<<"format="<<format<<" func="<<function<<" pattern="<<pattern<<" ref="<<ra<<" mask="<<ma<<std::endl;}assert(reference==masked);GLint state;g->glGetUniformiv(p.programId(),locations[0],&state);assert(state==0);g->glGetIntegerv(GL_ACTIVE_TEXTURE,&state);assert(state==GL_TEXTURE7);g->glActiveTexture(GL_TEXTURE15);g->glGetIntegerv(GL_TEXTURE_BINDING_2D,&state);assert(state==int(texture[3]));g->glActiveTexture(GL_TEXTURE7);assert(g->glIsTexture(texture[2]));++cases;
 }
 // Outside the source image there is no known occluder; fail visible.
 vertices(20);g->glBindFramebuffer(GL_FRAMEBUFFER,fbo[1]);g->glClear(GL_COLOR_BUFFER_BIT);{rmgxr::source_depth_mask::Scope<Api> mask(&api,locations,texture[2],1,1,.9f,GL_LESS);assert(mask.Active());g->glDrawArrays(GL_TRIANGLE_STRIP,0,4);}for(auto v:read())assert(v==255);
 GLuint sampler;g->glGenSamplers(1,&sampler);g->glBindSampler(15,sampler);{rmgxr::source_depth_mask::Scope<Api> mask(&api,locations,texture[2],1,1,.9f,GL_LESS);assert(!mask.Active());}g->glBindSampler(15,0);g->glDeleteSamplers(1,&sampler);
 assert(g->glGetError()==GL_NO_ERROR);std::cout<<"Source depth mask GPU PASS: "<<cases<<" D24/D32F LESS/LEQUAL partial/full/tie/nearby cases match real source hardware depth; original pixel coordinates, no source feedback, uniform/texture/active state restored, outside coverage visible and foreign sampler refused\n";
}
