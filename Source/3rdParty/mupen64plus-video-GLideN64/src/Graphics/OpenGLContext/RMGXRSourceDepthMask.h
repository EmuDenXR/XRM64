#pragma once
#include <GL/glcorearb.h>
#include <array>
#include <cstring>
namespace rmgxr::source_depth_mask {
struct D24Sampling {
 bool depth=false,depthStencil=false;
 bool UsesReciprocal(GLint format) const {
  return (format==GL_DEPTH_COMPONENT24 && depth)||(format==GL_DEPTH24_STENCIL8 && depthStencil);
 }
};
inline GLuint D24Code(float v){return static_cast<GLuint>(double(v)*16777215.0+0.5);}
inline float ReciprocalD24(float v){return float(D24Code(v))*(1.f/16777215.f);}
inline constexpr const char* Declarations=R"GLSL(
in highp vec2 rmgxrSourceRaster;
uniform int uRMGXRSourceDepthMask;
uniform sampler2D uRMGXRSourceDepthImage;
uniform vec2 uRMGXRSourceDepthScale;
uniform vec3 uRMGXRSourceDepthCompare;
highp float rmgxrQuantizeSourceDepth(highp float v,highp float maximum){
 // Split the multiply: v*16777215+0.5 can round upward by one D24 unit
 // before floor at high depths, which incorrectly rejects near-equal pixels.
 // Keep the fraction explicit. Reassociating scaled-floor(scaled)-v
 // can lose a one-unit difference between adjacent depths on llvmpipe.
 highp float scaled=v*(maximum+1.0);
 return floor(scaled)+floor(fract(scaled)-v+0.5);
}
)GLSL";
inline constexpr const char* Test=R"GLSL(
 if(uRMGXRSourceDepthMask != 0){
  ivec2 imageSize=textureSize(uRMGXRSourceDepthImage,0);
  ivec2 sourcePixel=ivec2(floor(rmgxrSourceRaster*uRMGXRSourceDepthScale));
  // Outside known source coverage there is no occlusion evidence.
  if(all(greaterThanEqual(sourcePixel,ivec2(0)))&&all(lessThan(sourcePixel,imageSize))){
   highp float stored=texelFetch(uRMGXRSourceDepthImage,sourcePixel,0).r;
   highp float incoming=uRMGXRSourceDepthCompare.x;
   if(uRMGXRSourceDepthCompare.z>0.0){incoming=rmgxrQuantizeSourceDepth(incoming,uRMGXRSourceDepthCompare.z);stored=rmgxrQuantizeSourceDepth(stored,uRMGXRSourceDepthCompare.z);}
   if(uRMGXRSourceDepthCompare.y==0.0 ? incoming>=stored : incoming>stored)discard;
  }
 }
)GLSL";
// Reads the original target depth only while drawing to independent eyes.
// No texture ownership, copies, CPU readbacks or original draw modifications.
template<class Api>class Scope {
 Api*g;std::array<GLint,4>loc;bool active=false;GLint previousActive=0,previousTexture=0;
public:
 Scope(Api*a,const std::array<GLint,4>&locations,GLuint texture,float width,float height,float primitive,GLenum function,D24Sampling sampling):g(a),loc(locations){
  if(!texture||width<=0||height<=0||(function!=GL_LESS&&function!=GL_LEQUAL))return;
  for(auto l:loc)if(l<0)return;
  g->GetIntegerv(GL_ACTIVE_TEXTURE,&previousActive);g->ActiveTexture(GL_TEXTURE15);
  GLint sampler=0;g->GetIntegerv(GL_SAMPLER_BINDING,&sampler);if(sampler){g->ActiveTexture(previousActive);return;}
  g->GetIntegerv(GL_TEXTURE_BINDING_2D,&previousTexture);g->BindTexture(GL_TEXTURE_2D,texture);
  GLint compare=0,format=0,bits=0;g->GetTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,&compare);g->GetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_INTERNAL_FORMAT,&format);g->GetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_DEPTH_SIZE,&bits);
  if(compare!=GL_NONE||bits==0){g->BindTexture(GL_TEXTURE_2D,previousTexture);g->ActiveTexture(previousActive);return;}
  float quant=format==GL_DEPTH_COMPONENT32F||format==GL_DEPTH32F_STENCIL8?0:bits==24?16777215.f:bits==16?65535.f:0;
  // Some samplers multiply the stored integer by a rounded reciprocal. Mapping
  // back to D24 then shifts ties by a code. Encode the primitive in the same
  // monotonic sample domain instead, once per draw. No bias or wider comparison.
  if(bits==24 && sampling.UsesReciprocal(format) && primitive>=0.f && primitive<=32767.f/32768.f){
   primitive=ReciprocalD24(primitive);
   quant=0;
  }
  g->Uniform1i(loc[1],15);g->Uniform2f(loc[2],width,height);g->Uniform3f(loc[3],primitive,function==GL_LEQUAL?1.f:0.f,quant);g->Uniform1i(loc[0],1);g->ActiveTexture(previousActive);active=true;
 }
 ~Scope(){if(!active)return;g->Uniform1i(loc[0],0);g->ActiveTexture(GL_TEXTURE15);g->BindTexture(GL_TEXTURE_2D,previousTexture);g->ActiveTexture(previousActive);}
 bool Active()const{return active;}
 Scope(const Scope&)=delete;Scope&operator=(const Scope&)=delete;
};
}
