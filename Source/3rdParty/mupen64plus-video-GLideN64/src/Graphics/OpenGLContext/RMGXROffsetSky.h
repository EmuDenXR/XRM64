#pragma once
#include <cstdint>
#include "RMGXRCameraProjectionFactor.h"
namespace rmgxr::offset_sky {
struct Sample {float nearDistance=0,height=0;std::array<float,3>origin{};std::array<float,2>focal{};};
// An unscaled translation-only model cancels horizontal camera translation,
// retaining a small world-up offset. No arbitrary rigid object-bank recovery.
inline bool Read(const float*p,const float*c,Sample&out){
 camera::Matrix inverse;if(!camera::InverseCameraProjection(p,inverse))return false;
 float peak=1;for(unsigned i=0;i<16;++i)if(!std::isfinite(c[i]))return false;
 for(unsigned i=0;i<12;++i)peak=std::max(peak,std::abs(p[i]));
 for(unsigned i=0;i<12;++i)if(std::abs(c[i]-p[i])>peak*.00002f)return false;
 const auto source=camera::Multiply(inverse,camera::Matrix{p[0],p[1],p[2],p[3],p[4],p[5],p[6],p[7],p[8],p[9],p[10],p[11],p[12],p[13],p[14],p[15]});
 camera::Matrix combined;std::copy(c,c+16,combined.begin());const auto sky=camera::Multiply(inverse,combined);
 for(const auto*m:{&source,&sky}){for(float v:*m)if(!std::isfinite(v))return false;if(std::abs((*m)[15]-1)>.005f)return false;}
 for(unsigned col=0;col<3;++col){if(std::abs(source[col*4+3])>.001f)return false;for(unsigned other=0;other<=col;++other){float dot=0;for(unsigned row=0;row<3;++row)dot+=source[col*4+row]*source[other*4+row];if(std::abs(dot-(col==other?1.f:0.f))>.002f)return false;}}
 const float nearW=-inverse[11]+inverse[15];if(std::abs(nearW)<1e-8f)return false;out.nearDistance=std::abs((-inverse[10]+inverse[14])/nearW);if(!std::isfinite(out.nearDistance)||out.nearDistance<=0)return false;
 float residual[3]{};for(unsigned axis=0;axis<3;++axis){out.origin[axis]=0;for(unsigned row=0;row<3;++row){residual[axis]+=source[axis*4+row]*sky[12+row];out.origin[axis]-=source[axis*4+row]*source[12+row];}}
 const float distance=std::hypot(out.origin[0],out.origin[2]),tolerance=std::min(out.nearDistance*.01f,distance*.00005f+.001f);
 if(distance<out.nearDistance||std::abs(residual[0])>tolerance||std::abs(residual[2])>tolerance||std::abs(residual[1])>out.nearDistance*.8f||std::abs(residual[1])<tolerance)return false;
 out.height=residual[1];out.focal={1/inverse[0],1/inverse[5]};return true;
}
// Numeric motion evidence only; no saved geometry or image replay. Static
// coincidences cannot arm this class. Every draw must independently requalify.
class Bank {
 bool valid=false,confirmed=false;uint64_t scope=0,last=0;Sample anchor{};
public:
 bool For(uint64_t key)const{return valid&&scope==key;}
 void Reset(){*this={};}
 bool Observe(uint64_t serial,uint64_t key,const Sample&s){
  bool same=valid&&scope==key&&serial>=last&&serial-last<=8&&std::abs(s.height-anchor.height)<=s.nearDistance*.005f&&std::abs(s.nearDistance-anchor.nearDistance)<=s.nearDistance*.005f;
  for(unsigned i=0;i<2;++i)same&=std::abs(s.focal[i]-anchor.focal[i])<=std::abs(s.focal[i])*.005f;
  if(!same){valid=true;confirmed=false;scope=key;last=serial;anchor=s;return false;}
  if(serial!=last&&std::hypot(s.origin[0]-anchor.origin[0],s.origin[2]-anchor.origin[2])>=s.nearDistance*.125f)confirmed=true;
  last=serial;return confirmed;
 }
};
// Alternating main color buffers must not erase each other's motion anchor.
class Tracker {
 std::array<Bank,4> banks{};unsigned next=0;
public:
 void Reset(){*this={};}
 bool Observe(uint64_t serial,uint64_t key,const Sample&s){
  for(auto&bank:banks)if(bank.For(key))return bank.Observe(serial,key,s);
  auto&bank=banks[next];next=(next+1)%banks.size();bank.Reset();return bank.Observe(serial,key,s);
 }
};
}
