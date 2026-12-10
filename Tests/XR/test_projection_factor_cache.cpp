#include "RMGXRCameraProjectionFactor.h"
#include <cassert>
#include <chrono>
#include <cstring>
#include <iostream>
#include <random>
#include <thread>
using namespace rmgxr::camera;
int main(){
 const Matrix captured{0,.17249535f,.39483887f,.392547727f,0,-.881682515f,.0772476122f,.0767993629f,-.673787355f,0,0,0,13632.7393f,2669.88379f,6208.81445f,6198.31152f};
 ProjectionFactorCache memo;unsigned solves=0,checks=0,successes=0;
 auto solve=[&](const float*p,Matrix&out,bool reflection){++solves;return InverseCameraProjectionUncached(p,out,reflection);};
 auto check=[&](const Matrix&p,bool reflection){Matrix slow,fast;slow.fill(123.25f);fast=slow;const bool a=InverseCameraProjectionUncached(p.data(),slow,reflection),b=memo.Get(p.data(),fast,reflection,solve);assert(a==b&&std::memcmp(slow.data(),fast.data(),sizeof(slow))==0);++checks;successes+=a;};
 check(captured,true);assert(successes);const unsigned before=solves;for(unsigned i=0;i<10000;++i)check(captured,true);assert(solves==before);
 check(captured,false);assert(solves==before+1); // Permission is a separate key, including rejected reflections.
 std::mt19937 random(12202);std::uniform_real_distribution<float>unit(0,1);
 for(unsigned i=0;i<10000;++i){Matrix p{};p[0]=.5f+3*unit(random);p[5]=.5f+3*unit(random);p[10]=-1.001f-.1f*unit(random);p[11]=-1;p[14]=-.1f-50*unit(random);p[8]=unit(random)*.2f;p[9]=unit(random)*.2f;Matrix rotation{};const float yaw=unit(random)*6,pitch=unit(random)*2-1;rotation[0]=rotation[10]=std::cos(yaw);rotation[2]=-std::sin(yaw);rotation[8]=std::sin(yaw);rotation[5]=rotation[15]=1;rotation[12]=(unit(random)-.5f)*5000;rotation[13]=pitch*500;rotation[14]=(unit(random)-.5f)*5000;
  const Matrix source=Multiply(p,rotation);check(source,true);check(source,true);check(source,false);if(i%5==0){auto bad=source;bad[i%16]=NAN;check(bad,true);check(bad,true);}if(i%7==0){auto bad=source;bad[0]=0;bad[4]=0;bad[8]=0;check(bad,false);} 
 }
 // A miss and then a hit both preserve in-place input/output behaviour.
 Matrix alias=captured,expected{};assert(InverseCameraProjectionUncached(alias.data(),expected,true));ProjectionFactorCache aliasCache;assert(aliasCache.Get(alias.data(),alias,true,solve));assert(std::memcmp(alias.data(),expected.data(),sizeof(alias))==0);alias=captured;const auto count=solves;assert(aliasCache.Get(alias.data(),alias,true,solve)&&solves==count);assert(alias==expected);
 Matrix a=captured,b=captured;a[0]=0.f;b[0]=-0.f;ProjectionFactorCache zeroCache;Matrix out;const auto countZero=solves;assert(zeroCache.Get(a.data(),out,true,solve));assert(zeroCache.Get(b.data(),out,true,solve));assert(solves==countZero+2);
 const int originalRound=std::fegetround();
 for(int mode:{FE_UPWARD,FE_DOWNWARD,FE_TOWARDZERO,FE_TONEAREST}){assert(std::fesetround(mode)==0);check(captured,true);check(captured,true);}
 assert(std::fesetround(originalRound)==0);
#if defined(__SSE__)
 const auto originalControl=_mm_getcsr();
 for(unsigned bits:{0U,0x8040U}){_mm_setcsr((originalControl&~0x8040U)|bits);check(captured,true);check(captured,true);}
 _mm_setcsr(originalControl);
#endif
 const auto worker=[&]{for(unsigned i=0;i<2000;++i){Matrix slow,fast;assert(InverseCameraProjectionUncached(captured.data(),slow,true));assert(InverseCameraProjection(captured.data(),fast,true));assert(std::memcmp(slow.data(),fast.data(),sizeof(slow))==0);}};std::thread first(worker),second(worker);first.join();second.join();
 using Clock=std::chrono::steady_clock;Matrix result{};ProjectionFactorCache benchmark;unsigned called=0;auto timed=[&](const float*p,Matrix&r,bool flag){++called;return InverseCameraProjectionUncached(p,r,flag);};volatile float input[16];for(unsigned k=0;k<16;++k)input[k]=captured[k];
 auto runtime=[&]{Matrix value;for(unsigned k=0;k<16;++k)value[k]=input[k];return value;};double checksumA=0,checksumB=0;
 const auto start=Clock::now();for(unsigned i=0;i<500000;++i){const auto value=runtime();assert(benchmark.Get(value.data(),result,true,timed));checksumA+=result[0]+result[5]+result[11]+result[15];}const auto middle=Clock::now();for(unsigned i=0;i<500000;++i){const auto value=runtime();assert(InverseCameraProjectionUncached(value.data(),result,true));checksumB+=result[0]+result[5]+result[11]+result[15];}const auto end=Clock::now();assert(called==1&&checksumA==checksumB);
 std::cout<<"Projection factor cache PASS: "<<checks<<" bit-exact success/failure/output comparisons; reflection, eviction pressure, aliasing, signed zero, invalid matrices and thread isolation. Repeated 500000 requests solve once. Synthetic CPU cached="<<std::chrono::duration<double,std::milli>(middle-start).count()<<"ms raw="<<std::chrono::duration<double,std::milli>(end-middle).count()<<"ms; not game FPS.\n";
}
