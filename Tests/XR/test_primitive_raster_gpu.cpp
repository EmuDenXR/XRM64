#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <cassert>
#include <iostream>
#include "RMGXRScreenDepthGeometry.h"
#include "RMGXRPrimitiveClipDepth.h"
#include "RMGXRPrimitiveRasterAnchor.h"
#include "RMGXRCameraProjectionFactor.h"
#include "RMGXRScreenDepthProbe.h"
#include "RMGXRDirectProjectionShader.h"
int main(int argc,char**argv){
 QGuiApplication app(argc,argv);QSurfaceFormat format;format.setVersion(3,3);format.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(format);surface.create();QOpenGLContext context;context.setFormat(format);assert(context.create()&&context.makeCurrent(&surface));auto*g=context.extraFunctions();g->initializeOpenGLFunctions();_putenv_s("RMG_XR_DIRECT_EYES","1");
 const float p[]={4.35447693f,1.81889343f,.599029541f,.598648071f,0,-7.05247498f,.371612549f,.371383667f,-3.67315674f,2.15628052f,.710144043f,.709701538f,-4770.4541f,-8681.65137f,-2390.19385f,-2368.70654f};
 const float model[]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1},origin[]={-.00390625f,-.0444335938f,60.8122559f,80.7521973f};
 const auto depth=rmgxr::primitive_clip_depth::Recover(p,model,true);assert(depth[2]);
 const float scale[]={160,120,.499023438f},trans[]={160,120,.499023438f};
 const float input[]={168,160,.501342773f,1,194,160,.501342773f,1,194,186,.501342773f,1,168,160,.501342773f,1,194,186,.501342773f,1,168,186,.501342773f,1};
 auto source=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aRectPosition;out vec4 result;void main(){gl_Position=aRectPosition;}");
 const auto at=source.rfind("}");assert(at!=std::string::npos);source.insert(at,"result=gl_Position;");
 QOpenGLShaderProgram program;assert(program.addShaderFromSourceCode(QOpenGLShader::Vertex,source.c_str()));assert(program.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 c;void main(){c=vec4(1);}"));const char*varying="result";g->glTransformFeedbackVaryings(program.programId(),1,&varying,GL_INTERLEAVED_ATTRIBS);assert(program.link()&&program.bind());
 GLuint vao,buffers[2];g->glGenVertexArrays(1,&vao);g->glBindVertexArray(vao);g->glGenBuffers(2,buffers);g->glBindBuffer(GL_ARRAY_BUFFER,buffers[0]);g->glBufferData(GL_ARRAY_BUFFER,sizeof(input),input,GL_STATIC_DRAW);g->glEnableVertexAttribArray(0);g->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,16,nullptr);g->glBindBuffer(GL_TRANSFORM_FEEDBACK_BUFFER,buffers[1]);g->glBufferData(GL_TRANSFORM_FEEDBACK_BUFFER,sizeof(input),nullptr,GL_STREAM_READ);g->glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER,0,buffers[1]);
 auto render=[&](bool native,const rmgxr::camera::Matrix&matrix){program.setUniformValue("uRMGXRDirectProjectionEnabled",int(native));program.setUniformValue("uRMGXRNativeCameraEnabled",int(native));g->glUniform4fv(program.uniformLocation("uRMGXRNativeClipFromGameClip"),4,matrix.data());g->glEnable(GL_RASTERIZER_DISCARD);g->glBeginTransformFeedback(GL_POINTS);g->glDrawArrays(GL_POINTS,0,6);g->glEndTransformFeedback();g->glDisable(GL_RASTERIZER_DISCARD);g->glFinish();std::array<float,24>result;const auto*data=static_cast<const float*>(g->glMapBufferRange(GL_TRANSFORM_FEEDBACK_BUFFER,0,sizeof(input),GL_MAP_READ_BIT));assert(data);std::copy(data,data+24,result.begin());assert(g->glUnmapBuffer(GL_TRANSFORM_FEEDBACK_BUFFER));return result;};
 unsigned checks=0;bool reproduced=false;
 for(float yaw:{-.6f,0.f,.6f})for(float eye:{-.032f,.032f}){
  rmgxr::camera::Matrix head{};head[0]=head[10]=std::cos(yaw);head[2]=-std::sin(yaw);head[8]=std::sin(yaw);head[5]=head[15]=1;head[12]=eye;
  rmgxr::camera::Matrix lens;assert(rmgxr::camera::InverseCameraProjection(p,lens,true));const auto m=rmgxr::camera::Multiply(head,lens);
  rmgxr::primitive_raster::Anchor a;a.Observe(21120,3733504,1024,p,origin,scale,trans,depth,.501708984f,{m,m});std::array<rmgxr::camera::Matrix,2>focus;assert(a.Resolve(21120,3733504,1024,p,scale,trans,{168,160,194,186},.501342773f,focus));
  rmgxr::camera::Matrix originalRaster;assert(rmgxr::screen_geometry::RasterToClip(scale,trans,originalRaster));const auto oldMatrix=rmgxr::camera::Multiply(m,originalRaster);
  auto fixed=render(true,focus[0]),old=render(true,oldMatrix),desktop=render(false,focus[0]);
  for(unsigned i=0;i<6;++i)for(unsigned r=0;r<4;++r){const double clip[]={input[i*4]/160.-1,1-input[i*4+1]/120.,double(depth[0])+depth[1]/origin[3],1};double expected=0;for(unsigned k=0;k<4;++k)expected+=m[k*4+r]*clip[k];assert(std::abs(fixed[i*4+r]-expected)<.00001);assert(desktop[i*4+r]==input[i*4+r]);reproduced|=std::abs(fixed[i*4+r]-old[i*4+r])>.01;++checks;}
 }
 assert(reproduced);assert(g->glGetError()==GL_NO_ERROR);
 std::cout<<"Primitive raster actual rectangle shader GPU PASS: "<<checks<<" components both eyes/three head yaws; same-frame nearby focus plane, old raster-depth mismatch reproduced, source output untouched\n";
}
