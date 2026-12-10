#pragma once
#include <cstdint>
#include "RMGXRCameraProjectionFactor.h"
namespace rmgxr::source_band {
struct Band {
 uint64_t serial=0;unsigned color=0,rows=0;float width=0,height=0;std::array<float,4>bounds{};camera::Matrix projection{};bool valid=false;std::array<std::array<float,4>,16>pieces{};
 void Observe(uint64_t frame,unsigned target,float w,float h,const std::array<float,4>&r,const float*p){
  if(serial!=frame||color!=target){*this={};serial=frame;color=target;}
  if(rows>=3&&bounds[1]<=height*.05f&&bounds[3]>=height*.95f&&CompleteRectangle())return;
  for(float v:r)if(!std::isfinite(v))return;
  if(!p||w<64||h<64||r[2]-r[0]<w*.1f||r[3]<=r[1]||r[3]-r[1]>h*.35f||r[0]<0||r[2]>w||r[1]<0||r[3]>h)return;
  camera::Matrix inverse;if(!camera::InverseCameraProjection(p,inverse,true))return;
  if(!rows){width=w;height=h;bounds=r;std::copy_n(p,16,projection.begin());valid=true;}
  else if(!std::equal(projection.begin(),projection.end(),p)||w!=width||h!=height||r[1]>bounds[3]+1){valid=false;return;}
  if(rows<16)pieces[rows++]=r;else valid=false;bounds[0]=std::min(bounds[0],r[0]);bounds[2]=std::max(bounds[2],r[2]);bounds[1]=std::min(bounds[1],r[1]);bounds[3]=std::max(bounds[3],r[3]);
 }
 bool CompleteRectangle()const{
  if(!valid||!rows||bounds[2]-bounds[0]<width*.9f)return false;
  std::array<float,32>ys{};for(unsigned i=0;i<rows;++i){ys[2*i]=pieces[i][1];ys[2*i+1]=pieces[i][3];}std::sort(ys.begin(),ys.begin()+2*rows);
  for(unsigned y=1;y<2*rows;++y){if(ys[y]-ys[y-1]<=1)continue;const float mid=(ys[y]+ys[y-1])*.5f;std::array<std::array<float,2>,16>spans{};unsigned count=0;for(unsigned i=0;i<rows;++i)if(pieces[i][1]<=mid&&pieces[i][3]>=mid)spans[count++]={pieces[i][0],pieces[i][2]};std::sort(spans.begin(),spans.begin()+count);float end=bounds[0];for(unsigned i=0;i<count;++i){if(spans[i][0]>end+1)return false;end=std::max(end,spans[i][1]);}if(end<bounds[2]-1)return false;}
  return true;
 }
 bool Sky(uint64_t frame,unsigned target)const{return valid&&serial==frame&&color==target&&CompleteRectangle()&&bounds[1]<=height*.5f&&bounds[3]-bounds[1]<height*.95f&&!Menu(frame,target);}
 bool Menu(uint64_t frame,unsigned target)const{return valid&&serial==frame&&color==target&&CompleteRectangle()&&rows>=3&&bounds[1]<=height*.05f&&bounds[3]>=height*.95f;}
};
}
