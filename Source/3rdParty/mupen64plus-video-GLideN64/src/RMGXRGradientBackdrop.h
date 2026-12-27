#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <algorithm>
namespace rmgxr::gradient {
struct Band {bool active=false,cloud=false,dk64World=false,surround=false;float low=0,high=0;std::array<float,4> bottom{},top{},sprite{};std::uint64_t material=0;unsigned cloudSprites=0;float horizon=0;};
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

// A standalone, overscanned, flat SHADE mesh behind the world. Require
// coverage across the authored view as well as a vertical color change.
// Finite art, a single triangle, partial bands and translucent fades must
// not become a surrounding sky. All checks use this draw, not its ROM ID.
template<class Params> bool SurroundMesh(const Params& p,float& horizon){
 // An overscanned sky can have a narrow horizontal color transition.
 // Find its midpoint in this draw's own clip coordinates, before the
 // viewport is applied. Ignore smooth gradients, vertical stripes and
 // individual short edges. No dependence on a particular game or color.
 horizon=0;
 float strongest=0,anchor=0,bandWidth=0;
 unsigned bandEdges=0;
 std::array<std::array<float,3>,3> colors{};
 const unsigned n=p.elements?p.elementsCount:p.verticesCount;
 if(!p.vertices||!p.verticesCount||n<6||n>96||n%3)return false;
 struct Point {float x,y;};
 Point tri[3]{};
 float z=0,x0=9,x1=-9,y0=9,y1=-9;
 std::array<float,3> low{},high{};
 unsigned covered=0;
 for(unsigned i=0;i<n;++i){
  unsigned j=i;
  if(p.elements){
   if(unsigned(p.elementsType)==0x1403)j=static_cast<const std::uint16_t*>(p.elements)[i];
   else if(unsigned(p.elementsType)==0x1401)j=static_cast<const std::uint8_t*>(p.elements)[i];
   else return false;
  }
  if(j>=p.verticesCount)return false;
  const auto&v=p.vertices[j];
  if((v.modify&&v.modify!=0xff000000U)||!std::isfinite(v.w)||std::abs(v.w-1.f)>.0001f||
     !std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||
     std::abs(v.x)>8||std::abs(v.y)>8||std::abs(v.z)>1.01f||
     !std::isfinite(v.a)||v.a<.999f||v.a>1.001f)return false;
  if(i==0)z=v.z;
  if(std::abs(v.z-z)>.0001f)return false;
  const std::array<float,3> rgb{v.r,v.g,v.b};
  for(float c:rgb)if(!std::isfinite(c)||c<0||c>1.001f)return false;
  if(v.y<y0){y0=v.y;low=rgb;}
  if(v.y>y1){y1=v.y;high=rgb;}
  x0=std::min(x0,v.x);x1=std::max(x1,v.x);
  tri[i%3]={v.x,v.y};
  colors[i%3]=rgb;
  if(i%3!=2)continue;
  const auto side=[](Point a,Point b,Point q){return (b.x-a.x)*(q.y-a.y)-(b.y-a.y)*(q.x-a.x);};
  if(std::abs(side(tri[0],tri[1],tri[2]))<1.e-6f)continue;
  for(unsigned j=0;j<3;++j){
   const unsigned k=(j+1)%3,other=(j+2)%3;
   const float dy=std::abs(tri[j].y-tri[other].y);
   if(std::abs(tri[j].y-tri[k].y)>.0001f||std::min(tri[j].x,tri[k].x)>-.95f||
      std::max(tri[j].x,tri[k].x)<.95f||dy<.001f||dy>.5f)continue;
   float spread=0,contrast=0;
   for(unsigned ch=0;ch<3;++ch){
    spread=std::max(spread,std::abs(colors[j][ch]-colors[k][ch]));
    contrast=std::max(contrast,std::abs(colors[j][ch]-colors[other][ch]));
   }
   const float midpoint=.5f*(tri[j].y+tri[other].y);
   if(spread>=.01f||contrast<=.08f||std::abs(midpoint)>=1.f)continue;
   // Require both rails of the same full-width band. A single
   // triangle or a sharp local color change is insufficient.
   if(std::abs(midpoint-anchor)>.0001f||std::abs(bandWidth-dy)>.0001f){
    if(contrast<=strongest*dy)continue;
    strongest=contrast/dy;anchor=midpoint;bandWidth=dy;bandEdges=0;
   }
   bandEdges|=tri[j].y<midpoint?1u:2u;
  }
  if(covered==511u)continue;
  for(int k=0;k<9;++k){
   if(covered&(1u<<k))continue;
   const Point q{.99f*(k%3-1),.99f*(k/3-1)};
   float a=side(tri[0],tri[1],q),b=side(tri[1],tri[2],q),c=side(tri[2],tri[0],q);
   if(std::min({a,b,c})>=-.0001f||std::max({a,b,c})<=.0001f)covered|=1u<<k;
  }
 }
 const bool valid=covered==511u&&x0<-.995f&&x1>.995f&&y0<-.995f&&y1>.995f&&
     (x0< -1.02f||x1>1.02f||y0< -1.02f||y1>1.02f||n>6)&&
     std::max({std::abs(low[0]-high[0]),std::abs(low[1]-high[1]),std::abs(low[2]-high[2])})>.005f;
 if(valid&&bandEdges==3)horizon=anchor;
 return valid;
}

// Only the observed DK64 sky position domain: do not require horizontal
// shade rows or texture extrapolation for a projection-only correction.
template<class Params> bool Dk64SkyPosition(const Params&p){
 const unsigned n=p.elements?p.elementsCount:p.verticesCount;
 if(!p.vertices||!p.verticesCount||n<6||n>48||n%3)return false;
 float l=9,r=-9,b=9,t=-9;
 for(unsigned i=0;i<n;++i){
  unsigned j=i;if(p.elements){if(unsigned(p.elementsType)==0x1403)j=static_cast<const std::uint16_t*>(p.elements)[i];else if(unsigned(p.elementsType)==0x1401)j=static_cast<const std::uint8_t*>(p.elements)[i];else return false;}
  if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
  if(v.modify!=0xff000000U||!std::isfinite(v.w)||std::abs(v.w-1.f)>.00001f||
     !std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||
     std::abs(v.x)>3.1f||std::abs(v.y)>3.1f||std::abs(v.z-.000457763672f)>.0001f)return false;
  l=std::min(l,v.x);r=std::max(r,v.x);b=std::min(b,v.y);t=std::max(t,v.y);
 }
 return l< -1.0f&&r>1.0f&&b< -1.0f&&t>1.0f;
}

}
