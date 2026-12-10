// Off by default. One-frame metadata and generated shader source, no vertex,
// ROM, RAM, texture or display-list dumps and no extra rendering callbacks.
#include <fstream>
#include <unordered_set>
#include "Config.h"
static std::ofstream questTrace;
static std::string questTraceDirectory;
static std::unordered_set<GLuint> questTracePrograms;
static unsigned questTraceDraw=0;
extern "C" __attribute__((visibility("default"))) void RMGXRQuestCaptureBegin(const char* dir){
 questTrace.close();questTraceDirectory=dir;questTracePrograms.clear();questTraceDraw=0;questTrace.open(questTraceDirectory+"/draws.jsonl");
}
extern "C" __attribute__((visibility("default"))) void RMGXRQuestCaptureEnd(){questTrace.close();}
extern "C" __attribute__((visibility("default"))) int RMGXRQuestPolicy(int* out){if(!out)return 0;out[0]=config.generalEmulation.enableLegacyBlending;out[1]=config.generalEmulation.enableHWLighting;out[2]=config.generalEmulation.enableShadersStorage;out[3]=config.effectiveN64DepthCompare();return 1;}
static void questBeforeDraw(const char* kind,GLsizei count){
 if(!questTrace.is_open())return;
 GLint program=0,fbo=0,src=0,dst=0,srcA=0,dstA=0,viewport[4]{};glGetIntegerv(GL_CURRENT_PROGRAM,&program);glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&fbo);glGetIntegerv(GL_VIEWPORT,viewport);glGetIntegerv(GL_BLEND_SRC_RGB,&src);glGetIntegerv(GL_BLEND_DST_RGB,&dst);glGetIntegerv(GL_BLEND_SRC_ALPHA,&srcA);glGetIntegerv(GL_BLEND_DST_ALPHA,&dstA);
 questTrace<<"{\"draw\":"<<++questTraceDraw<<",\"kind\":\""<<kind<<"\",\"count\":"<<count<<",\"program\":"<<program<<",\"fbo\":"<<fbo<<",\"viewport\":["<<viewport[0]<<','<<viewport[1]<<','<<viewport[2]<<','<<viewport[3]<<"],\"blend\":"<<unsigned(glIsEnabled(GL_BLEND))<<",\"factors\":["<<src<<','<<dst<<','<<srcA<<','<<dstA<<"],\"depth\":"<<unsigned(glIsEnabled(GL_DEPTH_TEST));
 if(program){
  for(const char* name:{"uRMGXRHudPass","uRMGXRNativeCameraEnabled","uRMGXRDirectProjectionEnabled","uRMGXRScreenDepth","uAlphaCvgSel","uCvgXAlpha","uFogUsage","uBlendAlphaMode","uCvgDest","uEnableDepth","uRenderTarget"}){auto loc=glGetUniformLocation(program,name);if(loc>=0){GLint value;glGetUniformiv(program,loc,&value);questTrace<<",\""<<name<<"\":"<<value;}}
  for(unsigned i=0;i<8;++i){auto name="uLightColor["+std::to_string(i)+"]";auto loc=glGetUniformLocation(program,name.c_str());if(loc>=0){GLfloat value[4]{};glGetUniformfv(program,loc,value);questTrace<<",\"light"<<i<<"\":["<<value[0]<<','<<value[1]<<','<<value[2]<<']';}}
  auto color=glGetAttribLocation(program,"aColor");if(color>=0){GLint enabled=0,buffer=0,type=0,normalized=0;glGetVertexAttribiv(color,GL_VERTEX_ATTRIB_ARRAY_ENABLED,&enabled);glGetVertexAttribiv(color,GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING,&buffer);glGetVertexAttribiv(color,GL_VERTEX_ATTRIB_ARRAY_TYPE,&type);glGetVertexAttribiv(color,GL_VERTEX_ATTRIB_ARRAY_NORMALIZED,&normalized);questTrace<<",\"color_attr\":["<<color<<','<<enabled<<','<<buffer<<','<<type<<','<<normalized<<']';}
  if(questTracePrograms.insert(program).second){GLsizei n=0;GLuint shaders[8]{};glGetAttachedShaders(program,8,&n,shaders);for(int i=0;i<n;++i){GLint size=0,type=0;glGetShaderiv(shaders[i],GL_SHADER_SOURCE_LENGTH,&size);glGetShaderiv(shaders[i],GL_SHADER_TYPE,&type);if(size>1&&size<2*1024*1024){std::string source(size,'\0');GLsizei actual=0;glGetShaderSource(shaders[i],size,&actual,source.data());std::ofstream file(questTraceDirectory+"/program-"+std::to_string(program)+"-"+std::to_string(type)+".glsl");file.write(source.data(),actual);}}}
 }
 questTrace<<"}\n";
}
void RMGXRQuestDrawArrays(GLenum mode,GLint first,GLsizei count){questBeforeDraw("arrays",count);glDrawArrays(mode,first,count);}
void RMGXRQuestDrawElements(GLenum mode,GLsizei count,GLenum type,const void* indices){questBeforeDraw("elements",count);glDrawElements(mode,count,type,indices);}
