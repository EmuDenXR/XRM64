#include <cassert>
#include <iostream>
#include "NativeCameraProjection.hpp"
using namespace rmgxr::projection;
XrQuaternionf mul(XrQuaternionf a,XrQuaternionf b){return {a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w,a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z};}
std::array<XrView,2> views(XrPosef head){std::array<XrView,2>v{};auto m=PoseMatrix(head);for(int i=0;i<2;++i){v[i].pose=head;float ipd=i?.032f:-.032f;v[i].pose.position.x+=m[0]*ipd;v[i].pose.position.y+=m[1]*ipd;v[i].pose.position.z+=m[2]*ipd;v[i].fov={-.7f,.85f,.8f,-.6f};}return v;}
int main(){unsigned cases=0;for(float pitch:{-.45f,0.f,.45f})for(float yaw:{-.8f,0.f,.8f})for(float roll:{-.2f,.2f}){
 XrPosef h{};h.orientation=mul(mul({0,std::sin(yaw/2),0,std::cos(yaw/2)},{std::sin(pitch/2),0,0,std::cos(pitch/2)}),{0,0,std::sin(roll/2),std::cos(roll/2)});h.position={.7f,1.2f,-.3f};auto v=views(h);XrPosef anchor{};assert(HeadPose(v,anchor));std::array<Matrix,2>out{};assert(BuildNative(v,anchor,100,out));
 for(int i=0;i<2;++i){const auto&m=out[i];float w=m[15]-m[11]*100;float x=(m[12]-m[8]*100)/w,y=(m[13]-m[9]*100)/w;float l=std::tan(v[i].fov.angleLeft),r=std::tan(v[i].fov.angleRight),d=std::tan(v[i].fov.angleDown),u=std::tan(v[i].fov.angleUp);float expectedX=2/(r-l)*(i?-.032f:.032f)-(r+l)/(r-l),expectedY=-(u+d)/(u-d);assert(std::abs(x-expectedX)<1e-5f&&std::abs(y-expectedY)<1e-5f);++cases;}
 // Same anchor while moving preserves 6DoF. Reanchoring recovers gaze center.
 h.position.y+=.25f;auto moved=views(h);assert(BuildNative(moved,anchor,100,out));auto m=out[0];float oldY=(m[13]-m[9]*100)/(m[15]-m[11]*100);assert(HeadPose(moved,anchor));assert(BuildNative(moved,anchor,100,out));m=out[0];float newY=(m[13]-m[9]*100)/(m[15]-m[11]*100);assert(std::abs(newY-oldY)>.2f);++cases;
 std::array<Matrix,2>plane{};assert(BuildAnchoredPlane(moved,anchor,2,2.5f,plane));
 for(unsigned eye=0;eye<2;++eye){const auto&a=out[eye];const float w=a[15]-a[11]*250;assert(std::abs((a[12]-a[8]*250)/w-plane[eye][12]/plane[eye][15])<1e-5f);assert(std::abs((a[13]-a[9]*250)/w-plane[eye][13]/plane[eye][15])<1e-5f);++cases;}
 assert(!BuildAnchoredPlane(moved,anchor,0,2.5f,plane));
 }
 // World placement changes neither runtime FOV/IPD nor the original recenter.
 XrPosef origin{};origin.orientation.w=1;auto v=views(origin);std::array<Matrix,2>base{},scaled{};
 assert(BuildNative(v,origin,100,base));assert(BuildNative(v,origin,100,scaled,1));assert(base==scaled);
 for(float scale:{.01f,.125f,.25f,.5f,1.f,2.f,4.f,8.f,9.f,16.f,32.f}){assert(BuildNative(v,origin,100,scaled,scale));for(unsigned eye=0;eye<2;++eye)for(unsigned i=0;i<12;++i)assert(std::abs(scaled[eye][i]-base[eye][i]*scale)<.00001f);++cases;}
 // Actual visible width at a fixed one-metre focus plane must follow size.
 for(float size:{.125f,.5f,1.f,2.f,8.f}){
  const auto pivot=PlaceWorld(origin,{size,0,0,0});
  assert(BuildNative(v,pivot,100,scaled,size));
  for(unsigned eye=0;eye<2;++eye){
   const auto&m=scaled[eye];const float w=m[15]-100*m[11];
   const float baseW=base[eye][15]-100*base[eye][11];
   assert(std::abs(w-baseW)<.00001f);
   const float width=20*m[0]/w,baseWidth=20*base[eye][0]/baseW;
   assert(std::abs(width/baseWidth-size)<.00001f);
   assert(std::abs((m[12]-100*m[8])/w-(base[eye][12]-100*base[eye][8])/baseW)<.00001f);
   ++cases;
  }
 }
 XrPosef tilted=origin;tilted.orientation={0,std::sin(.4f),0,std::cos(.4f)};
 const auto tiltedM=PoseMatrix(tilted);const auto doubled=PlaceWorld(tilted,{2,0,0,0});
 assert(std::abs(doubled.position.x-tiltedM[8])<.00001f);
 assert(std::abs(doubled.position.z-tiltedM[10])<.00001f);
 for(float bad:{0.f,-1.f,.009f,32.001f,NAN,INFINITY})assert(!BuildNative(v,origin,100,scaled,bad));
 auto placed=PlaceWorld(origin,{1,.3f,.2f,1});assert(std::abs(placed.position.x-.3f)<1e-5&&std::abs(placed.position.y-.2f)<1e-5&&std::abs(placed.position.z+1)<1e-5);
 auto limits=ClampWorld({NAN,INFINITY,-100,100});assert(limits.scale==1&&limits.x==0&&limits.y==-20&&limits.depth==80);
 origin.orientation={0,std::sin(.4f),0,std::cos(.4f)};placed=PlaceWorld(origin,{1,0,0,1});const auto m=PoseMatrix(origin);assert(std::abs(placed.position.x+m[8])<1e-5&&std::abs(placed.position.z+m[10])<1e-5);
 std::cout<<cases<<" centering cases PASS: pitched/yawed/rolled initial gaze, arbitrary height, asymmetric runtime FOV, IPD, fixed-anchor 6DoF and reanchor recovery\n";
}
