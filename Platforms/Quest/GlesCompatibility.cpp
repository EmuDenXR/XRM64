// Only linked into the Android flat GLES milestone.
#include <GLES3/gl3.h>
#include <android/log.h>
#include <string>
#include <vector>
#include "GLideNHQ/TxFilterExport.h"
// Desktop XR helpers share a double-precision spelling. GLES has the float API.
extern "C" void glClearDepth(double depth){glClearDepthf(static_cast<float>(depth));}
// NOHQ deliberately omits texture packs in the first standalone milestone.
TAPI boolean TAPIENTRY txfilter_has_hires(void){return 0;}
#include "QuestDrawTrace.inl"
// Existing native-eye helper shaders use desktop GLSL 330. Adapt only that
// dialect; leave GLideN64's existing GLES shaders and extension headers intact.
void RMGXRQuestShaderSource(GLuint shader,GLsizei count,const GLchar*const* strings,const GLint* lengths){
 std::string source;
 for(GLsizei i=0;i<count;++i){if(lengths&&lengths[i]>=0)source.append(strings[i],lengths[i]);else source+=strings[i];}
 const std::string desktop="#version 330 core";
 auto start=source.find(desktop);
 if(start!=std::string::npos){
  source.replace(start,desktop.size(),"#version 300 es\nprecision highp float;\nprecision highp int;\nprecision highp sampler2D;");
  static unsigned adapted=0;if(++adapted<=6)__android_log_print(ANDROID_LOG_INFO,"XRMG64Quest","GLES_NATIVE_SHADER adapted=%u",adapted);
 }
 const GLchar* text=source.c_str();GLint size=static_cast<GLint>(source.size());glShaderSource(shader,1,&text,&size);
}
