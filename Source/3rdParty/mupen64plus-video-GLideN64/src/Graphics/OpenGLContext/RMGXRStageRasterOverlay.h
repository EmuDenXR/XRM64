#pragma once
#include "RMGXRScreenAttachments.h"
namespace rmgxr::screen_attachment {
// A four-corner cursor texture can carry an interactive overlay for a
// contained depth-free 3D stage. Scope to its exact camera/target/source frame.
struct StageOverlay {
 View view{};std::array<camera::Matrix,2> clip{};unsigned draws=0;bool blocked=false;
 std::array<float,4> bounds{1e30f,1e30f,-1e30f,-1e30f};float nearZ=1;
 struct Triangle{std::array<float,3>x,y,z;};std::array<Triangle,512>triangles{};unsigned triangleCount=0;
 void Reset(){*this={};}
 template<class Params>void Observe(const View&v,const Params&p,const std::array<camera::Matrix,2>&native,bool eligible){
  if(!view.SameScope(v)){Reset();view=v;}
  if(!eligible||!view.Same(v)){blocked=true;return;}
  const auto&m=v.projection;
  if(m[3]!=0||m[7]!=0||std::abs(m[11]+1)>.0001f||m[15]<32||m[0]<=0||m[5]<=0){blocked=true;return;}
  const unsigned n=p.elements?p.elementsCount:p.verticesCount;
  if(!p.vertices||n<3||n>4096||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U)){blocked=true;return;}
  for(unsigned i=0;i<n;++i){const unsigned at=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const unsigned char*>(p.elements)[i]:static_cast<const unsigned short*>(p.elements)[i];
   if(at>=p.verticesCount){blocked=true;return;}const auto&q=p.vertices[at];
   if(q.modify||!std::isfinite(q.x)||!std::isfinite(q.y)||!std::isfinite(q.z)||!std::isfinite(q.w)||q.w<=0){blocked=true;return;}
   const float x=q.x/q.w*v.viewport[0]+v.viewport[3],y=-q.y/q.w*v.viewport[1]+v.viewport[4],z=q.z/q.w;
   if(!std::isfinite(x)||!std::isfinite(y)||z<=0||z>=1){blocked=true;return;}
   bounds[0]=std::min(bounds[0],x);bounds[1]=std::min(bounds[1],y);bounds[2]=std::max(bounds[2],x);bounds[3]=std::max(bounds[3],y);nearZ=std::min(nearZ,z);
  }
  if(n%3||triangleCount+n/3>triangles.size()){blocked=true;return;}
  for(unsigned i=0;i<n;i+=3){auto&t=triangles[triangleCount++];for(unsigned j=0;j<3;++j){unsigned k=i+j;const unsigned at=!p.elements?k:unsigned(p.elementsType)==0x1401U?static_cast<const unsigned char*>(p.elements)[k]:static_cast<const unsigned short*>(p.elements)[k];const auto&q=p.vertices[at];t.x[j]=q.x/q.w*v.viewport[0]+v.viewport[3];t.y[j]=-q.y/q.w*v.viewport[1]+v.viewport[4];t.z[j]=q.z/q.w;}}
  clip=native;++draws;
 }
 bool PickDepth(const std::array<float,4>&r,float&depth)const{
  bool hit=false;depth=1;
  for(float u:{.35f,.5f,.65f})for(float v:{.35f,.5f,.65f}){const float x=r[0]+u*(r[2]-r[0]),y=r[1]+v*(r[3]-r[1]);
   for(unsigned i=0;i<triangleCount;++i){const auto&t=triangles[i];const float d=(t.y[1]-t.y[2])*(t.x[0]-t.x[2])+(t.x[2]-t.x[1])*(t.y[0]-t.y[2]);if(std::abs(d)<.0001f)continue;
    const float a=((t.y[1]-t.y[2])*(x-t.x[2])+(t.x[2]-t.x[1])*(y-t.y[2]))/d,b=((t.y[2]-t.y[0])*(x-t.x[2])+(t.x[0]-t.x[2])*(y-t.y[2]))/d,c=1-a-b;
    if(a>=0&&b>=0&&c>=0){depth=std::min(depth,a*t.z[0]+b*t.z[1]+c*t.z[2]);hit=true;}
   }
  }return hit;
 }
 bool RouteCursor(const View&v,const std::array<float,4>&r,bool cursor,std::array<camera::Matrix,2>&out){
  if(!cursor||blocked||draws<12||!view.Same(v))return false;
  const float w=v.viewport[0]*2,h=v.viewport[1]*2,bw=bounds[2]-bounds[0],bh=bounds[3]-bounds[1];
  if(w<64||h<64||bw<w*.1f||bw>w*.55f||bh<h*.2f||bh>h*1.5f||bounds[0]<w*.15f||bounds[2]>w*.85f)return false;
  for(float f:r)if(!std::isfinite(f))return false;
  if(r[2]<=r[0]||r[3]<=r[1]||r[2]-r[0]>w*.3f||r[3]-r[1]>h*.25f||r[0]<bounds[0]-8||r[2]>bounds[2]+8||r[1]<bounds[1]-8||r[3]>bounds[3]+8)return false;
  float depth;if(!PickDepth(r,depth))return false;
  camera::Matrix plane;if(!screen_geometry::RasterPlaneAtDepth(v.viewport.data(),v.viewport.data()+3,depth,plane))return false;
  for(unsigned eye=0;eye<2;++eye)out[eye]=camera::Multiply(clip[eye],plane);
  return true;
 }
};
}
