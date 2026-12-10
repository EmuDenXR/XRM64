#include "RMGXRTelephotoFit.h"
#include <cassert>
#include <iostream>
#include <limits>
using M=rmgxr::camera::Matrix;
static std::array<float,4> mul(const M&m,const std::array<float,4>&v){std::array<float,4>o{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)o[r]+=m[c*4+r]*v[c];return o;}
int main(){
 _putenv_s("RMG_XR_EXPERIMENTAL_TELEPHOTO_FOCUS","9130.697265");
 const M p{28.6413422f,0,0,0,0,38.1884613f,0,0,0,0,-4.13844299f,-1,0,0,-32253.6113f,0};M inv;assert(rmgxr::camera::InversePerspective(p.data(),inv));rmgxr::telephoto::Plan fit;
 constexpr float focus=9130.697265f;assert(rmgxr::telephoto::Make(inv,focus,fit));assert(fit.shift>8800&&fit.shift<8900);

 {
  rmgxr::telephoto::SurfaceTracker measured;
  rmgxr::inspector::ViewPlaneEvidence floor;floor.valid=true;floor.normal={0,.705548138,.708661997};floor.distance=6574.18659;floor.span=20;
  const auto observe=[&]{for(unsigned i=0;i<12;++i){floor.center={double(i)*40,-120,-9150};measured.Observe(inv,floor);}};
  M before,after;observe();measured.EndFrame(true);assert(!measured.Get(inv,fit,before));
  for(unsigned i=0;i<20;++i)measured.EndFrame(false);assert(!measured.Get(inv,fit,before)); // presentation-only callbacks cannot warm a surface
  observe();measured.EndFrame(true);assert(measured.Get(inv,fit,before));
  for(unsigned i=0;i<120;++i){measured.EndFrame(false);assert(measured.Get(inv,fit,after)&&after==before);}
  for(unsigned i=0;i<3;++i){measured.EndFrame(true);assert(measured.Get(inv,fit,after));}
  measured.EndFrame(true);assert(!measured.Get(inv,fit,after)); // actual new source frames still expire stale evidence
  std::cout<<"Source-frame surface aging PASS: 120 empty publishes preserve exact plane; empty callbacks cannot warm up; four actual source frames without geometry still invalidate (previous empty-as-source behavior reproduced)\n";
 }
 M eye{};eye[0]=.01f;eye[5]=.013333333f;eye[10]=-.010002f;eye[11]=-.01f;eye[14]=-.10001f;
 unsigned cases=0;
 for(float x:{-1.f,-.6f,0.f,.6f,1.f})for(float y:{-1.f,0.f,1.f})for(float head:{-.2f,-.032f,0.f,.032f,.2f}){
  auto e=eye;e[12]=-head;
  const auto raster=mul(rmgxr::telephoto::Background(e,fit),{x,y,0,1});
  const auto gameView=mul(fit.plane,{x,y,0,1});
  const auto native=mul(rmgxr::camera::Multiply(rmgxr::telephoto::ShiftView(e,fit),inv),mul(p,gameView));
  for(unsigned i=0;i<3;++i)assert(std::abs(raster[i]/raster[3]-native[i]/native[3])<.00002f);
  const float distance=(focus-fit.shift)/100;
  assert(std::abs(raster[0]/raster[3]-(gameView[0]/100-head)/distance)<.00002f);++cases;
 }
 rmgxr::inspector::ViewPlaneEvidence floor;floor.valid=true;floor.normal={0,.705548138,.708661997};floor.distance=6574.18659;floor.span=20;
 M surface;assert(rmgxr::telephoto::Surface(inv,fit,floor,surface));
 unsigned surfaceCases=0;bool oldMismatch=false;
 for(float u:{-.9f,-.4f,0.f,.4f,.9f})for(float v:{-.9f,0.f,.9f})for(float head:{-.2f,0.f,.2f}){
  const double ray[3]={u/28.6413422,v/38.1884613,-1};double den=0;for(unsigned k=0;k<3;++k)den+=floor.normal[k]*ray[k];const double distance=-floor.distance/den;
  const std::array<float,4>point{float(distance*ray[0]),float(distance*ray[1]),float(distance*ray[2]),1};
  auto e=eye;e[12]=-head;auto surfaceFit=fit;surfaceFit.plane=surface;
  const auto image=mul(rmgxr::telephoto::Background(e,surfaceFit),{u,v,0,1});
  const auto actor=mul(rmgxr::telephoto::ShiftView(e,fit),point),old=mul(rmgxr::telephoto::Background(e,fit),{u,v,0,1});
  for(unsigned k=0;k<3;++k)assert(std::abs(image[k]/image[3]-actor[k]/actor[3])<.00003f);
  oldMismatch|=std::abs(old[0]/old[3]-actor[0]/actor[3])>.02f;++surfaceCases;
 }
 assert(oldMismatch);rmgxr::telephoto::SurfaceTracker tracker;
 const auto feed=[&](bool spread){for(unsigned i=0;i<12;++i){auto plane=floor;plane.center={spread?double(i)*40:0.,-120,-9150};tracker.Observe(inv,plane);}};
 assert(!tracker.Get(inv,fit,surface));feed(true);tracker.EndFrame();assert(!tracker.Get(inv,fit,surface));feed(true);tracker.EndFrame();assert(tracker.Get(inv,fit,surface));
 auto changed=inv;changed[0]*=1.01f;assert(!tracker.Get(changed,fit,surface));for(unsigned i=0;i<3;++i){tracker.EndFrame();assert(tracker.Get(inv,fit,surface));}tracker.EndFrame();assert(!tracker.Get(inv,fit,surface));
 tracker.Reset();feed(false);tracker.EndFrame();feed(false);tracker.EndFrame();assert(!tracker.Get(inv,fit,surface));
 auto invalid=floor;invalid.normal={1,0,0};assert(!rmgxr::telephoto::Surface(inv,fit,invalid,surface));
 std::cout<<surfaceCases<<" sloped-surface alignment cases PASS: old focus-plane mismatch reproduced, actor XYZ unchanged, repeated/spread/warmup/lens/reset guards\n";
 const float scale[3]={576,432,.499023438f},translate[3]={-213.25f,-126,.499023438f};M viewport;
 assert(rmgxr::telephoto::ViewportInverse(scale,translate,320,240,viewport));const auto screenLens=rmgxr::camera::Multiply(inv,viewport);
 rmgxr::telephoto::Plan framed;assert(rmgxr::telephoto::Make(screenLens,focus,framed));assert(framed.shift>9000&&framed.shiftX< -200&&framed.shiftY>130);
 assert(rmgxr::telephoto::Surface(screenLens,framed,floor,surface));framed.plane=surface;
 unsigned framedCases=0;bool previousViewportMismatch=false;
 for(float rasterX:{-.9f,-.4f,0.f,.4f,.9f})for(float rasterY:{-.9f,0.f,.9f})for(float head:{-.2f,0.f,.2f}){
  const auto uv=mul(viewport,{rasterX,rasterY,0,1});const double ray[3]={uv[0]/28.6413422,uv[1]/38.1884613,-1};double den=0;for(unsigned k=0;k<3;++k)den+=floor.normal[k]*ray[k];const double distance=-floor.distance/den;
  const std::array<float,4>point{float(distance*ray[0]),float(distance*ray[1]),float(distance*ray[2]),1};auto e=eye;e[12]=-head;
  const auto image=mul(rmgxr::telephoto::Background(e,framed),{rasterX,rasterY,0,1}),actor=mul(rmgxr::telephoto::ShiftView(e,framed),point);
  const auto old=mul(rmgxr::telephoto::Background(e,fit),{rasterX,rasterY,0,1});
  for(unsigned k=0;k<3;++k)assert(std::abs(image[k]/image[3]-actor[k]/actor[3])<.0001f);
  previousViewportMismatch|=std::abs(old[0]/old[3]-actor[0]/actor[3])>.1f;++framedCases;
 }
 assert(previousViewportMismatch);rmgxr::telephoto::FramingCache cache;M cached;assert(!cache.Get(inv,cached));cache.Observe(inv,screenLens);assert(cache.Get(inv,cached)&&cached==screenLens);assert(!cache.Get(changed,cached));cache.Reset();assert(!cache.Get(inv,cached));
 const float invalidScale[]={0,432,0};assert(!rmgxr::telephoto::ViewportInverse(invalidScale,translate,320,240,viewport));
 std::cout<<framedCases<<" captured shifted/3.6x viewport co-registration cases PASS; previous viewport mismatch reproduced; framing centre/cache/invalid guards\n";
 auto normal=p;normal[0]=1;normal[5]=1.3333f;assert(rmgxr::camera::InversePerspective(normal.data(),inv));assert(!rmgxr::telephoto::Make(inv,focus,fit));
 assert(rmgxr::camera::InversePerspective(p.data(),inv));assert(!rmgxr::telephoto::Make(inv,0,fit));assert(!rmgxr::telephoto::Make(inv,NAN,fit));assert(!rmgxr::telephoto::Make(inv,10,fit));assert(!rmgxr::telephoto::Make(inv,20000,fit));
 auto overflow=inv;overflow[12]=std::numeric_limits<float>::max();assert(!rmgxr::telephoto::Make(overflow,focus,fit));
 inv[0]=-inv[0];assert(!rmgxr::telephoto::Make(inv,focus,fit));inv[0]=-inv[0];inv[1]=.01f;assert(!rmgxr::telephoto::Make(inv,focus,fit));
 std::cout<<cases<<" telephoto co-registration cases PASS: captured lens/focus, shared rigid Z translation, preserved XYZ differences, finite plane/head/IPD, normal/reflected/sheared/outside-focus/off guards\n";
}
