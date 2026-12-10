#include "RMGXRMixedRasterSky.h"
#include <cassert>
#include <iostream>
#include <limits>
namespace camera=rmgxr::camera;
int main(){using namespace rmgxr::mixed_raster;
 float p[16]={.00155639648f,0,0,0,0,-.00207519531f,0,0,0,0,-.0000457763672f,0,-1,1,0,1};
 constexpr std::uint64_t mode=0x182cff0f0a4000ULL,mux=0x3a24a3ff1ffc9238ULL;
 assert(LayerMix(mux)&&CopyRgb(mode));std::array<float,4>b{};
 const auto quad=[](float bottom){return std::array<Point,6>{{{-1,bottom,.045776f,1,1,0},{.990631104f,bottom,.045776f,1,1,0},{-1,1,.045776f,1,1,0},{-1,1,.045776f,1,1,0},{.990631104f,bottom,.045776f,1,1,0},{.990631104f,1,.045776f,1,1,0}}};};
 for(float y:{-1.f,-.996337891f,-.6f,-2.34936523f,-7.9f,-100.f,-.59375f,0.f,.5f,.94f})assert(Cover(p,320,240,mode,mux,true,true,quad(y),b));
 const auto valid=quad(-.6f);assert(!Cover(p,320,240,mode,mux,false,true,valid,b));assert(!Cover(p,320,240,mode,mux,true,false,valid,b));
 assert(!Cover(p,320,240,mode|16,mux,true,true,valid,b));assert(!Cover(p,320,240,mode|1,mux,true,true,valid,b));assert(!Cover(p,320,240,mode,mux^1,true,true,valid,b));
 auto q=valid;q[2]=q[0];assert(!Cover(p,320,240,mode,mux,true,true,q,b));q=valid;q[0].modify=1;assert(!Cover(p,320,240,mode,mux,true,true,q,b));q=valid;q[0].a=.5;assert(!Cover(p,320,240,mode,mux,true,true,q,b));
 q=valid;q[0].w=-1;assert(!Cover(p,320,240,mode,mux,true,true,q,b));q=valid;q[0].x=std::numeric_limits<float>::quiet_NaN();assert(!Cover(p,320,240,mode,mux,true,true,q,b));
 p[0]*=4;p[5]*=4;assert(!Cover(p,320,240,mode,mux,true,true,valid,b));
 // A source window spans1.6 material periods. Snapshot tiling has a jump;
 // the material-aligned live capture ends at the same ST phase it started.
 {
  const auto make=[&](float pan){auto q=quad(-.6f);for(auto&v:q){v.s=(v.x+1)*80+pan;v.t=(v.y+.6f)*32;}return q;};
  for(float pan:{-125.f,0.f,17.5f,300.f})for(bool mirror:{false,true}){
   auto v=make(pan);if(mirror)for(auto&q:v)q.s=(q.x+1)*160+pan;
   std::array<float,4>d{-1,.990631104f,-.6f,1};float phase=0;
   assert(MaterialPeriodWindow(v,6,false,mirror,1,1,0,0,true,d,phase));
   const float slope=mirror?160:80,period=mirror?128:64;assert(std::abs((d[1]-d[0])*slope-period*2)<.001f);
   const float first=pan,last=pan+(d[1]-d[0])*slope;assert(std::abs(std::sin(first*6.28318530718f/period)-std::sin(last*6.28318530718f/period))<.0001f);
   assert(std::abs(d[0]+(.5f+phase)*(d[1]-d[0]))<.00001f);
  }
  {auto v=quad(-2.34936523f);for(auto&q:v){q.s=(q.x+1)*40.062671f-116;q.t=q.y*32;}std::array<float,4>d{-1,.990631104f,-2.34936523f,1};float phase=0;
   assert(MaterialPeriodWindow(v,5,false,false,.5f,.5f,0,0,false,d,phase,true));assert(d[1]>.990631104f);auto live=LiveQuad(v,d[1]);assert(std::abs((live[1].uv[0]-live[0].uv[0])*.25f-32)<.0001f);assert(std::abs(d[0]+(.5f+phase)*(d[1]-d[0]))<.00001f);
  }
  for(float bottom:{-.2f,-.425f,-2.35f})for(float slope:{-10.f,25.f,100.f}){
   auto v=quad(bottom);for(auto&q:v){q.s=q.x*32;q.t=q.y*slope+17;}
   std::array<float,4>d{-1,1,bottom,1};assert(VerticalMaterialWindow(v,.5f,0,false,0,32,d));auto live=LiveQuad(v,1,&d);float lo=1e9f,hi=-1e9f;for(auto&q:live){lo=std::min(lo,q.uv[1]*.25f);hi=std::max(hi,q.uv[1]*.25f);}assert(std::abs(lo)<.0001f&&std::abs(hi-32)<.0001f);
  }
  auto v=make(0);std::array<float,4>d{-1,.990631104f,-.6f,1};const auto original=d;float phase=0;
  assert(!MaterialPeriodWindow(v,6,true,false,1,1,0,0,true,d,phase)&&d==original);
  assert(!MaterialPeriodWindow(v,0,false,false,1,1,0,0,true,d,phase));
  assert(!MaterialPeriodWindow(v,8,false,false,1,1,0,0,true,d,phase)&&d==original);
  v[1].t+=1;assert(!MaterialPeriodWindow(v,6,false,false,1,1,0,0,true,d,phase));
  std::cout<<"Sky material period PASS: wrapped/mirrored original samplers, pan invariance, exact phase joins, optic-axis anchor; clamped/sub-period/shear guards\n";
 }
 {
  camera::Matrix lens{1.81065369f,0,0,0,0,2.41419983f,0,0,0,0,-1.0019989f,-1,0,0,-20.0200195f,0},inverse{},identity{};assert(camera::InversePerspective(lens.data(),inverse));identity[0]=identity[5]=identity[10]=identity[15]=1;
  const camera::Matrix root{-.707092285f,.0586090088f,.704666138f,0,0,.996551514f,-.082901001f,0,-.707092285f,-.0586090088f,-.704666138f,0,6549.22266f,-498.938324f,-4135.52197f,1};
  const camera::Matrix folded{-1.28029931f,.141493857f,-.706074715f,-.704666138f,0,2.40587449f,.0830667093f,.082901001f,-1.28029931f,-.141493857f,.706074715f,.704666138f,11858.374f,-1204.53674f,3632.75635f,3645.4895f};
  camera::Matrix a,b;assert(SceneBasis(inverse,lens,root,a)&&SceneBasis(inverse,folded,identity,b));for(unsigned c=0;c<3;++c)for(unsigned r=0;r<3;++r)assert(std::abs(a[c*4+r]-b[c*4+r])<.0001f);
  auto scaled=root;scaled[0]*=.5f;assert(!SceneBasis(inverse,lens,scaled,a));scaled=root;scaled[15]=0;assert(!SceneBasis(inverse,lens,scaled,a));
  std::cout<<"Captured camera basis PASS: same real camera in projection/root-modelview yields matching rigid orientation; local scale/projective root declined\n";
 }
 std::cout<<"Mixed raster sky PASS: captured copy/blend equations, variable source height without threshold switching; ordinary UI/material/feedback/depth/alpha/corner/modified/W/finite guards\n";
}
