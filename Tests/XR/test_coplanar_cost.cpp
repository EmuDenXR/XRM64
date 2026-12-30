#include "RMGXRCoplanarLayers.h"
#include "fixtures/coplanar_reference_121y.h"
#include "fixtures/coplanar_source_depth.h"
#include "fixtures/coplanar_source_continuity.h"
#include <cassert>
#include <chrono>
#include <iostream>

namespace fresh=rmgxr::coplanar_layers;
namespace old=rmgxr::coplanar_reference_121y;
using Clock=std::chrono::steady_clock;
static auto Lens(float depth=-20.f){return std::array<float,16>{1.6f,0,0,0,0,2.1f,0,0,0,0,-1.01f,-1,0,0,depth,0};}
template<class P>static void Points(P*points,unsigned count,const std::array<float,16>&p,unsigned seed){
 for(unsigned i=0;i<count;++i){const unsigned corner=i%3;const float x=float(seed%19)*.03f+(corner==1?4.f:-4.f),y=corner==2?4.f:-4.f,z=-100.f-float((seed/19)%3);
  points[i]={p[0]*x,p[5]*y,p[10]*z+p[14],-z};}
}
int main(){
 CheckCapturedCoplanarLayers();CheckCapturedCoplanarContinuity();
 fresh::History current,indexed;old::History baseline;unsigned checks=0,positives=0;
 // Points() repeats three source vertices. Exercise both ends of the valid
 // mask and the out-of-range sentinel, then reuse those indices on new draws.
 std::array<std::uint8_t,96> ids;
 for(unsigned i=0;i<ids.size();++i)ids[i]=i%3==0?0:i%3==1?63:64;
 for(unsigned frame=1;frame<=40;++frame){
  for(unsigned draw=0;draw<1450;++draw){
   auto p=Lens(draw>=1200&&frame%2==0?-20.01f:-20.f);
   if(draw>=1300&&frame%3==0)p[14]=-19.99f;
   const unsigned count=draw%17==0?96:draw%3==0?6:3;
   fresh::Point a[96];old::Point b[96];Points(a,count,p,draw);Points(b,count,p,draw);
   if(draw%113==0)a[0].w=b[0].w=0;
   if(draw%137==0)a[1].x=b[1].x=NAN;
   if(draw==700&&frame%5==0){current.Reset();indexed.Reset();baseline.Reset();}
   const unsigned target=draw>=1400&&frame%4==0?2:1,material=draw%53;
   const bool next=current.Observe(frame,target,p.data(),material,a,count,77);
   const bool previous=baseline.Observe(frame,target,p.data(),material,b,count,77);
   assert(indexed.Observe(frame,target,p.data(),material,a,count,77,false,ids.data())==next);
   if(count==96){
    const bool decal=current.Observe(frame,target,p.data(),material+100,a,count,77,true);
    assert(indexed.Observe(frame,target,p.data(),material+100,a,count,77,true,ids.data())==decal);
   }
   assert(next==previous);++checks;positives+=next;
  }
 }
 assert(positives>0); // Exercise real closer-depth attachments, not negatives only.
 // Paired CPU microbenchmark of the repeated single-depth camera case.
 // Timings are reported, never an unstable pass/fail criterion or game FPS.
 fresh::Point a[3];old::Point b[3];const auto p=Lens();Points(a,3,p,0);Points(b,3,p,0);
 const auto start=Clock::now();
 for(unsigned frame=1;frame<=40;++frame)for(unsigned draw=0;draw<2000;++draw)assert(!current.Observe(frame,3,p.data(),draw,a,3));
 const auto middle=Clock::now();old::candidateChecks=0;
 for(unsigned frame=1;frame<=40;++frame)for(unsigned draw=0;draw<2000;++draw)assert(!baseline.Observe(frame,3,p.data(),draw,b,3));
 const auto end=Clock::now();assert(old::candidateChecks>50000000);
 std::cout<<"Coplanar cost PASS: "<<checks<<" exact differential decisions, "<<positives<<" positive layer attachments; invalid vertices, mixed depth, ring overflow, target/frame/reset and captured continuity retained. CPU microbenchmark new="<<std::chrono::duration<double,std::milli>(middle-start).count()<<"ms old="<<std::chrono::duration<double,std::milli>(end-middle).count()<<"ms; old candidate checks="<<old::candidateChecks<<" (synthetic workload, not game FPS).\n";
}
