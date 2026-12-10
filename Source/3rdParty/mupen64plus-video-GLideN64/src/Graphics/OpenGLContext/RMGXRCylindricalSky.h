#pragma once
#include "RMGXRCameraProjectionFactor.h"
namespace rmgxr::cylindrical_sky {
using camera::Matrix;
using Point=std::array<float,4>;
// Cropping a proved main-camera shell cannot change its depth class.
// Keep camera ownership strict while accepting any contained positive scissor.
inline bool Aperture(float width,float height,const float*scale,const float*centre,const std::array<float,4>&clip){
 if(width<64||height<64||!scale||!centre||!std::isfinite(width)||!std::isfinite(height))return false;
 for(unsigned i=0;i<2;++i)if(!std::isfinite(scale[i])||!std::isfinite(centre[i]))return false;
 for(float v:clip)if(!std::isfinite(v))return false;
 if(scale[0]*2<width*.9f||scale[0]*2>width||scale[1]*2<height*.9f||scale[1]*2>height||
    std::abs(centre[0]-width*.5f)>1||std::abs(centre[1]-height*.5f)>1)return false;
 return clip[0]>=0&&clip[1]>=0&&clip[2]<=width&&clip[3]<=height&&clip[0]<clip[2]&&clip[1]<clip[3]&&
  clip[0]>=centre[0]-scale[0]-1&&clip[2]<=centre[0]+scale[0]+1&&
  clip[1]>=centre[1]-scale[1]-1&&clip[3]<=centre[1]+scale[1]+1;
}
// A source camera at the origin, surrounded by an orthogonal cylindrical
// model. Permit authored vertical compression/offset, not a translated world.
struct Frame {
 Matrix inverse{},model{};std::array<float,3>length2{};float nearDistance=0;
 bool Read(const Matrix&p,const Matrix&c){
  if(!camera::InverseCameraProjection(p.data(),inverse,true))return false;
  const auto view=camera::Multiply(inverse,p);model=camera::Multiply(inverse,c);
  const float nearW=-inverse[11]+inverse[15];
  if(std::abs(nearW)<1e-8f)return false;
  nearDistance=std::abs((-inverse[10]+inverse[14])/nearW);
  if(!std::isfinite(nearDistance)||nearDistance<=0)return false;
  for(float v:model)if(!std::isfinite(v))return false;
  if(std::abs(view[15]-1)>.001f||std::abs(model[15]-1)>.001f)return false;
  float source2=0;for(unsigned r=0;r<3;++r)source2+=view[12+r]*view[12+r];
  if(std::sqrt(source2)>nearDistance*.001f)return false;
  for(unsigned i=0;i<3;++i){
   if(std::abs(model[i*4+3])>.001f)return false;
   length2[i]=0;for(unsigned r=0;r<3;++r)length2[i]+=model[i*4+r]*model[i*4+r];
   if(length2[i]<.0625f||length2[i]>16)return false;
   for(unsigned j=0;j<i;++j){float dot=0;for(unsigned r=0;r<3;++r)dot+=model[i*4+r]*model[j*4+r];
    if(std::abs(dot)>.001f*std::sqrt(length2[i]*length2[j]))return false;}
  }
  if(std::abs(length2[0]-length2[2])>.001f*length2[0])return false;
  // The cylinder's up axis follows the source up axis, including reflection.
  float upDot=0;for(unsigned r=0;r<3;++r)upDot+=model[4+r]*view[4+r];
  if(std::abs(upDot)<.999f*std::sqrt(length2[1]))return false;
  float offset[3]{};
  for(unsigned i=0;i<3;++i)for(unsigned r=0;r<3;++r)offset[i]+=model[i*4+r]*model[12+r]/std::sqrt(length2[i]);
  return std::hypot(offset[0],offset[2])<=nearDistance*.01f&&std::abs(offset[1])<=nearDistance*.75f;
 }
 bool Quad(const std::array<Point,6>&clip)const{
  std::array<std::array<float,3>,6>q{};
  for(unsigned i=0;i<6;++i){Point eye{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)eye[r]+=inverse[c*4+r]*clip[i][c];
   if(!std::isfinite(eye[3])||std::abs(eye[3]-1)>.003f)return false;
   for(unsigned a=0;a<3;++a){for(unsigned r=0;r<3;++r)q[i][a]+=model[a*4+r]*(eye[r]/eye[3]-model[12+r])/length2[a];if(!std::isfinite(q[i][a]))return false;}
  }
  const float radius=std::hypot(q[0][0],q[0][2]),eps=std::max(.001f,radius*.0002f);
  if(radius*std::sqrt(length2[0])<nearDistance*3)return false;
  // N64 object coordinates are signed integers; independently rounded ring
  // endpoints need not lie on an analytically exact circle. Cap at1% radius.
  const float radiusEps=std::min(radius*.01f,std::max(1.5f,eps));
  std::array<std::array<float,2>,2>ends{};float ys[2]{};unsigned ne=0,ny=0,mask=0,ids[6]{};
  for(unsigned i=0;i<6;++i){if(std::abs(std::hypot(q[i][0],q[i][2])-radius)>radiusEps)return false;
   unsigned e=0;for(;e<ne;++e)if(std::hypot(q[i][0]-ends[e][0],q[i][2]-ends[e][1])<=eps)break;
   if(e==ne){if(ne==2)return false;ends[ne++]={q[i][0],q[i][2]};}
   unsigned y=0;for(;y<ny;++y)if(std::abs(q[i][1]-ys[y])<=eps)break;
   if(y==ny){if(ny==2)return false;ys[ny++]=q[i][1];}
   ids[i]=e+2*y;mask|=1U<<ids[i];
  }
  if(ne!=2||ny!=2||mask!=15||std::abs(ys[1]-ys[0])<radius*.01f)return false;
  const float chord=std::hypot(ends[0][0]-ends[1][0],ends[0][1]-ends[1][1]);
  if(chord<radius*.01f||chord>radius)return false;
  unsigned counts[4]{};for(unsigned id:ids)++counts[id];
  for(unsigned i:{0U,3U})if(ids[i]==ids[i+1]||ids[i]==ids[i+2]||ids[i+1]==ids[i+2])return false;
  // The shared vertices must be a diagonal, not two copies of one triangle.
  unsigned shared=0;for(unsigned i=0;i<4;++i){if(counts[i]==2)shared|=1U<<i;else if(counts[i]!=1)return false;}
  return shared==6||shared==9;
 }
 // Upper opening only. Preserve its exact live rim, fill with one sampled
 // source edge color; never extend the original UV image to a pole.
 bool Cap(const std::array<Point,6>&clip,const Matrix&combined,std::array<Point,3>&triangle,std::array<unsigned,2>&edge)const{
  const float upLength=std::sqrt(length2[1]);if(std::abs(model[5])<upLength*.5f)return false;
  const float sign=model[5]>0?1.f:-1.f;std::array<std::array<float,3>,6>q{};float high=-1e30f;
  for(unsigned i=0;i<6;++i){Point eye{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)eye[r]+=inverse[c*4+r]*clip[i][c];
   if(!std::isfinite(eye[3])||std::abs(eye[3]-1)>.003f)return false;
   for(unsigned a=0;a<3;++a)for(unsigned r=0;r<3;++r)q[i][a]+=model[a*4+r]*(eye[r]/eye[3]-model[12+r])/length2[a];
   high=std::max(high,sign*q[i][1]);
  }
  const float radius=std::hypot(q[0][0],q[0][2])*std::sqrt(length2[0]);float offset=0;
  for(unsigned r=0;r<3;++r)offset+=sign*model[4+r]*model[12+r]/upLength;
  if(high*upLength+offset<radius*.4f)return false;
  unsigned count=0;
  for(unsigned i=0;i<6;++i)if(std::abs(sign*q[i][1]-high)<std::max(.001f,high*.0002f)){
   if(!count)edge[count++]=i;
   else if(std::hypot(q[i][0]-q[edge[0]][0],q[i][2]-q[edge[0]][2])>radius*.001f){edge[count++]=i;break;}
  }
  if(count!=2)return false;
  triangle[0]=clip[edge[0]];triangle[1]=clip[edge[1]];
  for(unsigned r=0;r<4;++r)triangle[2][r]=combined[4+r]*sign; // Direction at infinity, not a finite lid.
  return true;
 }

};
class Tracker {
 bool open=false,closed=false;unsigned target=0;Matrix projection{},combined{};Frame frame;
public:
 void Reset(){open=closed=false;target=0;}
 bool Cap(const std::array<Point,6>&points,std::array<Point,3>&triangle,std::array<unsigned,2>&edge)const{return open&&frame.Cap(points,combined,triangle,edge);}
 void End(){if(open){open=false;closed=true;}}
 bool Observe(bool eligible,bool beforeWorld,unsigned t,const Matrix&p,const Matrix&c,const std::array<Point,6>&points,Matrix&inverse){
  if(closed)return false;
  if(!eligible){if(open){open=false;closed=true;}return false;}
  if(open){if(t!=target||p!=projection||c!=combined){open=false;closed=true;return false;}}
  else if(!beforeWorld||!frame.Read(p,c))return false;
  if(!frame.Quad(points)){if(open){open=false;closed=true;}return false;}
  open=true;target=t;projection=p;combined=c;inverse=frame.inverse;return true;
 }
};
}
