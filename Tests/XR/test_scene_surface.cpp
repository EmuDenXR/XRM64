#include "RMGXRTelephotoFit.h"
#include <cassert>
#include <iostream>
using M=rmgxr::camera::Matrix;
static std::array<float,4> mul(const M&m,const std::array<float,4>&v){std::array<float,4>o{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)o[r]+=m[c*4+r]*v[c];return o;}
int main(){
 _putenv_s("RMG_XR_EXPERIMENTAL_TELEPHOTO_FOCUS","9130.697265");
 const M lenses[]={
 {2.06060791f,0,0,0,0,2.74746704f,0,0,0,0,-1.02018738f,-1,0,0,-161.616165f,0},
 {8.57254028f,0,0,0,0,11.4300537f,0,0,0,0,-1.22221375f,-1,0,0,-1111.11108f,0}};
 unsigned cases=0;
 for(auto&p:lenses){M inverse;assert(rmgxr::camera::InversePerspective(p.data(),inverse));
  rmgxr::telephoto::Plan old;assert(!rmgxr::telephoto::Make(inverse,rmgxr::telephoto::RuntimeFocus(),old));assert(rmgxr::telephoto::PerspectiveSurfaceLens(inverse));
  for(double angle:{0.,.4,.8}){
   rmgxr::telephoto::SurfaceTracker tracker;rmgxr::inspector::ViewPlaneEvidence e;e.valid=true;e.normal={0,std::sin(angle),std::cos(angle)};e.distance=1200;e.span=20;
   auto observe=[&]{for(unsigned i=0;i<12;++i){e.center={double(i)*100,0,-1600};tracker.Observe(inverse,e);}};
   _putenv_s("RMG_XR_EXPERIMENTAL_SCENE_SURFACE","");observe();tracker.EndFrame();rmgxr::telephoto::Plan fit;fit.focus=1;M plane;assert(!tracker.Get(inverse,fit,plane));
   _putenv_s("RMG_XR_EXPERIMENTAL_SCENE_SURFACE","1");observe();tracker.EndFrame();assert(!tracker.Get(inverse,fit,plane));observe();tracker.EndFrame();assert(tracker.Get(inverse,fit,plane));
   fit.plane=plane;assert(fit.shift==0&&fit.shiftX==0&&fit.shiftY==0);
   for(float x:{-.8f,0.f,.8f})for(float y:{-.8f,0.f,.8f})for(float head:{-3.2f,0.f,3.2f}){
    const double ray[]={inverse[0]*x+inverse[12],inverse[5]*y+inverse[13],-1};double den=0;for(unsigned i=0;i<3;++i)den+=e.normal[i]*ray[i];double t=-e.distance/den;
    std::array<float,4> actor{float(ray[0]*t),float(ray[1]*t),float(-t),1};M eye=p;for(unsigned r=0;r<4;++r)eye[12+r]-=head*eye[r];
    auto image=mul(rmgxr::telephoto::Background(eye,fit),{x,y,0,1});auto world=mul(eye,actor);
    for(unsigned k=0;k<3;++k)assert(std::abs(image[k]/image[3]-world[k]/world[3])<.00003f);++cases;
   }
   M wrong=inverse;wrong[0]*=1.1f;assert(!tracker.Get(wrong,fit,plane));
  }
 }
 {
  M inverse;assert(rmgxr::camera::InversePerspective(lenses[1].data(),inverse));
  struct Vertex{float w;unsigned modify=0;};Vertex vertices[]={{1790},{1800},{1810},{1820}};
  struct Params{Vertex*vertices;unsigned verticesCount=4;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403;}sample{vertices};
  assert(rmgxr::telephoto::FocusSample(sample)==1810);
  rmgxr::telephoto::sceneFocus.Reset();rmgxr::telephoto::Plan plan;
  assert(!rmgxr::telephoto::CameraPlan(inverse,inverse,plan));
  for(unsigned frame=0;frame<2;++frame){for(unsigned i=0;i<12;++i)rmgxr::telephoto::sceneFocus.Observe(inverse,1800);rmgxr::telephoto::sceneFocus.EndFrame();}
  assert(rmgxr::telephoto::CameraPlan(inverse,inverse,plan));assert(plan.focus==1800&&plan.shift>1500&&plan.shift<1800);
  const auto original=plan;
  for(unsigned i=0;i<120;++i)rmgxr::telephoto::sceneFocus.EndFrame(false);
  assert(rmgxr::telephoto::CameraPlan(inverse,inverse,plan)&&plan.shift==original.shift);
  for(unsigned i=0;i<12;++i)rmgxr::telephoto::sceneFocus.Observe(inverse,1805);rmgxr::telephoto::sceneFocus.EndFrame();
  assert(rmgxr::telephoto::CameraPlan(inverse,inverse,plan)&&plan.focus==1800); // animation noise cannot vibrate camera
  vertices[0].modify=1;assert(rmgxr::telephoto::FocusSample(sample)==0);vertices[0].modify=0;
  vertices[1].w=-1;assert(rmgxr::telephoto::FocusSample(sample)==0);vertices[1].w=1800;
  _putenv_s("RMG_XR_EXPERIMENTAL_SCENE_SURFACE","");assert(!rmgxr::telephoto::CameraPlan(inverse,inverse,plan));
  _putenv_s("RMG_XR_EXPERIMENTAL_SCENE_SURFACE","1");
  for(unsigned i=0;i<4;++i)rmgxr::telephoto::sceneFocus.EndFrame();assert(!rmgxr::telephoto::CameraPlan(inverse,inverse,plan));
  std::cout<<"Narrow-scene focus PASS: old9130 beyond captured mini-game far plane rejected; shared focus from sampled vertices restores finite source-camera staging; no per-object shift; empty/noise/off/stale guards\n";
 }
 M invalid{};assert(!rmgxr::telephoto::PerspectiveSurfaceLens(invalid));invalid[0]=invalid[5]=1;invalid[14]=-1;invalid[11]=1;assert(!rmgxr::telephoto::PerspectiveSurfaceLens(invalid));
 std::cout<<cases<<" measured scene-surface co-registration cases PASS: captured star/intro lenses, level/sloped surfaces, head/IPD positions, zero world shift, old telephoto rejection reproduced, off/unready/lens-mismatch guards\n";
}
