#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <cassert>
#include <iostream>
#include "RMGXRScreenDepthGeometry.h"
#include "RMGXRPrimitiveClipDepth.h"
#include "RMGXRScreenDepthProbe.h"
#include "RMGXRDirectProjectionShader.h"
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat format;format.setVersion(3,3);format.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(format);surface.create();QOpenGLContext context;context.setFormat(format);assert(context.create()&&context.makeCurrent(&surface));auto*g=context.extraFunctions();g->initializeOpenGLFunctions();_putenv_s("RMG_XR_DIRECT_EYES","1");
 // Reconstructed pole reference from frame 11494 bounds/W range, plus a
 // representative attached cloth edge on the same geometric clip plane.
 const float p[16]={-1.52282715f,-.0489349365f,-.540924072f,-.540588379f,0,-2.4125061f,.0374908447f,.0374603271f,.979522705f,-.0760803223f,-.840957642f,-.840438843f,-561.408325f,183.851013f,3873.92212f,3891.49536f};
 const float model[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
 const auto depth=rmgxr::primitive_clip_depth::Recover(p,model,true);assert(depth[2]);
 const float input[]={159.5f,82,.971923828f*376.319824f,376.319824f,160.5f,82,.971923828f*376.319824f,376.319824f,160.5f,116,.971923828f*378.036316f,378.036316f,159.5f,82,.971923828f*376.319824f,376.319824f,160.5f,116,.971923828f*378.036316f,378.036316f,159.5f,116,.971923828f*378.036316f,378.036316f};
 auto source=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;uniform vec4 aModify;out vec4 result;void main(){gl_Position=aPosition;}");
 const auto at=source.rfind("gl_Position=rmgxrWorkingPosition;");assert(at!=std::string::npos);source.insert(at+std::string("gl_Position=rmgxrWorkingPosition;").size(),"result=gl_Position;");
 QOpenGLShaderProgram program;assert(program.addShaderFromSourceCode(QOpenGLShader::Vertex,source.c_str()));assert(program.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 c;void main(){c=vec4(1);}"));const char*varying="result";g->glTransformFeedbackVaryings(program.programId(),1,&varying,GL_INTERLEAVED_ATTRIBS);assert(program.link()&&program.bind());
 GLuint vao,buffers[2];g->glGenVertexArrays(1,&vao);g->glBindVertexArray(vao);g->glGenBuffers(2,buffers);g->glBindBuffer(GL_ARRAY_BUFFER,buffers[0]);g->glBufferData(GL_ARRAY_BUFFER,sizeof(input),input,GL_STATIC_DRAW);g->glEnableVertexAttribArray(0);g->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,16,nullptr);g->glBindBuffer(GL_TRANSFORM_FEEDBACK_BUFFER,buffers[1]);g->glBufferData(GL_TRANSFORM_FEEDBACK_BUFFER,sizeof(input),nullptr,GL_STREAM_READ);g->glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER,0,buffers[1]);
 auto render=[&](bool native,bool reconstruct,bool xy,bool z,int mode,const rmgxr::camera::Matrix&matrix){program.setUniformValue("uRMGXRDirectProjectionEnabled",int(native));program.setUniformValue("uRMGXRNativeCameraEnabled",int(native));program.setUniformValue("aModify",QVector4D(xy?1:0,z?1:0,0,0));g->glUniform3f(program.uniformLocation("uRMGXRPrimitiveClipDepth"),depth[0],depth[1],float(mode));g->glUniform4f(program.uniformLocation("uRMGXRScreenXYClip"),reconstruct?1.f/160:0,reconstruct?-1.f/120:0,reconstruct?-1:0,reconstruct?1:0);g->glUniform4fv(program.uniformLocation("uRMGXRNativeClipFromGameClip"),4,matrix.data());g->glEnable(GL_RASTERIZER_DISCARD);g->glBeginTransformFeedback(GL_POINTS);g->glDrawArrays(GL_POINTS,0,6);g->glEndTransformFeedback();g->glDisable(GL_RASTERIZER_DISCARD);g->glFinish();std::array<float,24>result;const auto*data=static_cast<const float*>(g->glMapBufferRange(GL_TRANSFORM_FEEDBACK_BUFFER,0,sizeof(input),GL_MAP_READ_BIT));assert(data);std::copy(data,data+24,result.begin());assert(g->glUnmapBuffer(GL_TRANSFORM_FEEDBACK_BUFFER));return result;};
 unsigned checks=0;bool reproduced=false;
 for(float yaw:{-.6f,0.f,.6f})for(float eye:{-.032f,.032f}){
  rmgxr::camera::Matrix m{};m[0]=m[10]=std::cos(yaw);m[2]=-std::sin(yaw);m[8]=std::sin(yaw);m[5]=m[15]=1;m[12]=eye;
  auto fixed=render(true,true,true,false,2,m),old=render(true,true,true,false,1,m),desktop=render(false,true,true,false,2,m),zEdited=render(true,true,true,true,2,m),disabled=render(true,true,true,false,0,m),noScreen=render(true,false,true,false,2,m);
  for(unsigned i=0;i<6;++i)for(unsigned r=0;r<4;++r){double expected=0,raw=0,screen=0;for(unsigned c=0;c<4;++c){float v=input[i*4+c],unmodified=v;if(c==0)v=(input[i*4]/160-1)*input[i*4+3];if(c==1)v=(1-input[i*4+1]/120)*input[i*4+3];screen+=m[c*4+r]*v;if(c==2)v=depth[0]*input[i*4+3]+depth[1];expected+=m[c*4+r]*v;raw+=m[c*4+r]*unmodified;}
   assert(std::abs(fixed[i*4+r]-expected)<.0002);assert(std::abs(old[i*4+r]-screen)<.0002);assert(std::abs(disabled[i*4+r]-screen)<.0002);assert(std::abs(zEdited[i*4+r]-raw)<.0002);assert(std::abs(noScreen[i*4+r]-raw)<.0002);assert(desktop[i*4+r]==input[i*4+r]);reproduced|=std::abs(expected-screen)>.1;++checks;
  }
 }
 assert(reproduced);assert(g->glGetError()==GL_NO_ERROR);
 const float poleDepth=depth[0]+depth[1]/376.319824f;assert(poleDepth>.946&&poleDepth<.948); // Same range as cloth .946612--.947560.
 std::cout<<"Screen original-W shader GPU PASS: "<<checks<<" reference pole components, both eyes/three yaws; geometric cloth depth range, old separation reproduced, raster-only mode/desktop/modified-Z/no-screen/reset bypasses preserved\n";
}
