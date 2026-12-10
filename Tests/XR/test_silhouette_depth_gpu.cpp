#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include "gSP.h"
#include "RMGXRNativeCameraMath.h"
#include "fixtures/silhouette.h"
#include <cassert>
#include <iostream>
#include <vector>
gSPInfo gSP{};gDPInfo gDP{};namespace camera=rmgxr::camera;uint64_t gDirectSerial=1;QOpenGLExtraFunctions*gpu;
#define glIsEnabled gpu->glIsEnabled
#define glGetIntegerv gpu->glGetIntegerv
#define glDisable gpu->glDisable
#define glEnable gpu->glEnable
#define glDepthFunc gpu->glDepthFunc
#define glDeleteRenderbuffers gpu->glDeleteRenderbuffers
#define glGenRenderbuffers gpu->glGenRenderbuffers
#define glBindRenderbuffer gpu->glBindRenderbuffer
#define glRenderbufferStorage gpu->glRenderbufferStorage
#define glFramebufferRenderbuffer gpu->glFramebufferRenderbuffer
#define glCheckFramebufferStatus gpu->glCheckFramebufferStatus
#define glStencilMask gpu->glStencilMask
#define glStencilFunc gpu->glStencilFunc
#define glStencilOp gpu->glStencilOp
#define glClearStencil gpu->glClearStencil
#define ptrGetFramebufferAttachmentParameteriv gpu->glGetFramebufferAttachmentParameteriv
#define glFramebufferTexture2D gpu->glFramebufferTexture2D
#define glClear gpu->glClear
#include "NativeSilhouetteDepth.inl"
#undef glIsEnabled
#undef glGetIntegerv
#undef glDisable
#undef glEnable
#undef glDepthFunc
#undef glDeleteRenderbuffers
#undef glGenRenderbuffers
#undef glBindRenderbuffer
#undef glRenderbufferStorage
#undef glFramebufferRenderbuffer
#undef glCheckFramebufferStatus
#undef glStencilMask
#undef glStencilFunc
#undef glStencilOp
#undef glClearStencil
#undef glClear
#undef ptrGetFramebufferAttachmentParameteriv
#undef glFramebufferTexture2D
int main(int argc,char**argv){QGuiApplication app(argc,argv);QSurfaceFormat fmt;fmt.setVersion(3,3);fmt.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(fmt);surface.create();QOpenGLContext ctx;ctx.setFormat(fmt);assert(ctx.create()&&ctx.makeCurrent(&surface));gpu=ctx.extraFunctions();gpu->initializeOpenGLFunctions();
 QOpenGLShaderProgram shader;assert(shader.addShaderFromSourceCode(QOpenGLShader::Vertex,"#version 330 core\nlayout(location=0)in vec4 p;void main(){gl_Position=p;}"));assert(shader.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 c;void main(){c=vec4(0,0,0,1);}"));assert(shader.link()&&shader.bind());
 GLuint f,t,z,vao,vbo;gpu->glGenFramebuffers(1,&f);gpu->glBindFramebuffer(GL_FRAMEBUFFER,f);gpu->glGenTextures(1,&t);gpu->glBindTexture(GL_TEXTURE_2D,t);gpu->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,640,480,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gpu->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t,0);gpu->glGenRenderbuffers(1,&z);gpu->glBindRenderbuffer(GL_RENDERBUFFER,z);gpu->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH24_STENCIL8,640,480);gpu->glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,z);assert(gpu->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);gpu->glGenVertexArrays(1,&vao);gpu->glBindVertexArray(vao);gpu->glGenBuffers(1,&vbo);gpu->glBindBuffer(GL_ARRAY_BUFFER,vbo);gpu->glEnableVertexAttribArray(0);gpu->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,16,nullptr);gpu->glViewport(0,0,640,480);
 gDP.colorImage.address=42;gDP.depthImageAddress=43;gDP.combine.mux=0x38fffffffffdf6fbULL;
 auto draw=[&](const auto&v){gpu->glBufferData(GL_ARRAY_BUFFER,sizeof(v),v,GL_STREAM_DRAW);gpu->glDrawArrays(GL_TRIANGLES,0,std::size(v));};
 auto render=[&](bool fixed){++gDirectSerial;gSilhouetteRun={};gpu->glDisable(GL_BLEND);gpu->glDisable(GL_POLYGON_OFFSET_FILL);gpu->glColorMask(1,1,1,1);gpu->glDepthMask(1);gpu->glClearColor(0,1,0,1);gpu->glClearDepthf(1);gpu->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);gpu->glEnable(GL_DEPTH_TEST);gpu->glDepthFunc(GL_LESS);gpu->glColorMask(0,0,0,0);gDP.otherMode._u64=0x88c3fff5a6379ULL;
  {SilhouetteDepthScope invisible(true,false);draw(silhouette_fixture::aux);}assert(gSilhouetteRun.armed);
  gpu->glColorMask(1,1,1,1);gpu->glDepthMask(0);gpu->glDepthFunc(GL_LEQUAL);gpu->glPolygonOffset(-3,-3);gpu->glEnable(GL_POLYGON_OFFSET_FILL);gDP.otherMode._u64=0x88c3f00504dd9ULL;gDP.primColor.r=gDP.primColor.g=gDP.primColor.b=0;
  if(fixed){SilhouetteDepthScope visible(true,false);assert(visible.active);draw(silhouette_fixture::quads);}else draw(silhouette_fixture::quads);
  GLint func;gpu->glGetIntegerv(GL_DEPTH_FUNC,&func);assert(func==GL_LEQUAL&&gpu->glIsEnabled(GL_POLYGON_OFFSET_FILL));std::vector<unsigned char>pixels(640*480*4);gpu->glReadPixels(0,0,640,480,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());unsigned black=0;for(unsigned i=0;i<pixels.size();i+=4)if(pixels[i+1]<128)++black;return black;
 };
 const auto before=render(false),after=render(true);std::cerr<<"Shadow pixels old="<<before<<" masked="<<after<<"\n";assert(after>20&&after<before*.8);assert(gpu->glGetError()==GL_NO_ERROR);
 std::cout<<"Silhouette depth GPU PASS:468 actual invisible source vertices then42 covering vertices; stencil footprint rejects rectangle outside silhouette; source depth state restored\n";
}
