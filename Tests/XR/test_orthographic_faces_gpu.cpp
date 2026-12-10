#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <cassert>
#include <iostream>
#include <vector>
#include "RMGXROrthographicScene.h"
#include "RMGXROrthographicFaces.h"
#include "orthographic_faces_fixture.h"
#include "RMGXRDirectProjectionShader.h"
using M=rmgxr::camera::Matrix;
int main(int argc,char**argv){
 _putenv_s("RMG_XR_DIRECT_EYES","1");QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(fmt);surface.create();QOpenGLContext ctx;ctx.setFormat(fmt);assert(ctx.create()&&ctx.makeCurrent(&surface));auto*g=ctx.extraFunctions();g->initializeOpenGLFunctions();
 QOpenGLShaderProgram shader;auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;}");assert(shader.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(shader.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 color;uniform vec4 drawColor;void main(){color=drawColor;}"));assert(shader.link()&&shader.bind());
 const M p{.00624084473f,0,0,0,0,.00833129883f,0,0,0,0,-.00221252441f,0,0,0,-.114883423f,.999893188f};
 M model{.707092285f,-.499979496f,.499979496f,0,0,.707092285f,.707092285f,0,-.707092285f,-.499979496f,.499979496f,0,-11.3137054f,-59.8822479f,-75.8822479f,1};rmgxr::orthographic_scene::Camera camera;assert(camera.Seed(p.data(),model.data(),3000000));auto fixed=camera.inverse;
 M eye{1,0,0,0,0,1.3333333f,0,0,0,0,-1.0002f,-1,0,0,-.2f,0};
 // Asymmetric F-shaped artwork in original clip space, same captured W and Z.
 std::vector<float> vertices;auto rect=[&](float l,float b,float r,float t){for(auto xy:std::vector<std::array<float,2>>{{l,b},{r,b},{l,t},{l,t},{r,b},{r,t}}){vertices.push_back(xy[0]*p[15]);vertices.push_back(xy[1]*p[15]);vertices.push_back(-.4f*p[15]);vertices.push_back(p[15]);}};rect(-.8f,-.6f,-.65f,.6f);rect(-.8f,.45f,-.2f,.6f);rect(-.8f,0,-.35f,.15f);
 GLuint vao,vbo,fbo,texture;g->glGenVertexArrays(1,&vao);g->glBindVertexArray(vao);g->glGenBuffers(1,&vbo);g->glBindBuffer(GL_ARRAY_BUFFER,vbo);g->glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(float),vertices.data(),GL_STATIC_DRAW);g->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);g->glEnableVertexAttribArray(0);g->glGenFramebuffers(1,&fbo);g->glBindFramebuffer(GL_FRAMEBUFFER,fbo);g->glGenTextures(1,&texture);g->glBindTexture(GL_TEXTURE_2D,texture);g->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,160,120,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);g->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);assert(g->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);g->glViewport(0,0,160,120);g->glDisable(GL_CULL_FACE);g->glDisable(GL_DEPTH_TEST);
 auto render=[&](bool native,const M&transform){g->glClearColor(0,0,0,0);g->glClear(GL_COLOR_BUFFER_BIT);g->glUniform1i(g->glGetUniformLocation(shader.programId(),"uRMGXRDirectProjectionEnabled"),native);g->glUniform1i(g->glGetUniformLocation(shader.programId(),"uRMGXRNativeCameraEnabled"),native);g->glUniform4fv(g->glGetUniformLocation(shader.programId(),"uRMGXRNativeClipFromGameClip"),4,transform.data());g->glDrawArrays(GL_TRIANGLES,0,int(vertices.size()/4));std::vector<unsigned char>pixels(160*120*4);g->glReadPixels(0,0,160,120,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());return pixels;};

 namespace f=ortho_faces_fixture;assert(camera.Seed(f::projection,f::camera,3000000));
 using V=std::array<float,3>;auto sub=[](V a,V b){for(unsigned k=0;k<3;++k)a[k]-=b[k];return a;};auto dot=[](V a,V b){float n=0;for(unsigned k=0;k<3;++k)n+=a[k]*b[k];return n;};auto cross=[](V a,V b){return V{a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};};auto unit=[&](V a){float n=std::sqrt(dot(a,a));assert(n>1e-6f);for(auto&v:a)v/=n;return a;};
 V centre{};for(const auto&p:f::top){float q[4]{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)q[r]+=camera.inverse[c*4+r]*p[c];for(unsigned k=0;k<3;++k)centre[k]+=q[k]/q[3]/36;}
 const V up=unit({camera.pose[4],camera.pose[5],camera.pose[6]});
 auto view=[&](float height,float side){V pos=centre;for(unsigned k=0;k<3;++k)pos[k]+=height*up[k];pos[2]+=120;pos[0]+=side;V z=unit(sub(pos,centre)),x=unit(cross({0,1,0},z)),y=cross(z,x);M m{};for(unsigned k=0;k<3;++k){m[k*4]=x[k];m[k*4+1]=y[k];m[k*4+2]=z[k];}m[12]=-dot(x,pos);m[13]=-dot(y,pos);m[14]=-dot(z,pos);m[15]=1;return rmgxr::camera::Multiply(eye,m);};
 GLuint depth;g->glGenRenderbuffers(1,&depth);g->glBindRenderbuffer(GL_RENDERBUFFER,depth);g->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,160,120);g->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);assert(g->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
 struct Api{QOpenGLExtraFunctions*g;GLboolean IsEnabled(GLenum x){return g->glIsEnabled(x);}void GetIntegerv(GLenum x,GLint*v){g->glGetIntegerv(x,v);}void Enable(GLenum x){g->glEnable(x);}void Disable(GLenum x){g->glDisable(x);}}api{g};
 auto scene=[&](bool native,const M&lens,bool enabled){g->glEnable(GL_CULL_FACE);g->glCullFace(GL_BACK);g->glFrontFace(GL_CW);g->glEnable(GL_DEPTH_TEST);g->glDepthMask(GL_TRUE);g->glDepthFunc(GL_LESS);g->glClearDepthf(1);g->glClearColor(0,0,0,0);g->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
  g->glUniform1i(g->glGetUniformLocation(shader.programId(),"uRMGXRDirectProjectionEnabled"),native);g->glUniform1i(g->glGetUniformLocation(shader.programId(),"uRMGXRNativeCameraEnabled"),native);auto transform=rmgxr::camera::Multiply(lens,camera.inverse);g->glUniform4fv(g->glGetUniformLocation(shader.programId(),"uRMGXRNativeClipFromGameClip"),4,transform.data());
  {rmgxr::orthographic_scene::FaceScope<Api>scope(&api,native&&enabled);g->glUniform4f(g->glGetUniformLocation(shader.programId(),"drawColor"),0,1,0,1);g->glBufferData(GL_ARRAY_BUFFER,sizeof(f::frame),f::frame,GL_STREAM_DRAW);g->glDrawArrays(GL_TRIANGLES,0,78);g->glUniform4f(g->glGetUniformLocation(shader.programId(),"drawColor"),1,0,0,1);g->glBufferData(GL_ARRAY_BUFFER,sizeof(f::top),f::top,GL_STREAM_DRAW);g->glDrawArrays(GL_TRIANGLES,0,36);}
  GLint mode=0;g->glGetIntegerv(GL_CULL_FACE_MODE,&mode);assert(g->glIsEnabled(GL_CULL_FACE)&&mode==GL_BACK);std::vector<unsigned char>pixels(160*120*4);g->glReadPixels(0,0,160,120,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());return pixels;};
 const auto source=scene(false,eye,false);assert(std::any_of(source.begin(),source.end(),[](unsigned char v){return v!=0;}));unsigned changed=0;
 for(float height:{120.f,-200.f})for(float side:{-3.f,3.f}){auto lens=view(height,side);auto original=scene(true,lens,false),fixed=scene(true,lens,true);unsigned red=0;for(unsigned i=0;i<fixed.size();i+=4)red+=fixed[i]>200;assert(red>10);changed+=original!=fixed;}
 assert(changed>0&&scene(false,eye,true)==source&&g->glGetError()==GL_NO_ERROR);
 std::cout<<"Orthographic faces GPU PASS: captured connected mattress/frame; top visible from both viewing sides/four head positions; cull mode restored, source pixels unchanged\n";
}
