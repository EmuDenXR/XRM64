#include "StandaloneSbsMath.hpp"
#include <cassert>
#include <iostream>
int main(){
 using namespace rmgxr::projection;std::array<XrView,2>v{};XrPosef origin{};origin.orientation.w=1;std::array<Matrix,2>m{};
 auto ndc=[](const Matrix&m,float z){return (m[8]*z+m[12])/(m[11]*z+m[15]);};
 for(float depth:{0.f,.25f,1.f,3.f,4.f,6.f})for(float convergence:{.25f,2.5f,20.f}){
  assert(rmgxr::sbs::Views(depth,convergence,v)&&BuildNative(v,origin,1,m));
  assert(std::abs(ndc(m[0],-convergence))<1e-5&&std::abs(ndc(m[1],-convergence))<1e-5);
  for(float z:{-.1f,-1.f,-10.f})if(depth==0)assert(ndc(m[0],z)==ndc(m[1],z));
  if(depth>0){assert(ndc(m[0],-convergence*.5f)>ndc(m[1],-convergence*.5f));assert(ndc(m[0],-convergence*2)<ndc(m[1],-convergence*2));}
 }
 assert(rmgxr::sbs::Views(6,2.5f,v));assert(std::abs(v[0].pose.position.x+.064f)<1e-6);
 std::cout<<"Standalone SBS math PASS: zero-depth identical eyes, off-axis convergence at selected plane, near/far disparity signs, depth0..200%, legacy depth clamped and convergence0.25..20m\n";
}
