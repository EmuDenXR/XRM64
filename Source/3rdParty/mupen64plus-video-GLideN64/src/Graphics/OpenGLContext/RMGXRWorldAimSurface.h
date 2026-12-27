#pragma once
#include "RMGXRScreenAttachments.h"
#include "RMGXRCameraProjectionFactor.h"
namespace rmgxr::screen_attachment {
// Source-near procedural aiming strips have UI Z, not target Z. Recover the
// actual surface under each strip from this frame's opaque source triangles.
// No previous-frame attachment, GPU readback, or guessed distance is used.
struct WorldAimSurface {
 View view{};std::array<camera::Matrix,2>clip{};
 struct Triangle{float x[3],y[3],z[3],w[3];};
 std::array<Triangle,4096>triangles{};unsigned count=0;bool overflow=false;
 static bool Inside(const Triangle&t,float a,float b,float c){
  // Screen barycentrics may be negative when an authored triangle crosses W=0.
  // Recover the original affine barycentrics before testing its visible part.
  // Reject outside samples as soon as one affine weight is negative.
  // Test after dividing by W so triangles crossing the near plane still work.
  const float wa=a/t.w[0];if(wa<0)return false;
  const float wb=b/t.w[1];if(wb<0)return false;
  const float wc=c/t.w[2];if(wc<0)return false;
  const float reciprocal=wa+wb+wc;
  return std::isfinite(reciprocal)&&reciprocal>0;
 }
 void Reset(){count=0;overflow=false;view={};}
 template<class Params>void Observe(const View&v,const Params&p,const std::array<camera::Matrix,2>&native,bool fullRaster=false){
  if(!view.Same(v)){Reset();view=v;}if(overflow)return;clip=native;
  const unsigned n=p.elements?p.elementsCount:p.verticesCount;
  if(!p.vertices||n%3||n>65536||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return;
  for(unsigned i=0;i<n;i+=3){Triangle t{};bool valid=true;
   for(unsigned j=0;j<3;++j){const unsigned k=i+j,at=!p.elements?k:unsigned(p.elementsType)==0x1401U?static_cast<const unsigned char*>(p.elements)[k]:static_cast<const unsigned short*>(p.elements)[k];
    if(at>=p.verticesCount){valid=false;break;}const auto&q=p.vertices[at];
    if(q.modify||!std::isfinite(q.w)||(fullRaster?std::abs(q.w)<=.001f:q.w<=.001f)){valid=false;break;}
    t.x[j]=q.x/q.w*v.viewport[0]+v.viewport[3];t.y[j]=-q.y/q.w*v.viewport[1]+v.viewport[4];t.z[j]=q.z/q.w;t.w[j]=q.w;
    if(!std::isfinite(t.x[j])||!std::isfinite(t.y[j])||!std::isfinite(t.z[j])||(!fullRaster&&(t.z[j]<=0||t.z[j]>=1)))valid=false;
   }
   if(!valid)continue;
   const float w=2*v.viewport[0],h=2*v.viewport[1];
   if(!(fullRaster&&*std::min_element(t.w,t.w+3)<0)&&(*std::max_element(t.x,t.x+3)<(fullRaster?-w*.25f:w*.2f)||*std::min_element(t.x,t.x+3)>(fullRaster?w*1.25f:w*.8f)||*std::max_element(t.y,t.y+3)<(fullRaster?-h*.25f:h*.2f)||*std::min_element(t.y,t.y+3)>(fullRaster?h*1.25f:h*.8f)))continue;
   if(count==triangles.size()){overflow=true;return;}triangles[count++]=t;
  }
 }
 bool Route(const View&v,const std::array<float,4>&r,const std::array<float,4>&colour,std::array<camera::Matrix,2>&out)const{
  if(overflow||!count||!view.Same(v))return false;
  for(float f:r)if(!std::isfinite(f))return false;
  for(float f:colour)if(!std::isfinite(f))return false;
  const float w=2*v.viewport[0],h=2*v.viewport[1],rw=r[2]-r[0],rh=r[3]-r[1];
  const float hi=std::max({colour[0],colour[1],colour[2]}),lo=std::min({colour[0],colour[1],colour[2]});
  if(w<64||h<64||rw<=0||rh<=0||rw>w/16||rh>h/16||std::min(rw,rh)>2||hi<.75f||hi-lo<.5f||colour[3]<=0||colour[3]>.5f||r[0]<w*.2f||r[2]>w*.8f||r[1]<h*.2f||r[3]>h*.8f)return false;
  const float x=(r[0]+r[2])*.5f,y=(r[1]+r[3])*.5f;float z=1,slopeX=0,slopeY=0,intercept=0;bool hit=false;
  for(unsigned i=0;i<count;++i){const auto&t=triangles[i];const float d=(t.y[1]-t.y[2])*(t.x[0]-t.x[2])+(t.x[2]-t.x[1])*(t.y[0]-t.y[2]);if(std::abs(d)<.0001f)continue;
   const float a=((t.y[1]-t.y[2])*(x-t.x[2])+(t.x[2]-t.x[1])*(y-t.y[2]))/d,b=((t.y[2]-t.y[0])*(x-t.x[2])+(t.x[0]-t.x[2])*(y-t.y[2]))/d,c=1-a-b;
   const float candidate=a*t.z[0]+b*t.z[1]+c*t.z[2];
   if(Inside(t,a,b,c)&&candidate>0&&candidate<z){z=candidate;hit=true;
    slopeX=((t.y[1]-t.y[2])*t.z[0]+(t.y[2]-t.y[0])*t.z[1]+(t.y[0]-t.y[1])*t.z[2])/d;
    slopeY=((t.x[2]-t.x[1])*t.z[0]+(t.x[0]-t.x[2])*t.z[1]+(t.x[1]-t.x[0])*t.z[2])/d;
    intercept=t.z[0]-slopeX*t.x[0]-slopeY*t.y[0];
   }
  }
  camera::Matrix plane;if(!hit||!screen_geometry::RasterPlaneAtDepth(v.viewport.data(),v.viewport.data()+3,z,plane))return false;
  // Retain the picked triangle's depth slope across the whole thin strip.
  // A constant centre Z would bury half of a strip on a sloping surface.
  plane[2]=slopeX;plane[6]=slopeY;plane[14]=std::nextafter(intercept,-1.f);
  for(unsigned eye=0;eye<2;++eye)out[eye]=camera::Multiply(clip[eye],plane);return true;
 }
 bool Emitter(const View&v,float x,float y,std::array<camera::Matrix,2>&out,float*distance=nullptr)const{
  if(overflow||!count||!view.SameScope(v)||!std::isfinite(x)||!std::isfinite(y)||x< -v.viewport[0]*.5f||y< -v.viewport[1]*.5f||x>2.5f*v.viewport[0]||y>2.5f*v.viewport[1])return false;
  camera::Matrix sourceLens,consumerLens;if(!camera::InverseCameraProjection(view.projection.data(),sourceLens,true)||!camera::InverseCameraProjection(v.projection.data(),consumerLens,true))return false;
  for(unsigned k:{0U,5U,12U,13U})if(std::abs(sourceLens[k]-consumerLens[k])>std::max(.0001f,std::abs(consumerLens[k])*.005f))return false;
  float z=1;bool hit=false;
  for(unsigned i=0;i<count;++i){const auto&t=triangles[i];
   const float d=(t.y[1]-t.y[2])*(t.x[0]-t.x[2])+(t.x[2]-t.x[1])*(t.y[0]-t.y[2]);if(std::abs(d)<.0001f)continue;
   const float a=((t.y[1]-t.y[2])*(x-t.x[2])+(t.x[2]-t.x[1])*(y-t.y[2]))/d,b=((t.y[2]-t.y[0])*(x-t.x[2])+(t.x[0]-t.x[2])*(y-t.y[2]))/d,c=1-a-b;
   const float candidate=a*t.z[0]+b*t.z[1]+c*t.z[2];if(Inside(t,a,b,c)&&candidate>0&&candidate<z){z=candidate;hit=true;}
  }
  camera::Matrix plane;if(!hit||!screen_geometry::RasterPlaneAtDepth(v.viewport.data(),v.viewport.data()+3,z,plane))return false;
  const float reciprocalW=sourceLens[11]*z+sourceLens[15];if(!std::isfinite(reciprocalW)||reciprocalW<=0)return false;if(distance)*distance=1/reciprocalW;
  for(unsigned eye=0;eye<2;++eye)out[eye]=camera::Multiply(clip[eye],plane);return true;
 }

};
// Keep a bounded set of source cameras within this frame. A near-plane change
// for actors must not discard the room surface used by a later light sprite.
struct WorldSurfaceBank {
 std::array<WorldAimSurface,4>banks{};View scope{};unsigned count=0;bool overflow=false;
 void Reset(){for(auto&b:banks)b.Reset();scope={};count=0;overflow=false;}
 template<class Params>void Observe(const View&v,const Params&p,const std::array<camera::Matrix,2>&native){
  if(!scope.SameScope(v)){Reset();scope=v;}if(overflow){banks[0].Observe(v,p,native);return;}
  unsigned at=0;for(;at<count;++at)if(banks[at].view.Same(v))break;
  if(at==count){if(count==banks.size()){overflow=true;banks[0].Reset();banks[0].Observe(v,p,native);return;}++count;}
  banks[at].Observe(v,p,native,true);
 }
 bool Route(const View&v,const std::array<float,4>&r,const std::array<float,4>&colour,std::array<camera::Matrix,2>&out)const{
  if(!scope.SameScope(v))return false;if(overflow)return banks[0].Route(v,r,colour,out);for(unsigned i=0;i<count;++i)if(banks[i].Route(v,r,colour,out))return true;return false;
 }
 bool Emitter(const View&v,float x,float y,std::array<camera::Matrix,2>&out)const{
  if(overflow||!scope.SameScope(v))return false;float best=1e30f;bool hit=false;std::array<camera::Matrix,2>candidate;
  for(unsigned i=0;i<count;++i){float distance=0;if(banks[i].Emitter(v,x,y,candidate,&distance)&&distance<best){best=distance;out=candidate;hit=true;}}return hit;
 }
 // Pixel-camera target cursors carry no world Z. Pick the nearest native
 // surface under their centre from this source frame, independent of the UI
 // camera currently loaded. Native depth compares camera banks in eye units.
 bool CursorSurface(const View&v,const std::array<float,4>&r,std::array<camera::Matrix,2>&out)const{
  if(overflow||!scope.SameScope(v))return false;
  for(float f:r)if(!std::isfinite(f))return false;
  const float rw=r[2]-r[0],rh=r[3]-r[1],w=2*v.viewport[0],h=2*v.viewport[1];
  if(rw<8||rh<8||rw>w*.25f||rh>h*.25f||std::abs(rw-rh)>std::max(rw,rh)*.1f)return false;
  const float x=(r[0]+r[2])*.5f,y=(r[1]+r[3])*.5f;bool hit=false;float nearest=1;std::array<camera::Matrix,2>candidate;
  for(unsigned i=0;i<count;++i){const auto&b=banks[i];if(!b.Emitter(b.view,x,y,candidate))continue;
   const auto&m=candidate[0];const float ew=m[3]*x+m[7]*y+m[15],ez=m[2]*x+m[6]*y+m[14];
   if(!std::isfinite(ew)||!std::isfinite(ez)||ew<=1e-6f)continue;const float z=ez/ew;
   if(z> -1&&z<nearest){nearest=z;out=candidate;hit=true;}
  }
  return hit;
 }

 // A hollow aiming cue against empty sky is a direction, not a finite HUD
 // plane. Recover the exact source depth whose inverse homogeneous W is zero.
 bool CursorDirection(const View&v,std::array<camera::Matrix,2>&out)const{
  if(overflow||!scope.SameScope(v)||!count)return false;const WorldAimSurface*main=nullptr;
  for(unsigned i=0;i<count;++i)if(!banks[i].overflow&&banks[i].count&&(!main||banks[i].count>main->count))main=&banks[i];
  if(!main)return false;camera::Matrix inverse,plane;if(!camera::InverseCameraProjection(main->view.projection.data(),inverse,true)||std::abs(inverse[11])<1e-8f||!screen_geometry::RasterToClip(v.viewport.data(),v.viewport.data()+3,plane))return false;
  const float infinity=-inverse[15]/inverse[11];if(!std::isfinite(infinity)||std::abs(infinity)>2)return false;plane[10]=0;plane[14]=infinity;
  for(unsigned eye=0;eye<2;++eye){out[eye]=camera::Multiply(main->clip[eye],plane);for(unsigned col=0;col<4;++col)out[eye][col*4+2]=out[eye][col*4+3]*.9999f;for(float f:out[eye])if(!std::isfinite(f))return false;}
  return true;
 }

};

}
