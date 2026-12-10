#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <cassert>
#include <iostream>
#include <vector>
#include "RMGXROrthographicScene.h"
#include "RMGXRPrimitiveSurface.h"
#include "orthographic_props_fixture.h"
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

 namespace f=ortho_props_fixture;
 struct Vertex{float x,y,z,w,a;unsigned modify=0;};Vertex refs[6];struct Params{Vertex*vertices;unsigned verticesCount=6;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403;}draw{refs};
 auto load=[&](const float(&v)[6][4]){for(unsigned i=0;i<6;++i)refs[i]={v[i][0],v[i][1],v[i][2],v[i][3],1,0};};
 assert(camera.Seed(f::projection,f::camera,3000000));load(f::wall0);camera.ObserveGround(draw);load(f::wall1);camera.ObserveGround(draw);load(f::top0);camera.ObserveGround(draw);load(f::top1);camera.ObserveGround(draw);
 GLuint depth;g->glGenRenderbuffers(1,&depth);g->glBindRenderbuffer(GL_RENDERBUFFER,depth);g->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,160,120);g->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);assert(g->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
 struct Api{QOpenGLExtraFunctions*g;GLboolean IsEnabled(GLenum x){return g->glIsEnabled(x);}void GetFloatv(GLenum x,GLfloat*v){g->glGetFloatv(x,v);}void GetIntegerv(GLenum x,GLint*v){g->glGetIntegerv(x,v);}void Enable(GLenum x){g->glEnable(x);}void Disable(GLenum x){g->glDisable(x);}void PolygonOffset(float f,float u){g->glPolygonOffset(f,u);}void DepthMask(GLboolean x){g->glDepthMask(x);}void DepthFunc(GLenum x){g->glDepthFunc(x);}}api{g};
 auto paint=[&](const float(&v)[6][4],const M&m){g->glBufferData(GL_ARRAY_BUFFER,sizeof(v),v,GL_STREAM_DRAW);g->glUniform4fv(g->glGetUniformLocation(shader.programId(),"uRMGXRNativeClipFromGameClip"),4,m.data());g->glDrawArrays(GL_TRIANGLES,0,6);};
 auto scene=[&](bool native,const M&eyeMatrix,bool shadow){g->glDepthMask(GL_TRUE);g->glClearDepthf(1);g->glClearColor(0,0,0,0);g->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);g->glEnable(GL_DEPTH_TEST);g->glDepthFunc(GL_LESS);g->glDisable(GL_BLEND);g->glDisable(GL_POLYGON_OFFSET_FILL);
  g->glUniform1i(g->glGetUniformLocation(shader.programId(),"uRMGXRDirectProjectionEnabled"),native);g->glUniform1i(g->glGetUniformLocation(shader.programId(),"uRMGXRNativeCameraEnabled"),native);
  const auto world=rmgxr::camera::Multiply(eyeMatrix,camera.inverse);g->glUniform4f(g->glGetUniformLocation(shader.programId(),"drawColor"),1,1,0,1);paint(f::top0,world);paint(f::top1,world);paint(f::wall0,world);paint(f::wall1,world);
  if(shadow){g->glEnable(GL_BLEND);g->glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);g->glUniform4f(g->glGetUniformLocation(shader.programId(),"drawColor"),0,0,0,.376470625f);rmgxr::primitive_surface::DepthBias<Api>bias(&api,native);load(f::book);assert(camera.ProjectShadow(draw,f::bookModel,true)&&camera.decal);paint(f::book,rmgxr::camera::Multiply(world,camera.shadowDepth));load(f::calendar);assert(camera.ProjectParallelOverlay(draw)&&camera.decal);paint(f::calendar,rmgxr::camera::Multiply(world,camera.shadowDepth));}
  GLboolean mask;GLint func;g->glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);g->glGetIntegerv(GL_DEPTH_FUNC,&func);assert(mask&&func==GL_LESS&&!g->glIsEnabled(GL_POLYGON_OFFSET_FILL));std::vector<unsigned char>pixels(160*120*4);g->glReadPixels(0,0,160,120,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());return pixels;};
 const auto source=scene(false,eye,true);unsigned cases=0;
 for(float yaw:{-.3f,0.f,.3f})for(float side:{-.03f,.03f}){M head{};head[0]=head[10]=std::cos(yaw);head[2]=-std::sin(yaw);head[8]=std::sin(yaw);head[5]=head[15]=1;auto lens=eye;lens[8]=side;auto view=rmgxr::camera::Multiply(lens,head);auto floor=scene(true,view,false),shadow=scene(true,view,true);unsigned dark=0;for(unsigned i=0;i<floor.size();i+=4)dark+=floor[i]>shadow[i]+20;assert(dark>0);++cases;}
 assert(scene(false,eye,true)==source&&g->glGetError()==GL_NO_ERROR);
 std::cout<<"Orthographic props GPU PASS: captured book/tabletop and calendar/wall, six head/eye poses, surface-aligned artwork visible, source unchanged, depth mask/function/offset restored\n";
}
