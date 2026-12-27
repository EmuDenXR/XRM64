#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLExtraFunctions>
#include <QOpenGLContext>
#include "DepthVolumeGpu.hpp"
#include <array>
#include <cassert>
#include <cmath>
#include <iostream>
struct Api {QOpenGLExtraFunctions*g;
 template<class...A>auto AttachShader(A...args){return g->glAttachShader(args...);}
 template<class...A>auto BindFramebuffer(A...args){return g->glBindFramebuffer(args...);}
 template<class...A>auto BindVertexArray(A...args){return g->glBindVertexArray(args...);}
 template<class...A>auto BlendEquation(A...args){return g->glBlendEquation(args...);}
 template<class...A>auto BlendEquationSeparate(A...args){return g->glBlendEquationSeparate(args...);}
 template<class...A>auto BlendFuncSeparate(A...args){return g->glBlendFuncSeparate(args...);}
 template<class...A>auto Clear(A...args){return g->glClear(args...);}
 template<class...A>auto ClearStencil(A...args){return g->glClearStencil(args...);}
 template<class...A>auto ColorMask(A...args){return g->glColorMask(args...);}
 template<class...A>auto CompileShader(A...args){return g->glCompileShader(args...);}
 template<class...A>auto CreateProgram(A...args){return g->glCreateProgram(args...);}
 template<class...A>auto CreateShader(A...args){return g->glCreateShader(args...);}
 template<class...A>auto CullFace(A...args){return g->glCullFace(args...);}
 template<class...A>auto DeleteProgram(A...args){return g->glDeleteProgram(args...);}
 template<class...A>auto DeleteShader(A...args){return g->glDeleteShader(args...);}
 template<class...A>auto DeleteVertexArrays(A...args){return g->glDeleteVertexArrays(args...);}
 template<class...A>auto DepthFunc(A...args){return g->glDepthFunc(args...);}
 template<class...A>auto DepthMask(A...args){return g->glDepthMask(args...);}
 template<class...A>auto Disable(A...args){return g->glDisable(args...);}
 template<class...A>auto DrawArrays(A...args){return g->glDrawArrays(args...);}
 template<class...A>auto Enable(A...args){return g->glEnable(args...);}
 template<class...A>auto FrontFace(A...args){return g->glFrontFace(args...);}
 template<class...A>auto GenVertexArrays(A...args){return g->glGenVertexArrays(args...);}
 template<class...A>auto GetBooleanv(A...args){return g->glGetBooleanv(args...);}
 template<class...A>auto GetFramebufferAttachmentParameteriv(A...args){return g->glGetFramebufferAttachmentParameteriv(args...);}
 template<class...A>auto GetIntegerv(A...args){return g->glGetIntegerv(args...);}
 template<class...A>auto GetProgramiv(A...args){return g->glGetProgramiv(args...);}
 template<class...A>auto GetShaderiv(A...args){return g->glGetShaderiv(args...);}
 template<class...A>auto GetUniformLocation(A...args){return g->glGetUniformLocation(args...);}
 template<class...A>auto IsEnabled(A...args){return g->glIsEnabled(args...);}
 template<class...A>auto LinkProgram(A...args){return g->glLinkProgram(args...);}
 template<class...A>auto ShaderSource(A...args){return g->glShaderSource(args...);}
 template<class...A>auto StencilFunc(A...args){return g->glStencilFunc(args...);}
 template<class...A>auto StencilMask(A...args){return g->glStencilMask(args...);}
 template<class...A>auto StencilOp(A...args){return g->glStencilOp(args...);}
 template<class...A>auto Uniform1f(A...args){return g->glUniform1f(args...);}
 template<class...A>auto Uniform1i(A...args){return g->glUniform1i(args...);}
 template<class...A>auto Uniform4fv(A...args){return g->glUniform4fv(args...);}
 template<class...A>auto UseProgram(A...args){return g->glUseProgram(args...);}
 template<class...A>auto Viewport(A...args){return g->glViewport(args...);}
};
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat format;format.setVersion(3,3);format.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(format);surface.create();QOpenGLContext context;context.setFormat(format);assert(context.create()&&context.makeCurrent(&surface));auto*g=context.extraFunctions();g->initializeOpenGLFunctions();
 std::array<GLuint,2> fbo{},texture{},depth{};g->glGenFramebuffers(2,fbo.data());g->glGenTextures(2,texture.data());g->glGenRenderbuffers(2,depth.data());
 for(unsigned e=0;e<2;++e){g->glBindTexture(GL_TEXTURE_2D,texture[e]);g->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,128,128,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);g->glBindFramebuffer(GL_FRAMEBUFFER,fbo[e]);g->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture[e],0);g->glBindRenderbuffer(GL_RENDERBUFFER,depth[e]);g->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH24_STENCIL8,128,128);g->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,depth[e]);assert(g->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);}
 const float corners[][4]={{-.5,-.5,-.5,1},{.5,-.5,-.5,1},{.5,.5,-.5,1},{-.5,.5,-.5,1},{-.5,-.5,.5,1},{.5,-.5,.5,1},{.5,.5,.5,1},{-.5,.5,.5,1}};
 const unsigned indices[]={0,2,1,0,3,2,4,5,6,4,6,7,0,1,5,0,5,4,3,7,6,3,6,2,0,4,7,0,7,3,1,2,6,1,6,5};
 float vertices[36][4]{};for(unsigned i=0;i<36;++i)for(unsigned j=0;j<4;++j)vertices[i][j]=corners[indices[i]][j];
 GLuint vao=0,vbo=0;g->glGenVertexArrays(1,&vao);g->glBindVertexArray(vao);g->glGenBuffers(1,&vbo);g->glBindBuffer(GL_ARRAY_BUFFER,vbo);g->glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);g->glEnableVertexAttribArray(0);g->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);
 Api api{g};rmgxr::depth_volume::StencilVolume<Api> volume;std::array<std::array<float,16>,2> m{};for(unsigned e=0;e<2;++e){m[e][0]=m[e][5]=m[e][10]=m[e][15]=1;m[e][12]=e?.125f:0;}
 for(bool flip:{false,true})for(float sceneDepth:{.1f,.5f,.9f}){
  for(auto&matrix:m)matrix[5]=flip?-1.f:1.f;
  for(auto f:fbo){g->glBindFramebuffer(GL_FRAMEBUFFER,f);g->glViewport(0,0,128,128);g->glDisable(GL_SCISSOR_TEST);g->glColorMask(1,1,1,1);g->glDepthMask(1);g->glStencilMask(255);g->glClearColor(1,1,1,1);g->glClearDepthf(sceneDepth);g->glClearStencil(0);g->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);}
  g->glBindVertexArray(vao);g->glEnable(GL_DEPTH_TEST);g->glDepthFunc(GL_ALWAYS);g->glDepthMask(1);g->glEnable(GL_CULL_FACE);g->glCullFace(GL_BACK);g->glFrontFace(GL_CCW);g->glColorMask(1,0,1,0);
  unsigned callbacks=0;auto draw=[&]{++callbacks;g->glDrawArrays(GL_TRIANGLES,0,36);};
  assert(volume.DrawPass(&api,fbo,128,128,m,true,flip,.6f,draw));
  GLboolean mask[4]{};GLint func=0;g->glGetBooleanv(GL_COLOR_WRITEMASK,mask);g->glGetIntegerv(GL_DEPTH_FUNC,&func);assert(mask[0]&&!mask[1]&&mask[2]&&!mask[3]&&func==GL_ALWAYS);
  g->glCullFace(GL_FRONT);assert(volume.DrawPass(&api,fbo,128,128,m,false,flip,.6f,draw)&&callbacks==4);
  // Read the full color target once per eye. A separate GPU sync for
  // each pixel can exceed the test timeout on slower drivers.
  for(auto f:fbo){
   g->glBindFramebuffer(GL_READ_FRAMEBUFFER,f);
   std::array<unsigned char,128*128*4> rgba{};
   g->glReadPixels(0,0,128,128,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());
   for(unsigned y=0;y<128;++y)for(unsigned x=0;x<128;++x){
    const auto* rgb=rgba.data()+4*(y*128+x);
    const bool inside=x>=32+(f==fbo[1]?8:0)&&x<96+(f==fbo[1]?8:0)&&y>=32&&y<96;
    const int expected=sceneDepth==.5f&&inside?102:255;
    assert(std::abs(int(rgb[0])-expected)<=1&&rgb[3]==255);
   }
   float z=0;
   g->glReadPixels(64,64,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);
   assert(std::abs(z-sceneDepth)<.0001f);
  }
 }
 volume.Destroy(&api);assert(g->glGetError()==GL_NO_ERROR);
 std::cout<<"Depth volume GPU PASS: two eye offsets, only terrain inside volume darkens, foreground/beyond-volume surfaces unchanged, scene depth/alpha retained, callback counts and GL state restored\n";
}
