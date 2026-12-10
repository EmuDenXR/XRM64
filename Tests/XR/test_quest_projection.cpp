#include "NativeCameraProjection.hpp"
#include <cassert>
#include <iostream>
using namespace rmgxr::projection;
static std::array<float,3> project(const Matrix&m,float x,float y,float z){float w=m[3]*x+m[7]*y+m[11]*z+m[15];return {(m[0]*x+m[4]*y+m[8]*z+m[12])/w,(m[1]*x+m[5]*y+m[9]*z+m[13])/w,(m[2]*x+m[6]*y+m[10]*z+m[14])/w};}
int main(){
 std::array<XrView,2> v{{{XR_TYPE_VIEW},{XR_TYPE_VIEW}}};
 for(unsigned e=0;e<2;++e){v[e].pose.orientation.w=1;v[e].pose.position={e?.032f:-.032f,1.6f,0};v[e].fov={-.8f,.8f,.8f,-.8f};}
 XrPosef anchor{};assert(HeadPose(v,anchor));std::array<Matrix,2> n,p,b;assert(BuildNative(v,anchor,100,n));assert(BuildAnchoredPlane(v,anchor,2,2.5f,p));assert(BuildScreenPlane(v,anchor,32,24,20,0,0,b));
 auto nearL=project(n[0],0,0,-100),nearR=project(n[1],0,0,-100),farL=project(n[0],0,0,-1000),farR=project(n[1],0,0,-1000);
 assert(nearL[0]>nearR[0]);assert(nearL[0]-nearR[0]>farL[0]-farR[0]);assert(std::abs(nearL[1])<1e-5f);
 for(unsigned e=0;e<2;++e){auto a=project(n[e],100,75,-250),c=project(p[e],1,1,0);for(unsigned i=0;i<2;++i)assert(std::abs(a[i]-c[i])<1e-5f);}
 auto before=project(n[0],0,0,-100);for(auto& eye:v)eye.pose.position.x+=.10f;assert(BuildNative(v,anchor,100,n));auto after=project(n[0],0,0,-100);assert(after[0]<before[0]-.05f);
 for(auto& eye:v)eye.pose.orientation={0,std::sin(.15f),0,std::cos(.15f)};assert(BuildNative(v,anchor,100,n));assert(std::abs(project(n[0],0,0,-100)[0]-after[0])>.1f);
 v[0].fov.angleRight=v[0].fov.angleLeft;assert(!BuildNative(v,anchor,100,n));
 std::cout<<"Quest projection PASS: IPD/depth disparity, independent-eye HUD alignment, 10cm positional parallax, head rotation, invalid FOV rejection\n";
}
