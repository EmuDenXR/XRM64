#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <cassert>
#include <iostream>
#include <vector>
#include "RMGXRGameCameraPolicy.h"
#include "RMGXRDirectProjectionShader.h"
u8*HEADER=nullptr;
using M=rmgxr::camera::Matrix;
int main(int argc,char**argv){
 _putenv_s("RMG_XR_DIRECT_EYES","1");QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(fmt);surface.create();QOpenGLContext ctx;ctx.setFormat(fmt);assert(ctx.create()&&ctx.makeCurrent(&surface));auto*g=ctx.extraFunctions();g->initializeOpenGLFunctions();
 QOpenGLShaderProgram shader;auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;}");assert(shader.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));assert(shader.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 color;void main(){color=vec4(1,1,0,1);}"));assert(shader.link()&&shader.bind());
 const M lens{-2.37869263f,0,0,0,0,3.17158508f,0,0,0,0,-1.0027771f,-1,0,0,-20.0278168f,0};M fixed,old;assert(rmgxr::camera_policy::Inverse(lens.data(),fixed)&&rmgxr::camera::InversePerspective(lens.data(),old));auto eye=lens;eye[0]=-eye[0];
 // Asymmetric F-shaped artwork in original clip space, same captured W and Z.
 std::vector<float> vertices;auto rect=[&](float l,float b,float r,float t){for(auto xy:std::vector<std::array<float,2>>{{l,b},{r,b},{l,t},{l,t},{r,b},{r,t}}){vertices.push_back(xy[0]*379);vertices.push_back(xy[1]*379);vertices.push_back(360.024719f);vertices.push_back(379);}};rect(-.8f,-.6f,-.65f,.6f);rect(-.8f,.45f,-.2f,.6f);rect(-.8f,0,-.35f,.15f);
 GLuint vao,vbo,fbo,texture;g->glGenVertexArrays(1,&vao);g->glBindVertexArray(vao);g->glGenBuffers(1,&vbo);g->glBindBuffer(GL_ARRAY_BUFFER,vbo);g->glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(float),vertices.data(),GL_STATIC_DRAW);g->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);g->glEnableVertexAttribArray(0);g->glGenFramebuffers(1,&fbo);g->glBindFramebuffer(GL_FRAMEBUFFER,fbo);g->glGenTextures(1,&texture);g->glBindTexture(GL_TEXTURE_2D,texture);g->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,160,120,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);g->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);assert(g->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);g->glViewport(0,0,160,120);g->glDisable(GL_CULL_FACE);g->glDisable(GL_DEPTH_TEST);
 auto render=[&](bool native,const M&transform){g->glClearColor(0,0,0,0);g->glClear(GL_COLOR_BUFFER_BIT);g->glUniform1i(g->glGetUniformLocation(shader.programId(),"uRMGXRDirectProjectionEnabled"),native);g->glUniform1i(g->glGetUniformLocation(shader.programId(),"uRMGXRNativeCameraEnabled"),native);g->glUniform4fv(g->glGetUniformLocation(shader.programId(),"uRMGXRNativeClipFromGameClip"),4,transform.data());g->glDrawArrays(GL_TRIANGLES,0,int(vertices.size()/4));std::vector<unsigned char>pixels(160*120*4);g->glReadPixels(0,0,160,120,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());return pixels;};
 const auto source=render(false,fixed);const auto wrong=render(true,rmgxr::camera::Multiply(eye,old));assert(source!=wrong);
 assert(render(true,rmgxr::camera::Multiply(eye,fixed))==source);
 auto centroid=[](const std::vector<unsigned char>&pixels){double sum=0,n=0;for(unsigned y=0;y<120;++y)for(unsigned x=0;x<160;++x)if(pixels[(y*160+x)*4]){sum+=x;++n;}assert(n>100);return sum/n;};
 const double originalCentre=centroid(source);assert(originalCentre<80&&centroid(wrong)>80);
 for(unsigned side=0;side<2;++side){auto shifted=eye;shifted[8]=side?.025f:-.025f;const auto actual=render(true,rmgxr::camera::Multiply(shifted,fixed));assert(std::abs(centroid(actual)-(originalCentre-shifted[8]*80))<.6);}

 assert(render(false,old)==source&&g->glGetError()==GL_NO_ERROR);
 std::cout<<"Reflected lens GPU PASS: source F artwork pixel-identical in both native eyes at captured W379/Z360; old inverse mirrors it; source pixels unchanged\n";
}
