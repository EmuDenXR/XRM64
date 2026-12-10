#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <cassert>
#include <iostream>
#include <vector>
#include "RMGXROrthographicScene.h"
#include "RMGXRDirectProjectionShader.h"
using M=rmgxr::camera::Matrix;
int main(int argc,char**argv){
 _putenv_s("RMG_XR_DIRECT_EYES","1");QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(fmt);surface.create();QOpenGLContext ctx;ctx.setFormat(fmt);assert(ctx.create()&&ctx.makeCurrent(&surface));auto*g=ctx.extraFunctions();g->initializeOpenGLFunctions();
 QOpenGLShaderProgram shader;auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;}");assert(shader.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(shader.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 color;void main(){color=vec4(1,1,0,1);}"));assert(shader.link()&&shader.bind());
 const M p{.00624084473f,0,0,0,0,.00833129883f,0,0,0,0,-.00221252441f,0,0,0,-.114883423f,.999893188f};
 M model{.707092285f,-.499979496f,.499979496f,0,0,.707092285f,.707092285f,0,-.707092285f,-.499979496f,.499979496f,0,-11.3137054f,-59.8822479f,-75.8822479f,1};rmgxr::orthographic_scene::Camera camera;assert(camera.Seed(p.data(),model.data(),3000000));auto fixed=camera.inverse;
 M eye{1,0,0,0,0,1.3333333f,0,0,0,0,-1.0002f,-1,0,0,-.2f,0};
 // Asymmetric F-shaped artwork in original clip space, same captured W and Z.
 std::vector<float> vertices;auto rect=[&](float l,float b,float r,float t){for(auto xy:std::vector<std::array<float,2>>{{l,b},{r,b},{l,t},{l,t},{r,b},{r,t}}){vertices.push_back(xy[0]*p[15]);vertices.push_back(xy[1]*p[15]);vertices.push_back(-.4f*p[15]);vertices.push_back(p[15]);}};rect(-.8f,-.6f,-.65f,.6f);rect(-.8f,.45f,-.2f,.6f);rect(-.8f,0,-.35f,.15f);
 GLuint vao,vbo,fbo,texture;g->glGenVertexArrays(1,&vao);g->glBindVertexArray(vao);g->glGenBuffers(1,&vbo);g->glBindBuffer(GL_ARRAY_BUFFER,vbo);g->glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(float),vertices.data(),GL_STATIC_DRAW);g->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);g->glEnableVertexAttribArray(0);g->glGenFramebuffers(1,&fbo);g->glBindFramebuffer(GL_FRAMEBUFFER,fbo);g->glGenTextures(1,&texture);g->glBindTexture(GL_TEXTURE_2D,texture);g->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,160,120,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);g->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);assert(g->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);g->glViewport(0,0,160,120);g->glDisable(GL_CULL_FACE);g->glDisable(GL_DEPTH_TEST);
 auto render=[&](bool native,const M&transform){g->glClearColor(0,0,0,0);g->glClear(GL_COLOR_BUFFER_BIT);g->glUniform1i(g->glGetUniformLocation(shader.programId(),"uRMGXRDirectProjectionEnabled"),native);g->glUniform1i(g->glGetUniformLocation(shader.programId(),"uRMGXRNativeCameraEnabled"),native);g->glUniform4fv(g->glGetUniformLocation(shader.programId(),"uRMGXRNativeClipFromGameClip"),4,transform.data());g->glDrawArrays(GL_TRIANGLES,0,int(vertices.size()/4));std::vector<unsigned char>pixels(160*120*4);g->glReadPixels(0,0,160,120,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());return pixels;};
 const auto source=render(false,fixed);const auto native=render(true,rmgxr::camera::Multiply(eye,fixed));assert(source!=native);
 auto centroid=[](const std::vector<unsigned char>&pixels){double sum=0,n=0;for(unsigned y=0;y<120;++y)for(unsigned x=0;x<160;++x)if(pixels[(y*160+x)*4]){sum+=x;++n;}assert(n>100);return sum/n;};
 const double centre=centroid(native);auto left=eye,right=eye;left[8]=-.03f;right[8]=.03f;
 assert(centroid(render(true,rmgxr::camera::Multiply(left,fixed)))>centre+1);
 assert(centroid(render(true,rmgxr::camera::Multiply(right,fixed)))<centre-1);
 M head{};head[0]=head[5]=head[10]=head[15]=1;head[12]=30;
 assert(centroid(render(true,rmgxr::camera::Multiply(rmgxr::camera::Multiply(eye,head),fixed)))>centre+2);
 assert(render(false,fixed)==source&&g->glGetError()==GL_NO_ERROR);
 std::cout<<"Orthographic GPU PASS: production native shader, captured lens/rigid camera, visible geometry, binocular disparity, head translation and source pixel identity\n";
}
