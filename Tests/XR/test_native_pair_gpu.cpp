#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <array>
#include <cassert>
#include <cstring>
#include <iostream>
#include "RMGXRDirectProjectionShader.h"
#include "RMGXRUniformLocations.h"
int main(int argc,char**argv){
 _putenv_s("RMG_XR_DIRECT_EYES","1");QGuiApplication app(argc,argv);
 QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);
 QOpenGLContext ctx;ctx.setFormat(fmt);assert(ctx.create());QOffscreenSurface surface;surface.setFormat(ctx.format());surface.create();assert(ctx.makeCurrent(&surface));
 auto*g=ctx.extraFunctions();g->initializeOpenGLFunctions();
 QOpenGLShaderProgram p;
 const auto vs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;}");
 assert(p.addShaderFromSourceCode(QOpenGLShader::Vertex,vs.c_str()));
 const auto fs=rmgxr::DirectProjectionFragment("#version 330 core\nfloat writeDepth();float writeDepth(){return gl_FragCoord.z*.8+.05;}out vec4 color;void main(){color=vec4(.25,.5,.75,1);gl_FragDepth=writeDepth();}");assert(p.addShaderFromSourceCode(QOpenGLShader::Fragment,fs.c_str()));assert(p.link());p.bind();
 GLuint fb,tex,depth,vao,vbo;g->glGenFramebuffers(1,&fb);g->glBindFramebuffer(GL_FRAMEBUFFER,fb);
 g->glGenTextures(1,&tex);g->glBindTexture(GL_TEXTURE_2D,tex);g->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,64,64,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);g->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
 g->glGenRenderbuffers(1,&depth);g->glBindRenderbuffer(GL_RENDERBUFFER,depth);g->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,64,64);g->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);assert(g->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
 g->glGenVertexArrays(1,&vao);g->glBindVertexArray(vao);g->glGenBuffers(1,&vbo);g->glBindBuffer(GL_ARRAY_BUFFER,vbo);
 const float vertices[]={-.7f,-.6f,-.3f,1,.65f,-.55f,.1f,1,-.1f,.7f,.3f,1};g->glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);g->glEnableVertexAttribArray(0);g->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,0,nullptr);
 g->glViewport(0,0,64,64);g->glEnable(GL_DEPTH_TEST);g->glDepthFunc(GL_LESS);g->glDepthMask(GL_TRUE);g->glDisable(GL_BLEND);g->glDisable(GL_CULL_FACE);
 const int enabled=p.uniformLocation("uRMGXRNativeCameraEnabled"),matrix=p.uniformLocation("uRMGXRNativeClipFromGameClip[0]");assert(enabled>=0&&matrix>=0);
 // Avoid plane preprocessing: direct gate is enabled only by the native branch
 // and original positions are already clip-space, as in the existing fixtures.
 p.setUniformValue("uRMGXRDirectProjectionEnabled",1);p.setUniformValue("uRMGXRScreenDepth",1);
 std::array<float,16>identity{};identity[0]=identity[5]=identity[10]=identity[15]=1;
 g->glUniform4fv(p.uniformLocation("uRMGXRDirectClipFromPlane"),4,identity.data());
 const float source[]={1,1,0,0};g->glUniform4fv(p.uniformLocation("uRMGXRDirectSourceToNdc"),1,source);
 struct Pixels{std::array<unsigned char,64*64*4>c{};std::array<float,64*64>z{};};
 auto draw=[&](int gate,const float*m){p.setUniformValue("uRMGXRDirectProjectionEnabled",gate==1?1:0);p.setUniformValue("uRMGXRScreenDepth",gate==1?1:0);g->glClearColor(0,0,0,0);g->glClearDepthf(1);g->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);if(m)g->glUniform4fv(matrix,4,m);g->glUniform1i(enabled,gate);g->glDrawArrays(GL_TRIANGLES,0,3);Pixels out;g->glReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,out.c.data());g->glReadPixels(0,0,64,64,GL_DEPTH_COMPONENT,GL_FLOAT,out.z.data());return out;};
 rmgxr::uniform_locations::Cache cache;cache.Register(p.programId());unsigned uploads=0,compared=0;
 auto query=[&](unsigned id,const char*name){return g->glGetUniformLocation(id,name);};
 auto upload=[&](int loc,const float*value){g->glUniform4fv(loc,8,value);++uploads;};
 const auto sourceBefore=draw(0,identity.data());
 for(unsigned frame=0;frame<24;++frame){
  std::array<std::array<float,16>,2>m{identity,identity};
  for(unsigned eye=0;eye<2;++eye){m[eye][0]=.75f+float(frame%4)*.05f;m[eye][5]=.8f+float(frame%3)*.04f;m[eye][12]=(eye?1.f:-1.f)*(.02f+frame*.001f);m[eye][14]=float(frame%5)*.01f;m[eye][4]=float(frame%3)*.03f;m[eye][3]=float(frame%4)*.015f;m[eye][7]=-float(frame%3)*.012f;}
  const unsigned before=uploads;Pixels leftPixels;
  for(unsigned eye=0;eye<2;++eye){
   const auto old=draw(1,m[eye].data());
   unsigned visible=0;for(unsigned pixel=0;pixel<64*64;++pixel)visible+=old.c[pixel*4+3]!=0;assert(visible>400);
   if(eye==0)leftPixels=old;else assert(leftPixels.c!=old.c);
   assert(cache.TryNativePair(p.programId(),m[0].data(),m[1].data(),query,upload));
   const auto fresh=draw(4+eye,nullptr);
   assert(old.c==fresh.c&&old.z==fresh.z);compared+=64*64;
   // An intervening special draw writes only legacy slots and gate1. It cannot
   // corrupt the retained pair, including when switching back to the same eye.
   draw(1,identity.data());assert(cache.TryNativePair(p.programId(),m[0].data(),m[1].data(),query,upload));
   const auto again=draw(4+eye,nullptr);assert(old.c==again.c&&old.z==again.z);
  }
  assert(uploads==before+1);
 }
 const auto sourceAfter=draw(0,identity.data());assert(sourceBefore.c==sourceAfter.c&&sourceBefore.z==sourceAfter.z);
 // Compare actual layered colour and depth against two ordinary passes,
 // with deliberately different projections to expose a swapped/held eye.
 if(ctx.hasExtension("GL_ARB_shader_viewport_layer_array")){
  std::array<std::array<float,16>,2> matrices{identity,identity};
  matrices[0][12]=-.18f;matrices[1][12]=.19f;matrices[1][14]=.05f;
  const Pixels reference[]={draw(1,matrices[0].data()),draw(1,matrices[1].data())};
  assert(reference[0].c!=reference[1].c);
  QOpenGLShaderProgram pair;
  const auto layered=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;void main(){gl_Position=aPosition;}",true);
  assert(pair.addShaderFromSourceCode(QOpenGLShader::Vertex,layered.c_str()));
  assert(pair.addShaderFromSourceCode(QOpenGLShader::Fragment,fs.c_str()));
  assert(pair.link()&&pair.bind());
  assert(pair.uniformLocation("uRMGXRLayerBase")>=0);
  pair.setUniformValue("uRMGXRNativeCameraEnabled",6);
  g->glUniform4fv(pair.uniformLocation("uRMGXRNativeClipPair[0]"),8,matrices[0].data());
  using Attach=void (APIENTRY *)(GLenum,GLenum,GLuint,GLint);
  const auto attach=reinterpret_cast<Attach>(ctx.getProcAddress("glFramebufferTexture"));
  assert(attach);
  GLuint layeredFbo, images[2];
  g->glGenFramebuffers(1,&layeredFbo);
  g->glBindFramebuffer(GL_FRAMEBUFFER,layeredFbo);
  g->glGenTextures(2,images);
  for(int i=0;i<2;i++){
   g->glBindTexture(GL_TEXTURE_2D_ARRAY,images[i]);
   g->glTexImage3D(GL_TEXTURE_2D_ARRAY,0,i?GL_DEPTH24_STENCIL8:GL_RGBA8,64,64,2,0,
                   i?GL_DEPTH_STENCIL:GL_RGBA,i?GL_UNSIGNED_INT_24_8:GL_UNSIGNED_BYTE,nullptr);
   attach(GL_FRAMEBUFFER,i?GL_DEPTH_STENCIL_ATTACHMENT:GL_COLOR_ATTACHMENT0,images[i],0);
  }
  assert(g->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
  // Exercise the production indexed path as well as the simple array
  // case. Use an offset inside the element buffer and a nonzero base.
  using Indexed=void (APIENTRY *)(GLenum,GLsizei,GLenum,const void*,GLsizei,GLint);
  const auto drawIndexed=reinterpret_cast<Indexed>(ctx.getProcAddress("glDrawElementsInstancedBaseVertex"));
  assert(drawIndexed);
  GLuint indices=0;g->glGenBuffers(1,&indices);g->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,indices);
  const GLushort corners[]={0,1,2,3};
  g->glBufferData(GL_ELEMENT_ARRAY_BUFFER,sizeof(corners),corners,GL_STATIC_DRAW);
  for(bool indexed : {false,true}){
   attach(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,images[0],0);
   attach(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,images[1],0);
   g->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
   if(indexed)drawIndexed(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,reinterpret_cast<void*>(sizeof(GLushort)),2,-1);
   else g->glDrawArraysInstanced(GL_TRIANGLES,0,3,2);
   for(int i=0;i<2;i++){
    g->glFramebufferTextureLayer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,images[0],0,i);
    g->glFramebufferTextureLayer(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,images[1],0,i);
    Pixels actual;
    g->glReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,actual.c.data());
    g->glReadPixels(0,0,64,64,GL_DEPTH_COMPONENT,GL_FLOAT,actual.z.data());
    assert(reference[i].c==actual.c&&reference[i].z==actual.z);
   }
  }
  g->glDeleteBuffers(1,&indices);
  g->glBindFramebuffer(GL_FRAMEBUFFER,fb);
  g->glDeleteFramebuffers(1,&layeredFbo);g->glDeleteTextures(2,images);
  assert(p.bind());
  std::cout<<"Two layered eyes match colour and depth from ordinary passes\n";
 }
 // Relink/recreate lifetime must force both matrices back into the GPU.
 cache.Register(p.programId());assert(cache.TryNativePair(p.programId(),identity.data(),identity.data(),query,upload));assert(uploads==25);
 QOpenGLShaderProgram rect;
 const auto rvs=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aRectPosition;void main(){gl_Position=aRectPosition;}");
 assert(rect.addShaderFromSourceCode(QOpenGLShader::Vertex,rvs.c_str()));
 assert(rect.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 color;void main(){color=vec4(1);}"));assert(rect.link());
 cache.Register(rect.programId());assert(!cache.TryNativePair(rect.programId(),identity.data(),identity.data(),query,upload));assert(uploads==25);
 assert(g->glGetError()==GL_NO_ERROR);
 std::cout<<"Native combined GPU PASS: "<<compared<<" exact pixel/depth comparisons, both eyes/24 changes, legacy special draws/source unchanged;24pair uploads vs48 baseline eye matrices;48 intervening special matrices retained\n";
}
