#include "RMGXRGameCameraPolicy.h"
#include <cassert>
#include <iostream>
u8*HEADER=nullptr;
using M=rmgxr::camera::Matrix;
int main(){
 const M captured{-2.37869263f,0,0,0,0,3.17158508f,0,0,0,0,-1.0027771f,-1,0,0,-20.0278168f,0};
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
