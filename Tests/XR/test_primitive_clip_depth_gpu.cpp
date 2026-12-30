#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <cassert>
#include <iostream>
#include "RMGXRPrimitiveClipDepth.h"
#include "RMGXRDirectProjectionShader.h"
#include "RMGXRNativeCameraMath.h"
int main(int argc,char**argv){
 float projection[16]={1.64880371f,-0.168136597f,-0.407592773f,-0.407333374f,0.f,-2.37966919f,0.168640137f,0.168533325f,0.748260498f,0.370513916f,0.898147583f,0.897583008f,-5100.95508f,-1883.79919f,-3751.33447f,-3728.99658f},model[16]={1.f,0.f,0.f,0.f,0.f,1.f,0.f,0.f,0.f,0.f,1.f,0.f,966.263672f,-122.f,4661.02148f,1.f},vertices[24]={-21.0183411f,-28.4319153f,31.4439983f,41.8096466f,-22.5148621f,-29.1729431f,30.0938988f,40.0144806f,-19.2172546f,-29.5092163f,29.4812069f,39.1998138f,-21.0183411f,-28.4319153f,31.4439983f,41.8096466f,-19.2172546f,-29.5092163f,29.4812069f,39.1998138f,-17.7207336f,-28.7681885f,30.8313084f,40.9949799f};
 const auto coefficients=rmgxr::primitive_clip_depth::Recover(projection,model,true);assert(coefficients[2]==1);
 assert(!rmgxr::primitive_clip_depth::Recover(projection,model,false)[2]);
 float bad[16];std::copy(projection,projection+16,bad);bad[2]+=.1f;assert(!rmgxr::primitive_clip_depth::Recover(bad,model,true)[2]);
 std::copy(model,model+16,bad);bad[3]=.1f;assert(!rmgxr::primitive_clip_depth::Recover(projection,bad,true)[2]);
 std::copy(projection,projection+16,bad);bad[2]=NAN;assert(!rmgxr::primitive_clip_depth::Recover(bad,model,true)[2]);
 QGuiApplication app(argc,argv);QSurfaceFormat format;format.setVersion(3,3);format.setProfile(QSurfaceFormat::CoreProfile);QOffscreenSurface surface;surface.setFormat(format);surface.create();QOpenGLContext context;context.setFormat(format);assert(context.create()&&context.makeCurrent(&surface));auto*g=context.extraFunctions();g->initializeOpenGLFunctions();_putenv_s("RMG_XR_DIRECT_EYES","1");
 auto source=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aPosition;uniform vec4 aModify;out vec4 result;void main(){gl_Position=aPosition;}");
 const auto at=source.rfind("gl_Position=rmgxrWorkingPosition;");assert(at!=std::string::npos);source.insert(at+std::string("gl_Position=rmgxrWorkingPosition;").size(),"result=gl_Position;");
 QOpenGLShaderProgram program;assert(program.addShaderFromSourceCode(QOpenGLShader::Vertex,source.c_str()));assert(program.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 c;void main(){c=vec4(1);}"));const char* varying="result";g->glTransformFeedbackVaryings(program.programId(),1,&varying,GL_INTERLEAVED_ATTRIBS);assert(program.link()&&program.bind());
 GLuint vao,buffers[2];g->glGenVertexArrays(1,&vao);g->glBindVertexArray(vao);g->glGenBuffers(2,buffers);g->glBindBuffer(GL_ARRAY_BUFFER,buffers[0]);g->glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);g->glEnableVertexAttribArray(0);g->glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,16,nullptr);g->glBindBuffer(GL_TRANSFORM_FEEDBACK_BUFFER,buffers[1]);g->glBufferData(GL_TRANSFORM_FEEDBACK_BUFFER,sizeof(vertices),nullptr,GL_STREAM_READ);g->glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER,0,buffers[1]);
 auto render=[&](bool native,bool recover,bool modified,const rmgxr::camera::Matrix&matrix){program.setUniformValue("uRMGXRDirectProjectionEnabled",int(native));program.setUniformValue("uRMGXRNativeCameraEnabled",int(native));program.setUniformValue("aModify",QVector4D(0,modified?1:0,0,0));g->glUniform3f(program.uniformLocation("uRMGXRPrimitiveClipDepth"),coefficients[0],coefficients[1],recover?1:0);g->glUniform4fv(program.uniformLocation("uRMGXRNativeClipFromGameClip"),4,matrix.data());g->glEnable(GL_RASTERIZER_DISCARD);g->glBeginTransformFeedback(GL_POINTS);g->glDrawArrays(GL_POINTS,0,6);g->glEndTransformFeedback();g->glDisable(GL_RASTERIZER_DISCARD);g->glFinish();std::array<float,24>result;const auto*data=static_cast<const float*>(g->glMapBufferRange(GL_TRANSFORM_FEEDBACK_BUFFER,0,sizeof(vertices),GL_MAP_READ_BIT));assert(data);std::copy(data,data+24,result.begin());assert(g->glUnmapBuffer(GL_TRANSFORM_FEEDBACK_BUFFER));return result;};
 bool reproduced=false;unsigned checks=0;
 for(float yaw:{-.6f,0.f,.6f})for(float eye:{-.032f,.032f}){
  rmgxr::camera::Matrix matrix{};matrix[0]=matrix[10]=std::cos(yaw);matrix[2]=-std::sin(yaw);matrix[8]=std::sin(yaw);matrix[5]=matrix[15]=1;matrix[12]=eye;
  const auto fixed=render(true,true,false,matrix),old=render(true,false,false,matrix),desktop=render(false,true,false,matrix),modified=render(true,true,true,matrix);
  for(unsigned v=0;v<6;++v)for(unsigned row=0;row<4;++row){double expected=0,oldExpected=0;for(unsigned k=0;k<4;++k){expected+=matrix[k*4+row]*(k==2?coefficients[0]*vertices[v*4+3]+coefficients[1]:vertices[v*4+k]);oldExpected+=matrix[k*4+row]*vertices[v*4+k];}assert(std::abs(fixed[v*4+row]-expected)<1e-4);assert(desktop[v*4+row]==vertices[v*4+row]);assert(std::abs(modified[v*4+row]-oldExpected)<1e-4);reproduced|=std::abs(fixed[v*4+row]-old[v*4+row])>.1f;++checks;}
 }
 assert(reproduced);assert(g->glGetError()==GL_NO_ERROR);
 // Tooie uses the triangle depth slot as a constant for finite skies.
 // The finite transform should ignore noisy clip Z, leaving source draws unchanged.
 const std::string skyInput=R"GLSL(#version 330 core
layout(location=0)in vec4 aPosition;
uniform vec4 aModify;
out vec4 vShadeColor;
noperspective out vec4 vShadeColorNoperspective;
void main(){
 gl_Position=aPosition;
 vShadeColor=vec4(0,.945,gl_VertexID==2?.5:0.,1.);
 vShadeColorNoperspective=vShadeColor;
}
)GLSL";
 const auto skySource=rmgxr::DirectProjectionVertex(skyInput);
 QOpenGLShaderProgram dome;
 assert(dome.addShaderFromSourceCode(QOpenGLShader::Vertex,skySource.c_str()));
 assert(dome.addShaderFromSourceCode(QOpenGLShader::Fragment,"#version 330 core\nout vec4 color; void main(){color=vec4(1);}"));
 const char* outputs[]={"gl_Position","vShadeColor"};
 g->glTransformFeedbackVaryings(dome.programId(),2,outputs,GL_INTERLEAVED_ATTRIBS);
 assert(dome.link()&&dome.bind());
 const float points[]={0,-3000,1500,100,10845,-3000,1501,100,10845,-3000,1502,100};
 g->glBufferData(GL_ARRAY_BUFFER,sizeof(points),points,GL_STATIC_DRAW);
 rmgxr::camera::Matrix id{};id[0]=id[5]=id[10]=id[15]=1;
 g->glUniform4fv(dome.uniformLocation("uRMGXRNativeClipFromGameClip"),4,id.data());
 for(int mode:{1,0}){
  dome.setUniformValue("uRMGXRNativeCameraEnabled",int(mode!=0));
  dome.setUniformValue("uRMGXRDirectProjectionEnabled",int(mode!=0));
  dome.setUniformValue("uRMGXRPrimitiveClipDepth",0.f,1.f,float(mode));
  g->glEnable(GL_RASTERIZER_DISCARD);g->glBeginTransformFeedback(GL_POINTS);
  g->glDrawArrays(GL_POINTS,0,3);g->glEndTransformFeedback();g->glDisable(GL_RASTERIZER_DISCARD);
  const auto* data=static_cast<const float*>(g->glMapBufferRange(GL_TRANSFORM_FEEDBACK_BUFFER,0,sizeof(vertices),GL_MAP_READ_BIT));
  assert(data);
  for(int i=0;i<3;++i){
   assert(data[i*8+2]==(mode?1.f:points[i*4+2]));
   assert(data[i*8+3]==points[i*4+3]);
  }
  assert(data[5]>.94f&&data[13]>.94f&&data[23]==1);
  assert(g->glUnmapBuffer(GL_TRANSFORM_FEEDBACK_BUFFER));
 }
 assert(g->glGetError()==GL_NO_ERROR);
 // RDP rectangles retain their independent shader path and have no triangle-only correction.
 auto rectangle=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aRectPosition;void main(){gl_Position=aRectPosition;}");assert(rectangle.find("uRMGXRPrimitiveClipDepth")==std::string::npos);QOpenGLShaderProgram rect;assert(rect.addShaderFromSourceCode(QOpenGLShader::Vertex,rectangle.c_str()));
 std::cout<<"Primitive clip-depth GPU PASS: "<<checks<<" captured vertex components across two eyes/three yaws; old geometry error reproduced; desktop, modified Z and disabled correction preserved; finite/projection/affine guards and rect shader PASS\n";
}
