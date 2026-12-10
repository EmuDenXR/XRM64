#pragma once
#include <array>
#include <vector>
#include <cstdint>
#include <cmath>
#include <algorithm>
namespace rmgxr::raster_canvas {
// Current-frame, target-scoped coverage, independent of a growing source FBO.
// A private model producer cannot turn another target's complete 2D menu into world.
struct Tracker {
 struct Canvas {unsigned color=0,w=0,h=0,covered=0,draws=0;bool world=false;unsigned planes=0;float planeW=0,planeZ=0;std::vector<std::uint64_t>bits;};
 std::array<Canvas,4>canvases{};
 static unsigned Count(std::uint64_t x){x-=((x>>1)&0x5555555555555555ULL);x=(x&0x3333333333333333ULL)+((x>>2)&0x3333333333333333ULL);return unsigned((((x+(x>>4))&0x0f0f0f0f0f0f0f0fULL)*0x0101010101010101ULL)>>56);}
 Canvas*Find(unsigned color){if(!color)return nullptr;for(auto&c:canvases)if(c.color==color)return &c;for(auto&c:canvases)if(!c.color){c.color=color;return &c;}return nullptr;}
 void Reset(){for(auto&c:canvases){c.color=c.w=c.h=c.covered=c.draws=0;c.world=false;c.planes=0;c.planeW=c.planeZ=0;}}
 void World(unsigned color){if(auto*c=Find(color))c->world=true;}
 // A flat perspective card is still 2D source artwork. Require one common
 // projective plane across every non-HUD batch, not merely a depth-free draw.
 template<class Params>bool FlatLayer(unsigned color,const Params&v){
  if(!v.vertices)return false;const unsigned n=v.elements?v.elementsCount:v.verticesCount;
  if(n<3||n>65536||(v.elements&&unsigned(v.elementsType)!=0x1401U&&unsigned(v.elementsType)!=0x1403U))return false;
  float w=0,z=0;
  for(unsigned i=0;i<n;++i){const unsigned j=!v.elements?i:unsigned(v.elementsType)==0x1401U?static_cast<const unsigned char*>(v.elements)[i]:static_cast<const unsigned short*>(v.elements)[i];if(j>=v.verticesCount)return false;const auto&q=v.vertices[j];if(q.modify||!std::isfinite(q.w)||!std::isfinite(q.z)||q.w<=1.f)return false;if(!i){w=q.w;z=q.z;}else if(std::abs(q.w-w)>.0001f||std::abs(q.z-z)>.0001f)return false;}
  auto*c=Find(color);if(!c||c->world)return false;
  if(c->planes&&(std::abs(w-c->planeW)>.0001f||std::abs(z-c->planeZ)>.0001f))return false;
  c->planeW=w;c->planeZ=z;++c->planes;return true;
 }
 void Rect(unsigned color,unsigned w,unsigned h,const std::array<float,4>&r,const std::array<float,4>&scissor){
  if(w<64||h<64||w>2048||h>1024)return;for(float v:r)if(!std::isfinite(v))return;for(float v:scissor)if(!std::isfinite(v))return;
  const int x0=int(std::ceil(std::max({0.f,r[0],scissor[0]})-.5f)),y0=int(std::ceil(std::max({0.f,r[1],scissor[1]})-.5f));
  const int x1=int(std::ceil(std::min({float(w),r[2],scissor[2]})-.5f)),y1=int(std::ceil(std::min({float(h),r[3],scissor[3]})-.5f));
  if(x0<0||y0<0||x1<=x0||y1<=y0||x1>int(w)||y1>int(h))return;
  auto*c=Find(color);if(!c||c->world)return;if(c->w!=w||c->h!=h){c->w=w;c->h=h;c->covered=c->draws=0;c->bits.assign(((w+63)/64)*h,0);}
  ++c->draws;const unsigned stride=(w+63)/64;
  for(int y=y0;y<y1;++y)for(unsigned word=unsigned(x0)/64;word<=unsigned(x1-1)/64;++word){
   const unsigned lo=std::max(unsigned(x0),word*64)-word*64,hi=std::min(unsigned(x1),word*64+64)-word*64;
   const std::uint64_t mask=(~0ULL<<lo)&(~0ULL>>(64-hi));auto&bits=c->bits[unsigned(y)*stride+word];c->covered+=Count(mask&~bits);bits|=mask;
  }
 }
 bool Continue(unsigned color,unsigned w,unsigned h,bool previous)const{if(!previous)return false;for(const auto&c:canvases)if(c.color==color)return !c.world&&c.w==w&&c.h==h&&c.draws>0;return false;}
 bool Complete(unsigned color,unsigned w,unsigned h)const{for(const auto&c:canvases)if(c.color==color)return !c.world&&c.w==w&&c.h==h&&c.draws>=8&&(c.covered==w*h||(c.draws>=64&&c.planes>=3&&std::uint64_t(c.covered)*3>=std::uint64_t(w)*h*2));return false;}
};
}
