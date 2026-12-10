#pragma once
#include "CachedStereoPolicy.h"
namespace rmgxr::split_base {
struct Pair {
 unsigned target=0,width=0,height=0;float split=0;bool first=false,complete=false,painted=false;
 std::array<float,4>top{},bottom{};
 void Reset(){*this={};}
 void Observe(unsigned color,unsigned w,unsigned h,const std::array<float,4>&r,const std::array<float,4>&rgba,bool eligible){
  if(!eligible){Reset();return;}
  for(float v:r)if(!std::isfinite(v)){Reset();return;}
  for(float v:rgba)if(!std::isfinite(v)||v<0||v>1){Reset();return;}
  if(w<64||h<64||r[0]!=0||r[2]!=w||r[1]<0||r[3]>h||r[3]<=r[1]||rgba[3]!=1){Reset();return;}
  if(r[1]==0&&r[3]<h){Reset();target=color;width=w;height=h;split=r[3];top=rgba;first=true;return;}
  if(first&&!complete&&target==color&&width==w&&height==h&&r[1]==split&&r[3]==h){bottom=rgba;complete=true;return;}
  Reset();
 }
};
// Convert the authored raster Y boundary into an eye-ray half-space. Remove
// the native camera origin before evaluating directions: no IPD/head parallax.
inline bool Plane(const camera::Matrix&inverseLens,const camera::Matrix&eye,float sourceY,std::array<float,3>&out){
 camera::Matrix lens,inverseEye;
 if(!std::isfinite(sourceY)||sourceY<=-1||sourceY>=1||!cached_color_depth::Inverse(inverseLens,lens)||!cached_color_depth::Inverse(eye,inverseEye)||std::abs(inverseEye[11])<1e-12f)return false;
 std::array<double,3>origin{},normal{};
 for(unsigned r=0;r<3;++r){origin[r]=double(inverseEye[8+r])/inverseEye[11];normal[r]=lens[r*4+1]-sourceY*lens[r*4+3];}
 const unsigned columns[]{0,1,3};double length=0;
 for(unsigned i=0;i<3;++i){double v=0;for(unsigned r=0;r<3;++r)v+=normal[r]*(inverseEye[columns[i]*4+r]-origin[r]*inverseEye[columns[i]*4+3]);if(!std::isfinite(v))return false;out[i]=float(v);length+=v*v;}
 if(!std::isfinite(length)||length<1e-20)return false;
 for(float&v:out){v/=float(std::sqrt(length));if(!std::isfinite(v))return false;}return true;
}
inline constexpr const char*Vertex=R"GLSL(#version 330 core
out vec2 point;void main(){point=vec2((gl_VertexID==1)?3.0:-1.0,(gl_VertexID==2)?3.0:-1.0);gl_Position=vec4(point,1.0,1.0);}
)GLSL";
inline constexpr const char*Fragment=R"GLSL(#version 330 core
uniform vec3 boundary;uniform vec4 upperColour,lowerColour;in vec2 point;out vec4 colour;
void main(){colour=dot(boundary,vec3(point,1.0))>=0.0?upperColour:lowerColour;}
)GLSL";
}
