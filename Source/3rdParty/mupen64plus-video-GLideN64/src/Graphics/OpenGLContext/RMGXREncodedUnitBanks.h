#pragma once
#include "RMGXRCameraProjectionFactor.h"
#include <cstdint>
namespace rmgxr::encoded_units {
using camera::Matrix;
// Identical angular camera basis with proportional clip translation AND near
// offset proves a coordinate-unit bank, rather than a changed near plane alone.
inline float Ratio(const Matrix&current,const Matrix&reference){
 for(const auto*p:{&current,&reference})for(float v:*p)if(!std::isfinite(v))return 1;
 if(std::abs(reference[15])<1||std::abs(current[15])<1)return 1;
 const float ratio=current[15]/reference[15],integer=std::round(ratio);
 if(integer<2||integer>64||std::abs(ratio-integer)>.001f*integer)return 1;
 for(unsigned i:{0U,1U,3U,4U,5U,7U,8U,9U,11U})if(std::abs(current[i]-reference[i])>.0001f*std::max(1.f,std::abs(reference[i])))return 1;
 for(unsigned i:{12U,13U,15U})if(std::abs(current[i]/integer-reference[i])>.002f)return 1;
 Matrix a,b;if(!camera::InverseCameraProjection(current.data(),a,true)||!camera::InverseCameraProjection(reference.data(),b,true))return 1;
 // Canonical perspective inverse stores reciprocal depth offset at [11].
 if(std::abs(a[11]*integer-b[11])>.002f*std::abs(b[11])+1e-7f)return 1;
 return 1/integer;
}
// A proved proportional pair can itself be camera-relative to a world bank.
// Require the third bank's identical angular basis, a translated world origin,
// axis-centred relative pair, and an integral total unit ratio. Near range alone
// never seeds this correction: Ratio(current,reference) must already prove it.
inline float WorldRatio(const Matrix&current,const Matrix&reference,const Matrix&world){
 const float pair=Ratio(current,reference);if(pair==1)return 1;
 if(std::abs(reference[12])+std::abs(reference[13])>.002f||std::abs(current[12])+std::abs(current[13])>.02f||std::abs(world[12])+std::abs(world[13])<1)return pair;
 for(unsigned i:{0U,1U,3U,4U,5U,7U,8U,9U,11U})if(std::abs(current[i]-world[i])>.0001f*std::max(1.f,std::abs(world[i])))return pair;
 Matrix a,b;if(!camera::InverseCameraProjection(current.data(),a,true)||!camera::InverseCameraProjection(world.data(),b,true))return pair;
 const float ratio=b[11]/a[11],integer=std::round(ratio);
 if(integer<2||integer>64||std::abs(ratio-integer)>.002f*integer)return pair;
 return 1/integer;
}
class History {
 std::array<Matrix,8>banks{};unsigned used=0;uint64_t key=0,frame=0;
public:
 void Reset(){*this={};}
 bool Normalize(uint64_t nextKey,uint64_t nextFrame,const float*p,Matrix&inverse){
  if(key!=nextKey||frame!=nextFrame){used=0;key=nextKey;frame=nextFrame;}
  Matrix current;std::copy_n(p,16,current.begin());
  for(unsigned i=0;i<used;++i){float scale=Ratio(current,banks[i]);if(scale==1)continue;for(unsigned j=0;j<i;++j){const float worldScale=WorldRatio(current,banks[i],banks[j]);if(worldScale!=scale){scale=worldScale;break;}}for(unsigned c=0;c<4;++c)for(unsigned r=0;r<3;++r)inverse[c*4+r]*=scale;return true;}
  for(unsigned i=0;i<used;++i)if(std::memcmp(current.data(),banks[i].data(),sizeof(float)*16)==0)return false;
  Matrix check;if(used<banks.size()&&camera::InverseCameraProjection(p,check,true))banks[used++]=current;
  return false;
 }
};
}
