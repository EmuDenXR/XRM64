#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <cassert>
#include <cmath>
#include <iostream>
#include "RMGXRScreenDepthSurface.h"
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat f;f.setVersion(3,3);f.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface s;s.setFormat(f);s.create();QOpenGLContext c;c.setFormat(f);assert(c.create()&&c.makeCurrent(&s));auto*g=c.extraFunctions();g->initializeOpenGLFunctions();
 struct Api{QOpenGLExtraFunctions*g;void GetIntegerv(GLenum p,GLint*v){g->glGetIntegerv(p,v);}void DepthFunc(GLenum v){g->glDepthFunc(v);}void DepthMask(GLboolean v){g->glDepthMask(v);}}api{g};
 QOpenGLShaderProgram p;assert(p.addShaderFromSourceCode(QOpenGLShader::Vertex,"#version 330 core\nuniform float z;void main(){vec2 v[3]=vec2[3](vec2(-1,-1),vec2(3,-1),vec2(-1,3));gl_Position=vec4(v[gl_VertexID],z,1);}"));assert(p.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nuniform vec4 color;out vec4 outColor;void main(){outColor=color;}"));assert(p.link()&&p.bind());
 GLuint fb,t[2],vao;g->glGenFramebuffers(1,&fb);g->glBindFramebuffer(GL_FRAMEBUFFER,fb);g->glGenTextures(2,t);for(int i=0;i<2;++i){g->glBindTexture(GL_TEXTURE_2D,t[i]);g->glTexImage2D(GL_TEXTURE_2D,0,i?GL_DEPTH_COMPONENT24:GL_RGBA8,8,8,0,i?GL_DEPTH_COMPONENT:GL_RGBA,i?GL_FLOAT:GL_UNSIGNED_BYTE,nullptr);g->glFramebufferTexture2D(GL_FRAMEBUFFER,i?GL_DEPTH_ATTACHMENT:GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t[i],0);}assert(g->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);g->glGenVertexArrays(1,&vao);g->glBindVertexArray(vao);g->glViewport(0,0,8,8);g->glEnable(GL_DEPTH_TEST);
 auto draw=[&](float depth,bool red){p.setUniformValue("z",2*depth-1);p.setUniformValue("color",QVector4D(red?1:0,red?0:1,0,1));g->glDrawArrays(GL_TRIANGLES,0,3);};
 auto pixel=[&](bool red){unsigned char v[4];g->glReadPixels(4,4,1,1,GL_RGBA,GL_UNSIGNED_BYTE,v);assert(v[red?0:1]==255&&v[red?1:0]==0);float d;g->glReadPixels(4,4,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&d);assert(std::abs(d-.99154204f)<.000001f);};
 auto reset=[&]{g->glDepthMask(GL_TRUE);g->glClearDepthf(1);g->glClear(GL_DEPTH_BUFFER_BIT);g->glDepthFunc(GL_LESS);draw(.99154204f,false);};
 reset();draw(.99487174f,true);pixel(false); // Captured failure: ground occludes quad.
 for(GLenum func:{GL_LESS,GL_LEQUAL})for(bool write:{false,true}){
  reset();g->glDepthFunc(func);g->glDepthMask(write?GL_TRUE:GL_FALSE);
  {rmgxr::screen_depth::SurfaceOverlay<Api> guard(&api,true,true,true);draw(.99487174f,true);pixel(true);}
  GLint state;g->glGetIntegerv(GL_DEPTH_FUNC,&state);assert(state==int(func));g->glGetIntegerv(GL_DEPTH_WRITEMASK,&state);assert(state==int(write));assert(g->glIsEnabled(GL_DEPTH_TEST));draw(.99154204f,false);if(func==GL_LEQUAL)pixel(false);else pixel(true);
 }
 for(unsigned missing=0;missing<3;++missing){reset();{rmgxr::screen_depth::SurfaceOverlay<Api> guard(&api,missing!=0,missing!=1,missing!=2);draw(.99487174f,true);}pixel(false);}
 assert(g->glGetError()==GL_NO_ERROR);std::cout<<"surface depth occlusion reproduced; scoped visibility, depth preservation, caller restoration and three exclusions passed\n";
}
