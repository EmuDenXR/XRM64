#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <algorithm>
namespace rmgxr::gradient {
struct Band {bool active=false,cloud=false;float low=0,high=0;std::array<float,4> bottom{},top{},sprite{};std::uint64_t material=0;unsigned cloudSprites=0;};
// Active one-cycle equation is SHADE (unused product terms multiply by zero).
inline bool ShadeOnly(std::uint64_t mux){return ((mux>>32)&31)==31&&((mux>>6)&7)==4&&((mux>>18)&7)==7&&((mux&7)==4||(mux&7)==6);}
template<class Params> Band ReadBand(const Params&p){
 Band out;if(!p.vertices||!p.verticesCount||(p.elements?p.elementsCount:p.verticesCount)!=6)return out;
 float x0=1e9f,x1=-1e9f,y0=1e9f,y1=-1e9f,z0=0;unsigned indices[6]{};
 for(unsigned i=0;i<6;++i){unsigned j=i;if(p.elements){if(unsigned(p.elementsType)==0x1403)j=static_cast<const std::uint16_t*>(p.elements)[i];else if(unsigned(p.elementsType)==0x1401)j=static_cast<const std::uint8_t*>(p.elements)[i];else return out;}
  if(j>=p.verticesCount)return out;indices[i]=j;const auto&v=p.vertices[j];
  if(v.modify||!std::isfinite(v.w)||v.w<=.00001f)return out;
  const float x=v.x/v.w,y=v.y/v.w,z=v.z/v.w;
  if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||std::abs(x)>1.02f||std::abs(y)>1.02f||std::abs(z)>1.01f)return out;
  if(i==0)z0=z;else if(std::abs(z-z0)>.0001f)return out;
  x0=std::min(x0,x);x1=std::max(x1,x);y0=std::min(y0,y);y1=std::max(y1,y);
 }
 if(x0>-.98f||x1<.98f||y1-y0<.05f||(y0>-.98f&&y1<.98f))return out;
 bool rows[2]{};unsigned corners[2]{};
 for(unsigned i=0;i<6;++i){const auto&v=p.vertices[indices[i]];const float x=v.x/v.w,y=v.y/v.w;
  if((std::abs(x-x0)>.0001f&&std::abs(x-x1)>.0001f)||(std::abs(y-y0)>.0001f&&std::abs(y-y1)>.0001f))return out;
  const unsigned row=std::abs(y-y1)<.0001f;auto&color=row?out.top:out.bottom;const std::array<float,4> c{v.r,v.g,v.b,v.a};
  for(unsigned k=0;k<4;++k)if(!std::isfinite(c[k])||c[k]<0||c[k]>1.001f||(rows[row]&&std::abs(color[k]-c[k])>.001f))return {};
  if(c[3]<.999f)return {};color=c;rows[row]=true;corners[i/3]|=1U<<((std::abs(x-x1)<.0001f?1:0)+row*2);
 }
 const unsigned diagonal=corners[0]&corners[1];if((corners[0]|corners[1])!=15||(diagonal!=6&&diagonal!=9))return {};
 out.active=true;out.low=y0;out.high=y1;return out;
}
}
