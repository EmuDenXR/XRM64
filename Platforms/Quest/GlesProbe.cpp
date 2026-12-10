#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
#include <fstream>
#include <sys/stat.h>
#include <ctime>
#include "RMGXRNativeHudShader.h"
struct ProbeActivity{const char* internalDataPath;};
struct ProbeApp{ProbeActivity* activity;};
static ProbeActivity probeActivity{"/data/local/tmp"};
static ProbeApp probeApp{&probeActivity};static ProbeApp* app=&probeApp;
#define LOG(...) do{printf(__VA_ARGS__);puts("");}while(0)
#include "QuestCapture.inl"
static GLuint shader(GLenum type,const std::string& source){GLuint s=glCreateShader(type);const char*p=source.c_str();glShaderSource(s,1,&p,nullptr);glCompileShader(s);GLint ok;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);if(!ok){char log[2048];glGetShaderInfoLog(s,sizeof(log),nullptr,log);printf("SHADER_FAIL %s\n",log);return 0;}return s;}
int main(){
 auto d=eglGetDisplay(EGL_DEFAULT_DISPLAY);if(!eglInitialize(d,nullptr,nullptr)){printf("EGL_FAIL %x\n",eglGetError());return 1;}
 EGLint a[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};EGLConfig cfg;EGLint n;eglChooseConfig(d,a,&cfg,1,&n);EGLint ca[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE},pa[]={EGL_WIDTH,4,EGL_HEIGHT,4,EGL_NONE};auto c=eglCreateContext(d,cfg,0,ca);auto p=eglCreatePbufferSurface(d,cfg,pa);if(!eglMakeCurrent(d,p,p,c)){printf("CURRENT_FAIL\n");return 1;}
 printf("GLES=%s GPU=%s\n",glGetString(GL_VERSION),glGetString(GL_RENDERER));
 const char* exts=(const char*)glGetString(GL_EXTENSIONS);printf("fetch=%d indexed=%d\n",strstr(exts,"GL_EXT_shader_framebuffer_fetch ")!=nullptr,strstr(exts,"GL_EXT_draw_buffers_indexed")!=nullptr);
 GLuint tex[2],fb[2];glGenTextures(2,tex);glGenFramebuffers(2,fb);
 for(int i=0;i<2;++i){glBindTexture(GL_TEXTURE_2D,tex[i]);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,4,4,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);glBindFramebuffer(GL_FRAMEBUFFER,fb[i]);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[i],0);}
 auto mask=(void(*)(GLuint,GLboolean,GLboolean,GLboolean,GLboolean))eglGetProcAddress("glColorMaski");printf("maskptr=%d\n",mask!=nullptr);glBindFramebuffer(GL_FRAMEBUFFER,fb[0]);if(mask)mask(0,1,1,1,1);printf("maskerror=%x\n",glGetError());glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);unsigned char px[4];glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);printf("CLEAR=%u,%u,%u,%u err=%x\n",px[0],px[1],px[2],px[3],glGetError());
 glBindFramebuffer(GL_READ_FRAMEBUFFER,fb[0]);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fb[1]);glBlitFramebuffer(0,0,4,4,0,0,4,4,GL_COLOR_BUFFER_BIT,GL_LINEAR);glBindFramebuffer(GL_READ_FRAMEBUFFER,fb[1]);glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);printf("BLIT=%u,%u,%u,%u err=%x\n",px[0],px[1],px[2],px[3],glGetError());
 // Run the production HUD Capture/Resolve code with a transparent texel whose
 // N64 raster coverage becomes opaque. This reproduces the default-mode box,
 // and checks natural alpha without dropping true opaque copies/depth models.
 auto vs=shader(GL_VERTEX_SHADER,"#version 300 es\nvoid main(){vec2 p[3]=vec2[3](vec2(-1,-1),vec2(3,-1),vec2(-1,3));gl_Position=vec4(p[gl_VertexID],0,1);}");
 std::string fs="#version 300 es\nprecision highp float;precision highp int;out vec4 fragColor;vec4 fragColor1;uniform float alpha;";
 fs+=rmgxr::hud_shader::Declaration();fs+="void main(){vec4 clampedColor=vec4(.6,.4,.2,alpha);";fs+=rmgxr::hud_shader::Capture();fs+="clampedColor.a=1.0;fragColor=clampedColor;";fs+=rmgxr::hud_shader::Resolve();fs+="}";
 auto f=shader(GL_FRAGMENT_SHADER,fs);if(!vs||!f)return 2;auto prog=glCreateProgram();glAttachShader(prog,vs);glAttachShader(prog,f);glLinkProgram(prog);GLint linked;glGetProgramiv(prog,GL_LINK_STATUS,&linked);if(!linked)return 3;
 glUseProgram(prog);glBindFramebuffer(GL_FRAMEBUFFER,fb[0]);glViewport(0,0,4,4);glEnable(GL_BLEND);glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);GLuint vao;glGenVertexArrays(1,&vao);glBindVertexArray(vao);
 const int modes[]={0,1,1,2,3};const float alphas[]={0,0,.5f,0,0};const int expected[]={255,0,128,255,255};
 for(int k=0;k<5;++k){glClear(GL_COLOR_BUFFER_BIT);glUniform1i(glGetUniformLocation(prog,"uRMGXRHudPass"),modes[k]);glUniform1f(glGetUniformLocation(prog,"alpha"),alphas[k]);glDrawArrays(GL_TRIANGLES,0,3);glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);printf("HUD mode=%d raw=%.1f RGBA=%u,%u,%u,%u err=%x\n",modes[k],alphas[k],px[0],px[1],px[2],px[3],glGetError());if(px[3]<expected[k]-1||px[3]>expected[k]+1)return 4;}
 puts("PRODUCTION_HUD_ALPHA_PASS old-mode opaque reproduced; transparent/natural/fractional/copy/coverage preserved");
 requestCapture();GLint oldFbo;glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&oldFbo);GLuint packBuffer;glGenBuffers(1,&packBuffer);glBindBuffer(GL_PIXEL_PACK_BUFFER,packBuffer);glBufferData(GL_PIXEL_PACK_BUFFER,1024,nullptr,GL_STREAM_READ);glPixelStorei(GL_PACK_ROW_LENGTH,9);glPixelStorei(GL_PACK_SKIP_ROWS,1);glPixelStorei(GL_PACK_SKIP_PIXELS,2);
 if(!captureTarget("gpu-fixture",fb[0],4,4))return 5;
 GLint restored;glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&restored);if(restored!=oldFbo)return 6;glGetIntegerv(GL_PACK_ROW_LENGTH,&restored);if(restored!=9)return 7;glGetIntegerv(GL_PACK_SKIP_ROWS,&restored);if(restored!=1)return 8;glGetIntegerv(GL_PACK_SKIP_PIXELS,&restored);if(restored!=2)return 9;glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&restored);if(GLuint(restored)!=packBuffer)return 10;
 std::ifstream file(captureDirectory+"/capture-1-gpu-fixture.tga",std::ios::binary|std::ios::ate);if(file.tellg()!=82)return 11;puts("CAPTURE_TARGET_PASS actual GLES readback/TGA + framebuffer/PBO/row-length/skip restoration");return 0;
}
