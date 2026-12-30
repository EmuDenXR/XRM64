#include "RMGXRGameCameraPolicy.h"
#include <cassert>
#include <iostream>
u8*HEADER=nullptr;
using M=rmgxr::camera::Matrix;
void checkStereoCamera(const M& captured){
 using namespace rmgxr;
 _putenv_s("RMG_XR_DIRECT_EYES","1");
 _putenv_s("RMG_XR_NATIVE_CAMERA","1");
 stereo_draw::Task task("Generic world");
 assert(stereo_draw::state.active);
 M lens{},expected{};
 for(float x:{0.f,.125f,-.125f,0.f}){
  M p=captured;p[8]=x;
  assert(camera_policy::Perspective(p.data(),expected));
  for(int i=0;i<2;++i){
   assert(camera_policy::Inverse(p.data(),lens));
   assert(!std::memcmp(lens.data(),expected.data(),sizeof(M)));
  }
 }
 M invalid=captured;invalid[5]=0;
 for(int i=0;i<2;++i)assert(!camera_policy::Inverse(invalid.data(),expected));
 camera_policy::WorldPairCache cache;
 std::array<M,2> eyes{captured,captured},out{};
 eyes[0][12]=-.032f;eyes[1][12]=.032f;
 M offset{};offset[0]=offset[5]=offset[10]=offset[15]=1.f;
 auto check=[&](bool hit){
  assert(cache.Apply(eyes,offset,lens,out)==hit);
  for(int i=0;i<2;++i){
   M exact=camera::Multiply(camera::Multiply(eyes[i],offset),lens);
   assert(!std::memcmp(out[i].data(),exact.data(),sizeof(M)));
  }
 };
 check(false);
 for(int i=0;i<1000;++i)check(true);
 for(int i:{0,1}){eyes[i][8]+=.03125f;check(false);check(true);}
 offset[13]=.25f;check(false);check(true);
 lens[0]*=1.25f;check(false);check(true);
 offset[2]=-0.f;check(false);check(true);
 const int mode=std::fegetround();
 assert(std::fesetround(mode==FE_DOWNWARD?FE_UPWARD:FE_DOWNWARD)==0);
 check(false);check(true);
 assert(std::fesetround(mode)==0);
 check(false);
}
int main(){
 const M captured{-2.37869263f,0,0,0,0,3.17158508f,0,0,0,0,-1.0027771f,-1,0,0,-20.0278168f,0};
 checkStereoCamera(captured);
 unsigned checks=0;
 for(int sx:{-1,1})for(int sy:{-1,1})for(bool offaxis:{false,true}){
  auto p=captured;p[0]=sx*2.37869263f;p[5]=sy*3.17158508f;if(offaxis){p[8]=.12f;p[9]=-.08f;}
  M actual,exact;assert(rmgxr::camera_policy::Inverse(p.data(),actual));assert(rmgxr::camera::InversePerspective(p.data(),exact));
  const auto product=rmgxr::camera::Multiply(actual,p);
  for(unsigned i=0;i<16;++i){const float expected=i==0?float(sx):i==5?float(sy):i==10||i==15?1.f:0.f;assert(std::abs(product[i]-expected)<.00001f);}
  const auto identity=rmgxr::camera::Multiply(exact,p);for(unsigned i=0;i<16;++i)assert(std::abs(identity[i]-(i%5==0?1.f:0.f))<.00001f);++checks;
 }
 // Noncanonical camera-bearing matrices retain the established exact inverse.
 auto baked=captured;baked[12]=3;M a,b;assert(rmgxr::camera_policy::Inverse(baked.data(),a)&&rmgxr::camera::InversePerspective(baked.data(),b));assert(a==b);
 auto invalid=captured;invalid[0]=0;assert(!rmgxr::camera_policy::Inverse(invalid.data(),a));
 std::cout<<checks<<" source lens parity cases PASS: captured reflected X, reflected Y/both, offaxis centres, exact mathematical inverse unchanged, baked camera untouched\n";
}
