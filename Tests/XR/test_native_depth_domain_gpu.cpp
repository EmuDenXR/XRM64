#include <array>
#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <cassert>
#include <cmath>
#include <iostream>
#include "RMGXRDirectProjectionShader.h"
int main(int argc,char**argv){_putenv_s("RMG_XR_DIRECT_EYES","1");QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);QOpenGLContext ctx;ctx.setFormat(fmt);assert(ctx.create());QOffscreenSurface surface;surface.setFormat(ctx.format());surface.create();assert(ctx.makeCurrent(&surface));auto*f=ctx.extraFunctions();f->initializeOpenGLFunctions();
 GLuint fb,tex,depth,vao,vbo;f->glGenFramebuffers(1,&fb);f->glBindFramebuffer(GL_FRAMEBUFFER,fb);f->glGenTextures(1,&tex);f->glBindTexture(GL_TEXTURE_2D,tex);f->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,64,64,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);f->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);f->glGenRenderbuffers(1,&depth);f->glBindRenderbuffer(GL_RENDERBUFFER,depth);f->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,64,64);f->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);assert(f->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);f->glGenVertexArrays(1,&vao);f->glBindVertexArray(vao);f->glGenBuffers(1,&vbo);f->glBindBuffer(GL_ARRAY_BUFFER,vbo);f->glEnableVertexAttribArray(0);f->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);f->glViewport(0,0,64,64);f->glEnable(GL_DEPTH_TEST);f->glDepthFunc(GL_LESS);f->glDepthMask(GL_TRUE);f->glDisable(GL_BLEND);f->glDisable(GL_CULL_FACE);
 QOpenGLShaderProgram world,sprite;
 const auto vertex=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;}");
 const auto worldFragment=rmgxr::DirectProjectionFragment("#version 330 core\nfloat writeDepth();float writeDepth(){return clamp((gl_FragCoord.z*2.-1.)*.499023438+.499023438,0.,1.);}out vec4 color;void main(){color=vec4(0,1,0,1);gl_FragDepth=writeDepth();}");
 const auto spriteFragment=rmgxr::DirectProjectionFragment("#version 330 core\nfloat writeDepth();float writeDepth(){return .980407715;}out vec4 color;void main(){color=vec4(0,0,1,1);gl_FragDepth=writeDepth();}");
 for(auto*p:{&world,&sprite}){assert(p->addShaderFromSourceCode(QOpenGLShader::Vertex,vertex.c_str()));assert(p->addShaderFromSourceCode(QOpenGLShader::Fragment,p==&world?worldFragment.c_str():spriteFragment.c_str()));assert(p->link());}
 auto draw=[&](QOpenGLShaderProgram&p,float z,float half,bool nativeDepth,float shift){assert(p.bind());float m[16]{};m[0]=m[5]=m[10]=m[15]=1;m[12]=shift;const float source[]={1,1,0,0};p.setUniformValue("uRMGXRDirectProjectionEnabled",1);p.setUniformValue("uRMGXRNativeCameraEnabled",1);p.setUniformValue("uRMGXRScreenDepth",nativeDepth?1:0);f->glUniform4fv(p.uniformLocation("uRMGXRNativeClipFromGameClip"),4,m);f->glUniform4fv(p.uniformLocation("uRMGXRDirectClipFromPlane"),4,m);f->glUniform4fv(p.uniformLocation("uRMGXRDirectSourceToNdc"),1,source);const float v[]={-half,-half,z*2-1,1,half,-half,z*2-1,1,-half,half,z*2-1,1,half,half,z*2-1,1};f->glBufferData(GL_ARRAY_BUFFER,sizeof(v),v,GL_STREAM_DRAW);f->glDrawArrays(GL_TRIANGLE_STRIP,0,4);};
 auto clear=[&]{f->glClearColor(0,0,0,0);f->glClearDepthf(1);f->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);};
 auto read=[&]{std::array<unsigned char,4>c{};f->glReadPixels(32,32,1,1,GL_RGBA,GL_UNSIGNED_BYTE,c.data());return c;};
 // Reproduce mixed domains: source viewport makes farther terrain appear nearer.
 clear();draw(world,.981f,1,false,0);float oldDepth=0;f->glReadPixels(32,32,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&oldDepth);assert(oldDepth<.980407715f);draw(sprite,.980407715f,.3f,true,0);assert(read()[1]==255&&read()[2]==0);
 for(float eye:{-.04f,.04f}){clear();draw(world,.981f,1,true,eye);draw(sprite,.980407715f,.3f,true,eye);assert(read()[2]==255&&read()[1]==0);float d;f->glReadPixels(32,32,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&d);assert(std::abs(d-.980407715f)<.00001f);clear();draw(world,.981f,1,true,eye);draw(sprite,.982f,.3f,true,eye);assert(read()[1]==255&&read()[2]==0);}
 clear();draw(world,.981f,1,false,0);float restored=0;f->glReadPixels(32,32,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&restored);assert(std::abs(restored-oldDepth)<.000001f&&f->glGetError()==GL_NO_ERROR);
 std::cout<<"Native depth domain GPU PASS: original .499viewport vs HMD mix hides nearer sprite; common native depth restores blue sprite over terrain in both eyes; farther sprite remains occluded; source opt-out unchanged\n";
}
