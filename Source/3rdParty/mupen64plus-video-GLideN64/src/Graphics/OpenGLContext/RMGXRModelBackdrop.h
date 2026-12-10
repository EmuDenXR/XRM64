#pragma once
#include "RMGXRScreenGeometryMath.h"
#include <cstdint>
namespace rmgxr::model_backdrop {
// A zero-w source primitive behind the near plane has no authored image.
// Do not let inverse camera reprojection resurrect it as visible UI geometry.
template<class Params>bool EmptyProjectiveLayer(const Params&v){
 if(!v.vertices)return false;const unsigned n=v.elements?v.elementsCount:v.verticesCount;
 if(n<3||n>65536||(v.elements&&unsigned(v.elementsType)!=0x1401U&&unsigned(v.elementsType)!=0x1403U))return false;
 for(unsigned i=0;i<n;++i){const unsigned j=!v.elements?i:unsigned(v.elementsType)==0x1401U?static_cast<const unsigned char*>(v.elements)[i]:static_cast<const unsigned short*>(v.elements)[i];if(j>=v.verticesCount)return false;const auto&q=v.vertices[j];if(q.modify||!std::isfinite(q.x)||!std::isfinite(q.y)||!std::isfinite(q.z)||!std::isfinite(q.w)||q.w!=0.f||q.z>=0.f)return false;}return true;
}
inline bool StorageAllowed(unsigned w,unsigned h,unsigned limit){return w&&h&&limit&&w<=limit&&h<=limit&&std::uint64_t(w)*h<=16ULL*1024*1024;}
struct Pending {
 unsigned color=0,width=0,height=0;bool cleared=false,armed=false,mask=false,border=false;std::array<float,4>rect{};
 void Reset(){*this={};}
 bool Observe(unsigned c,unsigned w,unsigned h,const std::array<float,4>&r,bool clear,bool effect){
  if(!c||w<64||h<64)return false;for(float x:r)if(!std::isfinite(x))return false;
  const float rw=r[2]-r[0],rh=r[3]-r[1];
  if(r[0]<0||r[1]<0||r[2]>w||r[3]>h||rw<=0||rh<=0||(rw>w*.95f&&rh>h*.95f))return false;
  if(clear){Reset();color=c;width=w;height=h;rect=r;cleared=true;return false;}
  if(!effect||!cleared||c!=color||w!=width||h!=height)return false;
  for(unsigned k=0;k<4;++k)if(std::abs(rect[k]-r[k])>.25f)return false;
  armed=true;return true;
 }
 bool MaskShape(const std::array<float,4>&r)const{if(!cleared)return false;for(unsigned k=0;k<4;++k)if(!std::isfinite(r[k])||std::abs(r[k]-rect[k])>8)return false;return r[2]>r[0]&&r[3]>r[1];}
 bool BorderShape(const std::array<float,4>&r)const{
  if(!cleared)return false;for(float q:r)if(!std::isfinite(q))return false;if(r[2]<=r[0]||r[3]<=r[1])return false;
  const bool x=r[0]>=rect[0]-8&&r[2]<=rect[2]+8,y=r[1]>=rect[1]-8&&r[3]<=rect[3]+8;
  return (x&&((r[1]<=rect[1]+8&&r[3]>=rect[1]&&r[3]<=rect[1]+8)||(r[1]>=rect[3]-8&&r[1]<=rect[3]&&r[3]>=rect[3]-8)))||
   (y&&((r[0]<=rect[0]+8&&r[2]>=rect[0]&&r[2]<=rect[0]+8)||(r[0]>=rect[2]-8&&r[0]<=rect[2]&&r[2]>=rect[2]-8)));
 }
 template<class Params>bool Plane(unsigned c,const float*p,const float*scale,const float*trans,const Params&v,
                                const std::array<camera::Matrix,2>&native,std::array<camera::Matrix,2>&out,bool front=false)const{
  if(!armed||c!=color||!p||!scale||!trans||!v.vertices||p[15]<1||p[11]>=-.01f||p[0]<=0||p[5]<=0)return false;
  for(unsigned k=0;k<16;++k)if(!std::isfinite(p[k]))return false;
  if(scale[0]<=0||scale[1]<=0||(scale[0]*2>width*.95f&&scale[1]*2>height*.95f))return false;
  if(trans[0]-scale[0]<rect[0]-.5f||trans[0]+scale[0]>rect[2]+.5f||trans[1]-scale[1]<rect[1]-.5f||trans[1]+scale[1]>rect[3]+.5f)return false;
  const unsigned n=v.elements?v.elementsCount:v.verticesCount;
  if(n<3||n>65536||(v.elements&&unsigned(v.elementsType)!=0x1401U&&unsigned(v.elementsType)!=0x1403U))return false;
  float maximumClipDepth=front?1.f:-1.f;unsigned usable=0;for(unsigned i=0;i<n;++i){const unsigned j=!v.elements?i:unsigned(v.elementsType)==0x1401U?static_cast<const unsigned char*>(v.elements)[i]:static_cast<const unsigned short*>(v.elements)[i];if(j>=v.verticesCount)return false;const auto&q=v.vertices[j];if(q.modify||!std::isfinite(q.z)||!std::isfinite(q.w))return false;if(q.w<=.00001f)continue;const float depth=q.z/q.w;if(!std::isfinite(depth)||depth<=-1||depth>=.99f)continue;++usable;maximumClipDepth=front?std::min(maximumClipDepth,depth):std::max(maximumClipDepth,depth);}
  if(usable<3||maximumClipDepth<=-1||maximumClipDepth>=.99f)return false;camera::Matrix raster;if(!screen_geometry::RasterPlaneAtDepth(scale,trans,std::clamp(maximumClipDepth+(front?-.001f:.001f),-.999f,.99f),raster))return false;
  for(unsigned eye=0;eye<2;++eye)out[eye]=camera::Multiply(native[eye],raster);return true;
 }
};
}
