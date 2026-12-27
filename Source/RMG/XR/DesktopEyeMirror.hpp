#pragma once
#include <QOpenGLExtraFunctions>
#include <algorithm>
#include <array>
#include <cmath>
#include "NativeCameraProjection.hpp"

namespace rmgxr::mirror {
struct Rect {int x=0,y=0,w=0,h=0;};
inline Rect Fit(Rect box,int width,int height){
 if(box.w<=0||box.h<=0||width<=0||height<=0)return {};
 const double scale=std::min(double(box.w)/width,double(box.h)/height);
 const int w=std::max(1,int(width*scale)),h=std::max(1,int(height*scale));
 return {box.x+(box.w-w)/2,box.y+(box.h-h)/2,w,h};
}
// Copies are owned by the application. No released OpenXR image is sampled.
class DesktopEyes {
 struct Image {GLuint texture=0,fbo=0;int w=0,h=0;GLenum filter=0;bool valid=false;};
 std::array<Image,2> eyes{};Image hud;int aspectWidth=1,aspectHeight=1;
 GLuint program=0,vao=0;GLint clipLocation=-1,opaqueLocation=-1,keyLocation=-1;
 bool keyedWorld=false;
 std::array<float,4> worldKey{1,0,1,1};
public:
 struct State {
  QOpenGLExtraFunctions*g;GLint read=0,write=0,viewport[4]{},scissor[4]{},active=0,texture=0,sampler=0,unpack=0,prog=0,array=0;
  GLint srcRgb=0,dstRgb=0,srcA=0,dstA=0,eqRgb=0,eqA=0;GLfloat clear[4]{};GLboolean mask[4]{};
  static constexpr std::array<GLenum,5> caps{GL_SCISSOR_TEST,GL_DEPTH_TEST,GL_CULL_FACE,GL_BLEND,GL_FRAMEBUFFER_SRGB};std::array<bool,5> enabled{};
  explicit State(QOpenGLExtraFunctions*f):g(f){
   g->glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);g->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&write);g->glGetIntegerv(GL_VIEWPORT,viewport);g->glGetIntegerv(GL_SCISSOR_BOX,scissor);
   g->glGetIntegerv(GL_ACTIVE_TEXTURE,&active);g->glActiveTexture(GL_TEXTURE0);g->glGetIntegerv(GL_TEXTURE_BINDING_2D,&texture);g->glGetIntegerv(GL_SAMPLER_BINDING,&sampler);g->glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,&unpack);
   g->glGetIntegerv(GL_CURRENT_PROGRAM,&prog);g->glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&array);g->glGetFloatv(GL_COLOR_CLEAR_VALUE,clear);g->glGetBooleanv(GL_COLOR_WRITEMASK,mask);
   g->glGetIntegerv(GL_BLEND_SRC_RGB,&srcRgb);g->glGetIntegerv(GL_BLEND_DST_RGB,&dstRgb);g->glGetIntegerv(GL_BLEND_SRC_ALPHA,&srcA);g->glGetIntegerv(GL_BLEND_DST_ALPHA,&dstA);g->glGetIntegerv(GL_BLEND_EQUATION_RGB,&eqRgb);g->glGetIntegerv(GL_BLEND_EQUATION_ALPHA,&eqA);
   for(unsigned i=0;i<caps.size();++i){enabled[i]=g->glIsEnabled(caps[i]);g->glDisable(caps[i]);}
   g->glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);g->glBindSampler(0,0);g->glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
  }
  ~State(){
   g->glBindFramebuffer(GL_READ_FRAMEBUFFER,read);g->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,write);g->glViewport(viewport[0],viewport[1],viewport[2],viewport[3]);g->glScissor(scissor[0],scissor[1],scissor[2],scissor[3]);
   g->glBindTexture(GL_TEXTURE_2D,texture);g->glBindSampler(0,sampler);g->glActiveTexture(active);g->glBindBuffer(GL_PIXEL_UNPACK_BUFFER,unpack);g->glUseProgram(prog);g->glBindVertexArray(array);
   g->glClearColor(clear[0],clear[1],clear[2],clear[3]);g->glColorMask(mask[0],mask[1],mask[2],mask[3]);g->glBlendFuncSeparate(srcRgb,dstRgb,srcA,dstA);g->glBlendEquationSeparate(eqRgb,eqA);
   for(unsigned i=0;i<caps.size();++i)if(enabled[i])g->glEnable(caps[i]);else g->glDisable(caps[i]);
  }
 };
private:
 bool Copy(QOpenGLExtraFunctions*g,Image&out,GLuint source,int width,int height,int limit,bool keyed=false){
  out.valid=false;if(width<1||height<1)return false;
  const float scale=std::min(1.f,float(std::clamp(limit,256,2048))/std::max(width,height));
  const int w=std::max(1,int(width*scale)),h=std::max(1,int(height*scale));
  if(!out.fbo)g->glGenFramebuffers(1,&out.fbo);if(!out.texture)g->glGenTextures(1,&out.texture);if(!out.fbo||!out.texture)return false;
  // Only this mirror owns these textures and FBOs. Retain their parameters
  // and attachments across draws. MR key filtering may change without a resize.
  const GLenum filter=keyed?GL_NEAREST:GL_LINEAR;
  const bool resize=out.w!=w||out.h!=h;
  g->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,out.fbo);
  if(resize||out.filter!=filter){
   g->glBindTexture(GL_TEXTURE_2D,out.texture);
   if(!out.filter){
    g->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    g->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
   }
   if(out.filter!=filter){
    g->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,filter);
    g->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,filter);
    out.filter=filter;
   }
   if(resize){
    g->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    g->glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,out.texture,0);
    if(g->glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){out.w=out.h=0;return false;}
    out.w=w;out.h=h;
   }
  }
  g->glBindFramebuffer(GL_READ_FRAMEBUFFER,source);g->glBlitFramebuffer(0,0,width,height,0,0,w,h,GL_COLOR_BUFFER_BIT,filter);out.valid=true;return true;
 }
 bool Shader(QOpenGLExtraFunctions*g){
  if(program)return true;
  const char*vs="#version 330 core\nuniform mat4 clip;out vec2 uv;void main(){uv=vec2(gl_VertexID&1,(gl_VertexID>>1)&1);gl_Position=clip*vec4(uv*2.-1.,0,1);}";
  const char*fs="#version 330 core\nin vec2 uv;uniform sampler2D image;uniform int opaque;uniform vec4 key;out vec4 color;void main(){color=texture(image,uv);if(key.a>0. && all(lessThan(abs(color.rgb-key.rgb),vec3(.5/255.))))color.rgb=vec3(0);if(opaque!=0)color.a=1.;}";
  GLuint shaders[2]{};bool ok=true;
  for(unsigned i=0;i<2;++i){shaders[i]=g->glCreateShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);const char*s=i?fs:vs;g->glShaderSource(shaders[i],1,&s,nullptr);g->glCompileShader(shaders[i]);GLint success=0;g->glGetShaderiv(shaders[i],GL_COMPILE_STATUS,&success);ok=ok&&success;}
  if(ok){program=g->glCreateProgram();for(auto s:shaders)g->glAttachShader(program,s);g->glLinkProgram(program);GLint success=0;g->glGetProgramiv(program,GL_LINK_STATUS,&success);ok=success;}
  for(auto s:shaders)g->glDeleteShader(s);
  if(!ok){if(program)g->glDeleteProgram(program);program=0;return false;}
  clipLocation=g->glGetUniformLocation(program,"clip");opaqueLocation=g->glGetUniformLocation(program,"opaque");keyLocation=g->glGetUniformLocation(program,"key");g->glGenVertexArrays(1,&vao);g->glUseProgram(program);g->glUniform1i(g->glGetUniformLocation(program,"image"),0);return vao&&clipLocation>=0;
 }
public:
 std::array<projection::Matrix,2> hudClip{};bool menu=false;
 void ClearWorld(){for(auto&i:eyes)i.valid=false;}
 void ClearHud(){hud.valid=false;}
 void Invalidate(){for(auto&i:eyes)i.valid=false;hud.valid=false;}
 bool Capture(QOpenGLExtraFunctions*g,bool world,const std::array<GLuint,2>&source,int width,int height,bool hudFresh,GLuint hudSource,int hudWidth,int hudHeight,bool menuOnly,int limit,bool keyed=false,std::array<float,4> key={1,0,1,1},int mirrorMode=3){
  State state(g);menu=menuOnly;if(width>0&&height>0){aspectWidth=width;aspectHeight=height;}
  if(menuOnly)for(auto&i:eyes)i.valid=false;
  if(world){
   // A single-eye desktop mirror never samples its other eye. Never
   // advertise pixels from an older pair after a live mode switch.
   for(unsigned e=0;e<2;++e){
    if((mirrorMode==1&&e==1)||(mirrorMode==2&&e==0)){eyes[e].valid=false;continue;}
    if(!Copy(g,eyes[e],source[e],width,height,limit,keyed)){Invalidate();return false;}
   }
   keyedWorld=keyed;worldKey=key;if(!hudFresh)hud.valid=false;
  }
  if(hudFresh&&!Copy(g,hud,hudSource,hudWidth,hudHeight,limit))return false;
  return world||hudFresh;
 }
private:
 void DrawQuad(QOpenGLExtraFunctions*g,const Image&image,Rect target,const projection::Matrix&clip,bool opaque,bool keyed){
  g->glViewport(target.x,target.y,target.w,target.h);
  g->glUseProgram(program);g->glBindVertexArray(vao);g->glBindTexture(GL_TEXTURE_2D,image.texture);
  g->glUniform1i(opaqueLocation,opaque);
  g->glUniform4f(keyLocation,worldKey[0],worldKey[1],worldKey[2],keyed?1.f:0.f);
  g->glUniformMatrix4fv(clipLocation,1,GL_FALSE,clip.data());g->glDrawArrays(GL_TRIANGLE_STRIP,0,4);
 }
public:
 bool Present(QOpenGLExtraFunctions*g,int mode,GLuint destination,Rect box,bool halfSbs=false,float imageScale=1.f){
  if(mode<1||mode>3||box.w<1||box.h<1||(!eyes[0].valid&&!eyes[1].valid&&!hud.valid))return false;
  // A held source VI may straddle a live toggle. Keep the last complete
  // mono snapshot until a newly captured pair can supply both SBS halves.
  if(!menu&&eyes[0].valid!=eyes[1].valid)mode=eyes[0].valid?1:2;
  State state(g);g->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,destination);g->glEnable(GL_SCISSOR_TEST);g->glScissor(box.x,box.y,box.w,box.h);g->glClearColor(0,0,0,1);g->glClear(GL_COLOR_BUFFER_BIT);g->glDisable(GL_SCISSOR_TEST);
  for(unsigned n=0;n<(mode==3?2u:1u);++n){const unsigned e=mode==2?1:n;Rect cell=box;if(mode==3){cell.w=box.w/2;cell.x+=n*cell.w;}
   Rect target=Fit(cell,aspectWidth,aspectHeight);
   // Each packed image must be centered in its own physical half. Splitting
   // an already letterboxed full image shifts the eyes inward on wide windows.
   if(halfSbs&&mode==3){auto full=Fit(box,aspectWidth,aspectHeight);const int packedWidth=full.w/2;target={cell.x+(cell.w-packedWidth)/2,full.y,packedWidth,full.h};}
   imageScale=std::clamp(imageScale,.25f,2.f);const int scaledW=std::max(1,int(target.w*imageScale)),scaledH=std::max(1,int(target.h*imageScale));target={target.x+(target.w-scaledW)/2,target.y+(target.h-scaledH)/2,scaledW,scaledH};
   g->glEnable(GL_SCISSOR_TEST);g->glScissor(cell.x,cell.y,cell.w,cell.h);
   if(eyes[e].valid&&!menu){
    if(mode==1&&keyedWorld&&Shader(g)){
     projection::Matrix identity{};identity[0]=identity[5]=identity[10]=identity[15]=1;
     DrawQuad(g,eyes[e],target,identity,true,true);
    }else{
     g->glBindFramebuffer(GL_READ_FRAMEBUFFER,eyes[e].fbo);g->glBlitFramebuffer(0,0,eyes[e].w,eyes[e].h,target.x,target.y,target.x+target.w,target.y+target.h,GL_COLOR_BUFFER_BIT,GL_LINEAR);
    }
   }
   if(hud.valid&&Shader(g)){g->glEnable(GL_BLEND);g->glBlendEquation(GL_FUNC_ADD);g->glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);DrawQuad(g,hud,target,hudClip[e],menu,false);g->glDisable(GL_BLEND);g->glDisable(GL_SCISSOR_TEST);}
  }return true;
 }
 void Destroy(QOpenGLExtraFunctions*g){for(auto*i:{&eyes[0],&eyes[1],&hud}){if(i->texture)g->glDeleteTextures(1,&i->texture);if(i->fbo)g->glDeleteFramebuffers(1,&i->fbo);*i={};}if(program)g->glDeleteProgram(program);if(vao)g->glDeleteVertexArrays(1,&vao);program=vao=0;}
};
}
