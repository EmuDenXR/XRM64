#include "RMGXRWorldLensScale.h"
#include "RMGXRCameraProjectionFactor.h"
#include <cassert>
#include <iostream>
using namespace rmgxr::camera;
int main(){
Matrix actor{0.14793396f,-0.0561218262f,-0.014755249f,-0.0146636963f,0.0f,0.13961792f,-0.0471343994f,-0.0468444824f,0.0561523438f,0.147872925f,0.0388946533f,0.0386657715f,-8.3359375f,-185.038208f,536.767883f,633.180908f},world{2.36712646f,-0.898162842f,-0.236328125f,-0.234848022f,0.0f,2.23403931f,-0.754455566f,-0.749694824f,0.898513794f,2.36618042f,0.62260437f,0.618682861f,-23925.3613f,-1218.41516f,371.171967f,472.496582f},a,w,o;assert(InverseCameraProjection(actor.data(),a,true));assert(InverseCameraProjection(world.data(),w,true));assert(WorldLensScale(a,w,o));
assert(std::abs(o[14]+1)<.002f);assert(std::abs(a[14]+16)<.02f);
 auto wrong=w;wrong[0]*=1.1f;assert(!WorldLensScale(a,wrong,o));
 wrong=w;wrong[11]*=.5f;assert(!WorldLensScale(a,wrong,o));
 wrong=w;wrong[14]*=2;assert(!WorldLensScale(a,wrong,o));
 assert(!WorldLensScale(w,w,o));
 auto homogeneous=a;for(float&v:homogeneous)v*=16;assert(!WorldLensScale(homogeneous,w,o));
 auto offaxis=a;offaxis[12]+=.2f;assert(!WorldLensScale(offaxis,w,o));
 auto invalid=a;invalid[0]=NAN;assert(!WorldLensScale(invalid,w,o));
 // An intervening nonunit/background lens must not erase the world proof.
 UnitWorldLensHistory history;history.Observe(1,512,240,w);
 auto background=w;background[14]*=4;history.Observe(1,512,240,background);
 assert(!WorldLensScale(a,background,o));assert(history.Normalize(1,512,240,a,o));
 auto otherFov=w;otherFov[0]*=1.2f;history.Observe(1,512,240,otherFov);assert(history.Normalize(1,512,240,a,o));
 for(unsigned i=0;i<50;++i)history.EndFrame(false);assert(history.Normalize(1,512,240,a,o));
 for(unsigned i=0;i<8;++i)history.EndFrame(true);assert(!history.Normalize(1,512,240,a,o));
 history.Observe(1,512,240,w);assert(!history.Normalize(2,512,240,a,o));
 history.Observe(2,512,240,w);assert(!history.Normalize(2,640,480,a,o));
 history.Observe(2,640,480,w);history.Reset();assert(!history.Normalize(2,640,480,a,o));
 // Capacity is bounded: a fifth distinct view evicts the oldest proof.
 history.Reset();for(unsigned i=0;i<5;++i){auto view=w;view[0]*=1+i*.2f;history.Observe(1,512,240,view);}
 assert(!history.Normalize(1,512,240,a,o));auto newest=a;newest[0]*=1.8f;assert(history.Normalize(1,512,240,newest,o));
 // Independent synthetic cameras: object size and location must agree with
 // the same world lens across power-of-two local modelling scales.
 Matrix lens{};lens[0]=2.5f;lens[5]=3.1f;lens[10]=-1.006f;lens[11]=-1;lens[14]=-100;
 Matrix reference;assert(InversePerspective(lens.data(),reference));
 for(float scale:{1.f/64,1.f/16,.25f,.5f,2.f,16.f,64.f}){
  auto bank=lens;for(unsigned c=0;c<3;++c)for(unsigned r=0;r<4;++r)bank[c*4+r]*=scale;
  Matrix inverse,corrected;assert(InversePerspective(bank.data(),inverse));assert(WorldLensScale(inverse,reference,corrected));
  const auto recovered=Multiply(corrected,lens);for(unsigned i=0;i<16;++i)assert(std::abs(recovered[i]-(i%5==0?1.f:0.f))<1e-5f);
  auto whole=lens;for(auto&v:whole)v*=scale;assert(InversePerspective(whole.data(),inverse));assert(!WorldLensScale(inverse,reference,corrected));
 }
 std::cout<<"World lens scale PASS: captured1/16 actor and unit terrain lenses; FOV/depth/reference/global-homogeneous/offaxis/nonfinite guards\n";
}
