#pragma once
#include <array>
#include <cmath>
#include <algorithm>
namespace rmgxr::source_surround {
// Per-source-frame proof only: no images, geometry pointers or callbacks.
class Tracker {
 unsigned count=0,target=0;bool invalid=false,valid=false;std::array<float,4> candidate{},published{};
public:
 void Reset(){count=target=0;invalid=valid=false;candidate=published={};}
 void Observe(unsigned width,unsigned height,unsigned color,unsigned depth,const float*scale,const float*centre,const std::array<float,4>&clip){
  if(invalid)return;
  const auto reject=[&]{invalid=true;};
  if(width<64||height<64||color==depth){reject();return;}
  for(float v:{scale[0],scale[1],centre[0],centre[1],clip[0],clip[1],clip[2],clip[3]})if(!std::isfinite(v)){reject();return;}
  const float w=clip[2]-clip[0],h=clip[3]-clip[1];
  if(w<width*.3f||h<height*.3f||w>width*.8f||h>height*.8f||clip[0]<width*.05f||clip[1]<height*.05f||clip[2]>width*.95f||clip[3]>height*.95f||
     std::abs(clip[0]+clip[2]-width)>2||std::abs(clip[1]+clip[3]-height)>2||
     std::abs(scale[0]*2-w)>2||std::abs(scale[1]*2-h)>2||std::abs(centre[0]-(clip[0]+clip[2])*.5f)>1||std::abs(centre[1]-(clip[1]+clip[3])*.5f)>1){reject();return;}
  const std::array<float,4> rect{clip[0]/width,clip[2]/width,1-clip[3]/height,1-clip[1]/height};
  if(count){if(target!=color){reject();return;}for(unsigned i=0;i<4;++i)if(std::abs(rect[i]-candidate[i])>.0001f){reject();return;}}
  else{target=color;candidate=rect;}
  ++count;
 }
 void EndFrame(bool sourceWork){if(sourceWork){valid=!invalid&&count>=4;if(valid)published=candidate;}count=target=0;invalid=false;candidate={};}
 bool Get(float*out)const{if(!valid||!out)return false;std::copy(published.begin(),published.end(),out);return true;}
};
using Rect=std::array<int,4>;
inline std::array<Rect,4> Ring(const float*b,unsigned w,unsigned h){
 const int l=int(std::lround(b[0]*w)),r=int(std::lround(b[1]*w)),bottom=int(std::lround(b[2]*h)),top=int(std::lround(b[3]*h));
 return {{{0,0,int(w),bottom},{0,top,int(w),int(h)},{0,bottom,l,top},{r,bottom,int(w),top}}};
}
}
