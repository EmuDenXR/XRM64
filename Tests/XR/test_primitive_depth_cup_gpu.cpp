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
 // Actual 1.13H frame 9333 cup camera/model. The original drawer replaces
 // clip Z with constant RDP primitive window depth even for depth test+write.
 float projection[16]={-1.7436676f,-.0632476807f,-.268371582f,-.268203735f,0,-2.402771f,.0972747803f,.0972137451f,.487930298f,-.226028442f,-.959030151f,-.958435059f,2550.93994f,-76.546402f,2447.26196f,2465.72656f};
 float model[16]={.0956420898f,0,-.0291900635f,0,0,.0999908447f,0,0,.0291900635f,0,.0956420898f,0,1994.79492f,-248,1907.57715f,1};
 float vertices[24]{},reference[24]{};
 const float points[6][4]={{-10,0,-10,1},{10,0,-10,1},{10,0,10,1},{-10,0,-10,1},{10,0,10,1},{-10,0,10,1}};
 // Ground and cup share local y=0. CPU P*M is an independent geometric oracle.
 for(unsigned v=0;v<6;++v){double world[4]{};for(unsigned r=0;r<4;++r)for(unsigned k=0;k<4;++k)world[r]+=double(model[k*4+r])*points[v][k];for(unsigned r=0;r<4;++r){double clip=0;for(unsigned k=0;k<4;++k)clip+=double(projection[k*4+r])*world[k];reference[v*4+r]=vertices[v*4+r]=float(clip);}vertices[v*4+2]=.864013671875f*vertices[v*4+3];}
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
  for(unsigned v=0;v<6;++v)for(unsigned row=0;row<4;++row){double expected=0,oldExpected=0;for(unsigned k=0;k<4;++k){expected+=matrix[k*4+row]*(k==2?coefficients[0]*vertices[v*4+3]+coefficients[1]:vertices[v*4+k]);oldExpected+=matrix[k*4+row]*vertices[v*4+k];}assert(std::abs(fixed[v*4+row]-expected)<1e-4);double oracle=0;for(unsigned k=0;k<4;++k)oracle+=matrix[k*4+row]*reference[v*4+k];assert(std::abs(fixed[v*4+row]-oracle)<.003);assert(desktop[v*4+row]==vertices[v*4+row]);assert(std::abs(modified[v*4+row]-oldExpected)<1e-4);reproduced|=std::abs(fixed[v*4+row]-old[v*4+row])>.1f;++checks;}
 }
 assert(reproduced);assert(g->glGetError()==GL_NO_ERROR);
 // RDP rectangles retain their independent shader path and have no triangle-only correction.
 auto rectangle=rmgxr::DirectProjectionVertex("#version 330 core\nlayout(location=0)in vec4 aRectPosition;void main(){gl_Position=aRectPosition;}");assert(rectangle.find("uRMGXRPrimitiveClipDepth")==std::string::npos);QOpenGLShaderProgram rect;assert(rect.addShaderFromSourceCode(QOpenGLShader::Vertex,rectangle.c_str()));
 std::cout<<"Captured cup geometric depth GPU PASS: "<<checks<<" reference-plane vertex components across two eyes/three yaws; old geometry error reproduced; desktop, modified Z and disabled correction preserved; cup reference ground P*M plane, finite/projection/affine guards and rect shader PASS\n";
}
