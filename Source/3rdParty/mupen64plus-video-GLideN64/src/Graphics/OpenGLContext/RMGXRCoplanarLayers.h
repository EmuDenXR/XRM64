#pragma once
#include "RMGXRCameraProjectionFactor.h"
#include <cstdint>
#include <limits>
namespace rmgxr::coplanar_layers {
struct Point {float x,y,z,w;};
struct Face {std::array<std::array<double,3>,3>view{};std::array<std::array<double,2>,3>screen{};std::array<double,3>normal{};double offset=0,span=0;};
// Each draw has one lens. Reuse just the transformed positions of repeated
// indices in that draw. Keep winding, normals and history per triangle.
struct VertexCache {
 struct Position {std::array<double,3> view;std::array<double,2> screen;};
 Position positions[64];
 std::uint64_t valid=0;
};
inline bool FaceFrom(const Point*p,const camera::Matrix&inverse,Face&out,
                     const std::uint8_t* indices,VertexCache& cache){
 for(unsigned i=0;i<3;++i){
  const unsigned index=indices?indices[i]:64;
  const auto bit=index<64 ? std::uint64_t(1)<<index : 0;
  if(cache.valid&bit){
   out.view[i]=cache.positions[index].view;
   out.screen[i]=cache.positions[index].screen;
   continue;
  }
  // Observe already validates the entire batch before mutating history.
  if(p[i].w<=0)return false;
  const float values[]{p[i].x,p[i].y,p[i].z,p[i].w};
  double q[4]{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)q[r]+=inverse[c*4+r]*values[c];if(std::abs(q[3])<1e-10)return false;
  for(unsigned r=0;r<3;++r){out.view[i][r]=q[r]/q[3];if(!std::isfinite(out.view[i][r])||std::abs(out.view[i][r])>1e7)return false;}out.screen[i]={p[i].x/p[i].w,p[i].y/p[i].w};if(std::abs(out.screen[i][0])>64||std::abs(out.screen[i][1])>64)return false;
  if(bit){cache.positions[index]={out.view[i],out.screen[i]};cache.valid|=bit;}
 }
 double a[3],b[3];for(unsigned r=0;r<3;++r){a[r]=out.view[1][r]-out.view[0][r];b[r]=out.view[2][r]-out.view[0][r];}
 out.normal={a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};double len=0;for(double v:out.normal)len+=v*v;len=std::sqrt(len);if(len<1e-8)return false;
 for(unsigned r=0;r<3;++r){out.normal[r]/=len;out.offset+=out.normal[r]*out.view[0][r];out.span+=a[r]*a[r]+b[r]*b[r];}out.span=std::sqrt(out.span);return std::isfinite(out.span);
}
inline bool Overlap(const Face&a,const Face&b){
 for(const auto*t:{&a,&b})for(unsigned i=0;i<3;++i){const auto&p=t->screen[i],&q=t->screen[(i+1)%3];double x=-(q[1]-p[1]),y=q[0]-p[0],len=std::hypot(x,y);if(len<1e-10)continue;x/=len;y/=len;
  double lo[2]{1e30,1e30},hi[2]{-1e30,-1e30};unsigned j=0;for(const auto*f:{&a,&b}){for(const auto&v:f->screen){const double d=x*v[0]+y*v[1];lo[j]=std::min(lo[j],d);hi[j]=std::max(hi[j],d);}++j;}
  if(std::min(hi[0],hi[1])-std::max(lo[0],lo[1])<=1e-6)return false;
 }return true;
}
class History {
 struct Proof {camera::Matrix lens{};std::uint64_t scope=0,material=0,frame=0;bool valid=false;};
 std::array<Proof,32>proofs{};unsigned proofNext=0;
 static bool SameLens(const camera::Matrix&a,const camera::Matrix&b){for(unsigned i:{0U,5U,11U,14U,15U})if(std::abs(a[i]-b[i])>1e-6f+.001f*std::max(std::abs(a[i]),std::abs(b[i])))return false;return true;}
 bool Retained(std::uint64_t frame,std::uint64_t scope,std::uint64_t material,const camera::Matrix&lens)const{
  for(const auto&p:proofs)if(p.valid&&p.scope==scope&&p.material==material&&frame>=p.frame&&frame-p.frame<=32&&SameLens(lens,p.lens))return true;return false;
 }
 void Remember(std::uint64_t frame,std::uint64_t scope,std::uint64_t material,const camera::Matrix&lens){
  for(auto&p:proofs)if(p.valid&&p.scope==scope&&p.material==material&&SameLens(lens,p.lens)){p={lens,scope,material,frame,true};return;}proofs[proofNext]={lens,scope,material,frame,true};proofNext=(proofNext+1)%proofs.size();
 }

 struct Entry {Face face;std::uint64_t material=0;double depthA=0,depthB=0;};
 std::array<Entry,1024>entries{};unsigned used=0,next=0;std::uint64_t serial=0,scope=0;std::array<float,16>cameraKey{};bool cameraValid=false,uniformDepth=true;
public:
 void Reset(){used=next=0;serial=scope=0;cameraValid=false;uniformDepth=true;for(auto&p:proofs)p.valid=false;proofNext=0;}
 bool Observe(std::uint64_t frame,std::uint64_t target,const float*p,std::uint64_t material,const Point*points,unsigned count,std::uint64_t proofScope=0,bool readOnlyDecal=false,const std::uint8_t* indices=nullptr){
  if(!p||!points||count<3||count>96||count%3)return false;
  for(unsigned i=0;i<count;++i)if(!std::isfinite(points[i].x)||!std::isfinite(points[i].y)||!std::isfinite(points[i].z)||!std::isfinite(points[i].w)||std::abs(points[i].w)<1e-8f)return false;
  camera::Matrix inverse;if(!camera::InverseCameraProjection(p,inverse,true))return false;
  const auto persistentScope=proofScope?proofScope:target;
  const bool retained=!readOnlyDecal&&Retained(frame,persistentScope,material,inverse);
  // Source matrix rebuilds can move a large translation by one float step.
  // Use relative float precision, not a fixed world-unit tolerance.
  bool same=cameraValid;for(unsigned i=0;i<16;++i)if(i%4!=2)same&=std::abs(cameraKey[i]-p[i])<=4*std::numeric_limits<float>::epsilon()*std::max({1.f,std::abs(cameraKey[i]),std::abs(p[i])});
  if(frame!=serial||target!=scope||!same){used=next=0;uniformDepth=true;serial=frame;scope=target;std::copy_n(p,16,cameraKey.begin());cameraValid=true;}
  double n=0,dot=0;for(unsigned c=0;c<3;++c){n+=double(p[c*4+3])*p[c*4+3];dot+=double(p[c*4+2])*p[c*4+3];}if(n<1e-12)return false;dot/=n;const double b=p[14]-dot*p[15];bool overlay=false;
  if(readOnlyDecal&&!used)return false;
  VertexCache cache;
  for(unsigned i=0;i<count;i+=3){Face face;if(!FaceFrom(points+i,inverse,face,indices?indices+i:nullptr,cache))continue;
   // Exact equality only: every stored face has the same depth mapping.
   // The old delta is then zero for every finite nonzero W, so all of its
   // candidate tests would immediately decline. Keep storing faces for a
   // later draw with a different mapping; mixed histories use the old loop.
   const bool sameDepth=used&&uniformDepth&&dot==entries[0].depthA&&b==entries[0].depthB;
   const bool compare=used&&(readOnlyDecal||!sameDepth);
   for(unsigned j=0;compare&&j<used&&!overlay;++j){const auto&e=entries[j];if(e.material==material)continue;
    const double delta=sameDepth?0.:dot-e.depthA+(b-e.depthB)/points[i].w;
    // Only a source-authored closer Z mapping, not equal-depth adjacent tiles
    // or arbitrary clip-range changes on different world surfaces.
    if(!(readOnlyDecal&&std::abs(delta)<=1e-6)&&(delta>=-1e-6||delta<-.25))continue;
    double alignment=0;for(unsigned r=0;r<3;++r)alignment+=face.normal[r]*e.face.normal[r];if(std::abs(alignment)<.9999)continue;
    bool plane=true;for(const auto&v:face.view){double d=-e.face.offset;for(unsigned r=0;r<3;++r)d+=e.face.normal[r]*v[r];plane&=std::abs(d)<=.0001+std::max(face.span,e.face.span)*.00005;}
    if(plane&&Overlap(face,e.face))overlay=true;
   }
   if(readOnlyDecal){if(overlay)return true;continue;} // Read-only art cannot become a backing surface.
   if(used&&(dot!=entries[0].depthA||b!=entries[0].depthB))uniformDepth=false;
   entries[next]={face,material,dot,b};next=(next+1)%entries.size();used=std::min(used+1,unsigned(entries.size()));
  }if(readOnlyDecal)return overlay; // Require current-frame plane/overlap proof.
  if(overlay)Remember(frame,persistentScope,material,inverse);return overlay||retained;
 }
};
}
