#include "RMGXRGameCameraZoom.h"
#include <cassert>
#include <iostream>
#include "fixtures/sniper_zoom_transition_1.23N.hpp"
int main(){using namespace rmgxr;const camera::Matrix captured[]={
{1.87208331f,0.0214086846f,-0.0555296056f,-0.0549785346f,0.0f,2.52935481f,0.0164831541f,0.0163195767f,-0.320955068f,0.125051439f,-0.323899269f,-0.32068491f,-2119.93384f,-9.17860603f,-585.285156f,-576.235107f},
{5.74653482f,0.0657157376f,-0.168929592f,-0.168762207f,0.0f,7.76406479f,0.0501442887f,0.0500946045f,-0.985201597f,0.38385582f,-0.985351324f,-0.984375f,-6507.33545f,-28.1744938f,-1780.57178f,-1768.81238f},
{1.78460014f,-0.0708390251f,-0.168067768f,-0.166397095f,0.0f,2.37750936f,-0.17538847f,-0.17364502f,-0.305956721f,-0.413172394f,-0.980387628f,-0.97064209f,-2017.80469f,-966.875977f,-1698.22424f,-1671.3927f}};
 camera::Matrix eye{};eye[0]=1.2f;eye[5]=1.4f;eye[10]=-1;eye[11]=-1;eye[12]=.032f;eye[14]=-.1f;
 const auto optical=camera_zoom::View(eye,3.22f);assert(optical[12]==eye[12]&&optical[14]==eye[14]&&optical[11]==eye[11]);assert(std::abs(optical[0]-eye[0]*3.22f)<1e-6);
 unsigned zoomed=0,normal=0;
 for(const auto&p:captured){camera::Matrix before;assert(camera::InverseCameraProjection(p.data(),before,true));auto after=before;float zoom=0;const bool yes=camera_zoom::OpticalScale(p.data(),320,240,zoom);
  assert(camera_zoom::Apply(p.data(),320,240,after)==yes);
  if(yes){++zoomed;assert(zoom>3.20f&&zoom<3.24f);for(unsigned i=0;i<16;++i){const auto axis=i%4;const float expected=before[i]*(axis<2?zoom:1);assert(std::abs(after[i]-expected)<1e-5f*std::max(1.f,std::abs(expected)));}}
  else{++normal;assert(before==after);}
 }
 assert(zoomed==2&&normal==1);
 camera::Matrix p{};p[0]=1.81066017f;p[5]=2.41421356f;p[10]=-1.01f;p[11]=-1;p[14]=-20;
 float zoom;assert(!camera_zoom::OpticalScale(p.data(),320,240,zoom));
 for(float factor:{1.1f,1.5f,2.f,3.22f,5.f,8.f}){auto q=p;q[0]*=factor;q[5]*=factor;assert(camera_zoom::OpticalScale(q.data(),320,240,zoom)&&std::abs(zoom-factor)<1e-5);}
 auto bad=p;bad[0]*=4;assert(!camera_zoom::OpticalScale(bad.data(),320,240,zoom));
 bad=p;bad[15]=1;bad[11]=0;assert(!camera_zoom::OpticalScale(bad.data(),320,240,zoom));
 bad=p;bad[5]=NAN;assert(!camera_zoom::OpticalScale(bad.data(),320,240,zoom));
 assert(!camera_zoom::OpticalScale(p.data(),0,240,zoom));
 unsigned previouslyRejected=0,accepted=0;
 for(const auto&q:sniperZoomTransitionCases){camera::Matrix lens;assert(camera::InverseCameraProjection(q.data(),lens,true));
  if(std::abs(lens[12])>1e-5f||std::abs(lens[13])>1e-5f)++previouslyRejected;
  assert(camera_zoom::OpticalScale(q.data(),320,240,zoom)&&zoom>3.1f&&zoom<3.8f);++accepted;
  for(float unitScale:{.125f,.326f,1.f,3.f}){auto scaled=q;for(auto&v:scaled)v*=unitScale;float other=0;assert(camera_zoom::OpticalScale(scaled.data(),320,240,other)&&std::abs(other-zoom)<.001f);}
 }
 assert(previouslyRejected>0&&accepted==sizeof(sniperZoomTransitionCases)/sizeof(sniperZoomTransitionCases[0]));
 auto offset=p;offset[0]*=3.22f;offset[5]*=3.22f;offset[8]=.001f;assert(camera_zoom::OpticalScale(offset.data(),320,240,zoom));
 offset[8]=.01f;assert(!camera_zoom::OpticalScale(offset.data(),320,240,zoom));
 std::cout<<"Zoom transition regression PASS: "<<accepted<<" captured matrices, old gate rejects "<<previouslyRejected<<", new gate accepts all; four homogeneous scales each, quarter-pixel source-centre tolerance and meaningful off-axis rejection.\n";
 std::cout<<"Game camera zoom PASS: exact captured normal/scoped and homogeneous-unit variants; 3.22x XY magnification with unchanged Z/W, normal unchanged, smooth source lens changes and invalid/asymmetric/orthographic rejection.\n";
}
