#include "LiveGlFormat.hpp"
#include "StandaloneSbsEnvironment.hpp"
#include "RMGXRDirectProjectionShader.h"
#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLFramebufferObject>
#include <cassert>
#include <iostream>
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);
 const auto old=qgetenv("RMG_XR_DIRECT_EYES");const bool present=qEnvironmentVariableIsSet("RMG_XR_DIRECT_EYES");
 qunsetenv("RMG_XR_DIRECT_EYES");
 const std::string vertex="#version 330 core\nconst vec2 p[3]=vec2[3](vec2(-.8,-.8),vec2(.8,-.8),vec2(0,.8));void main(){gl_Position=vec4(p[gl_VertexID],0,1);}";
 assert(rmgxr::DirectProjectionVertex(vertex)==vertex); // Former cold-flat compilation lacks the eye uniforms.
 XR::StandaloneSbsEnvironment prepared;prepared.Begin(true);
 const auto wrapped=rmgxr::DirectProjectionVertex(vertex);
 assert(wrapped.find("uRMGXRDirectProjectionEnabled")!=std::string::npos);
 assert(qgetenv("RMG_XR_GENERIC_PROJECTION")=="1");
 QSurfaceFormat initial;initial.setVersion(3,3);initial.setRenderableType(QSurfaceFormat::OpenGLES);
 auto format=XR::LiveGlFormat(initial);assert(format.majorVersion()==4&&format.minorVersion()==5&&format.renderableType()==QSurfaceFormat::OpenGL);
 QOpenGLContext context;context.setFormat(format);assert(context.create());
 QOffscreenSurface surface;surface.setFormat(context.format());surface.create();assert(context.makeCurrent(&surface));
 auto*g=context.extraFunctions();g->initializeOpenGLFunctions();
 const auto renderer=reinterpret_cast<const char*>(g->glGetString(GL_RENDERER));
 const auto version=reinterpret_cast<const char*>(g->glGetString(GL_VERSION));
 if(!renderer||!version)return 1;
 std::cout<<"GL_RENDERER="<<renderer<<" GL_VERSION="<<version<<std::endl;
 if(qEnvironmentVariableIsSet("XRM64_REQUIRE_LLVMPIPE")){
  const auto actual=context.format();
  if(!QByteArray(renderer).toLower().contains("llvmpipe")||context.isOpenGLES()||
     actual.version()<format.version()||actual.profile()!=QSurfaceFormat::CompatibilityProfile){
   std::cerr<<"Expected Mesa llvmpipe with desktop OpenGL 4.5 compatibility or higher\n";
   return 1;
  }
 }
 QOpenGLShaderProgram program;assert(program.addShaderFromSourceCode(QOpenGLShader::Vertex,wrapped.c_str()));
 assert(program.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 color;void main(){color=vec4(1,0,0,1);}"));
 assert(program.link()&&program.bind());assert(program.uniformLocation("uRMGXRDirectProjectionEnabled")>=0);
 QOpenGLFramebufferObject target(32,32);assert(target.bind());g->glViewport(0,0,32,32);g->glDisable(GL_DEPTH_TEST);g->glDisable(GL_CULL_FACE);
 GLuint vao=0;g->glGenVertexArrays(1,&vao);g->glBindVertexArray(vao);
 GLfloat matrix[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
 g->glUniform4fv(program.uniformLocation("uRMGXRDirectClipFromPlane"),4,matrix);
 g->glUniform4f(program.uniformLocation("uRMGXRDirectSourceToNdc"),1,1,0,0);
 for(int enabled:{0,1,0,1}){
  g->glUniform1i(program.uniformLocation("uRMGXRDirectProjectionEnabled"),enabled);
  g->glClearColor(0,0,0,1);g->glClear(GL_COLOR_BUFFER_BIT);g->glDrawArrays(GL_TRIANGLES,0,3);
  unsigned char pixel[4]{};g->glReadPixels(16,16,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]>240&&pixel[1]<10);
  assert(qgetenv("RMG_XR_DIRECT_EYES")=="1");
 }
 prepared.End();if(present)qputenv("RMG_XR_DIRECT_EYES",old);else qunsetenv("RMG_XR_DIRECT_EYES");
 std::cout<<"Cold Flat -> VR GPU PASS: prepared 4.5 context, first Flat shader accepts late eye uniforms, pixels survive Flat/VR/Flat/VR without recompilation\n";
}
