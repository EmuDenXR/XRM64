#pragma once
#include "RMGXRScreenDepthGeometry.h"
#include "RMGXRScreenGeometryMath.h"
#include "RMGXRCameraProjectionFactor.h"
namespace rmgxr::camera_origin_image {
// A source raster image can be deliberately placed at a scene model origin.
// Require a live matching scene camera, a centred untranslated uniform model,
// and an origin-containing seed. Adjacent image strips share only that proof.
struct Run {
 std::uint64_t frame=0,style=0;unsigned color=0,width=0,height=0,count=0;
 camera::Matrix projection{},model{};std::array<float,4>bounds{};
 void Reset(){*this={};}
 bool Route(std::uint64_t f,unsigned c,unsigned w,unsigned h,std::uint64_t s,const float*p,const float*m,
            const float*scale,const float*trans,const screen_depth::Scene&scene,const std::array<float,4>&r,std::array<camera::Matrix,2>&out){
  if(!p||!m||!scene.valid||scene.frame!=f||scene.color!=c||w<64||h<64)return false;
  for(unsigned i=0;i<16;++i)if(!std::isfinite(p[i])||!std::isfinite(m[i]))return false;
  camera::Matrix inverse;if(!camera::InverseCameraProjection(p,inverse,true)||!screen_depth::SameLens(inverse,scene.inverse))return false;
  for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,11U,12U,13U,14U})if(std::abs(m[i])>.00001f)return false;
  if(m[0]<=0||m[0]>=1||std::abs(m[0]-m[5])>.00001f||std::abs(m[0]-m[10])>.00001f||std::abs(m[15]-1)>.00001f||p[15]<=.001f)return false;
  // A camera-baked perspective, not a stale canonical HUD lens.
  if(std::abs(p[3])+std::abs(p[7])<.001f)return false;
  for(unsigned i=0;i<2;++i)if(!std::isfinite(scale[i])||!std::isfinite(trans[i])||std::abs(scale[i]-(i?h:w)*.5f)>1||std::abs(trans[i]-scale[i])>1)return false;
  for(float v:r)if(!std::isfinite(v))return false;
  const float rw=r[2]-r[0],rh=r[3]-r[1],z=p[14]/p[15],x=p[12]/p[15]*scale[0]+trans[0],y=trans[1]-p[13]/p[15]*scale[1];
  if(r[0]<0||r[1]<0||r[2]>w||r[3]>h||rw<w/32.f||rh<2||rw>w*.5f||rh>h*.5f||std::abs(z)>=1)return false;
  bool same=count&&frame==f&&color==c&&width==w&&height==h&&style==s;
  for(unsigned i=0;i<16&&same;++i)same=projection[i]==p[i]&&model[i]==m[i];
  if(!same){if(x<r[0]||x>r[2]||y<r[1]||y>r[3]||rh<h/16.f)return false;}
  else if(count>=16||r[0]>bounds[2]+1||r[2]<bounds[0]-1||r[1]>bounds[3]+1||r[3]<bounds[1]-1)return false;
  camera::Matrix raster;if(!screen_geometry::RasterPlaneAtDepth(scale,trans,z,raster))return false;
  for(unsigned eye=0;eye<2;++eye)out[eye]=camera::Multiply(scene.clip[eye],raster);
  if(!same){Reset();frame=f;color=c;width=w;height=h;style=s;bounds=r;std::copy(p,p+16,projection.begin());std::copy(m,m+16,model.begin());}
  else{bounds={std::min(bounds[0],r[0]),std::min(bounds[1],r[1]),std::max(bounds[2],r[2]),std::max(bounds[3],r[3])};}
  ++count;return true;
 }
};
}
