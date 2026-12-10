#include "RMGXRProjectiveSky.h"
#include "RMGXRNativeSkyMath.h"
#include <cassert>
#include <iostream>
using namespace rmgxr::projective_sky;
int main(){
 const V3 q{.002,.27,.02},s{-.1,16.7,-9},t{-6.5,20.3,-1.7};
 const double xy[6][2]={{-1,1},{1,1},{-1,.1},{-1,.1},{1,1},{1,.1}};
 Sample v[6];for(unsigned i=0;i<6;++i){V3 h{xy[i][0],xy[i][1],1};const double w=1/Dot(q,h);v[i]={h[0],h[1],w,Dot(s,h)*w,Dot(t,h)*w,{float(.05+2*Dot(q,h)),float(.2+Dot(q,h)),.5f}};}
 Plane p;assert(Recover(v,6,p));for(unsigned c=0;c<3;++c){assert(std::abs(p.q[c]-q[c])<1e-9);assert(std::abs(p.s[c]-s[c])<1e-9);assert(std::abs(p.t[c]-t[c])<1e-9);}
 auto bad=v[5];v[5].s+=3;assert(!Recover(v,6,p));v[5]=bad;assert(Recover(v,6,p));
 Tracker tracker;Plane plane;assert(!tracker.Observe(42,v,3,false,plane));assert(tracker.Observe(42,v+3,3,true,plane));assert(!tracker.Observe(42,v,6,true,plane));tracker.EndFrame();assert(tracker.pending.empty()&&!tracker.rendered);for(unsigned i=0;i<4;++i)tracker.EndFrame();assert(!tracker.family);
 // Camera pitch is a gradual sequence, not an instant jump from upper band
 // to full height. Keep proving current covers through every intermediate view.
 Tracker transition;assert(transition.Observe(73,v,6,true,plane));transition.EndFrame();
 for(unsigned frame=0;frame<60;++frame){Sample cover[6];const double low=.1-1.1*frame/59.;
  for(unsigned i=0;i<6;++i){const double x=xy[i][0],y=xy[i][1]>.5?1:low,Q=.25+.1*y;cover[i]={x,y,1/Q,(3*x+2*y+1)/Q,(-x+4*y+2)/Q,{float(.05+2*Q),float(.2+Q),.5f}};}
  assert(transition.Observe(73,cover,6,false,plane));transition.EndFrame();
 }
 // RDP triangles may independently scale their homogeneous W while keeping
 // the same raw UV values at the shared edge. Recover one consistent gauge.
 Tracker gauges;assert(gauges.Observe(73,v,6,true,plane));gauges.EndFrame();
 Sample scaled[6];std::copy(v,v+6,scaled);for(unsigned i=3;i<6;++i)scaled[i].w*=1.0052;
 assert(!gauges.Observe(73,scaled,3,false,plane));assert(gauges.Observe(73,scaled+3,3,false,plane));
 // A UV seam or inconsistent W ratios must not be "repaired" by alignment.
 Tracker seam;assert(seam.Observe(73,v,6,true,plane));seam.EndFrame();scaled[3].s+=1;
 assert(!seam.Observe(73,scaled,3,false,plane));assert(!seam.Observe(73,scaled+3,3,false,plane));
 Tracker inconsistent;assert(inconsistent.Observe(73,v,6,true,plane));inconsistent.EndFrame();std::copy(v,v+6,scaled);scaled[3].w*=1.1;
 assert(!inconsistent.Observe(73,scaled,3,false,plane));assert(!inconsistent.Observe(73,scaled+3,3,false,plane));
 // A full repeat-textured perspective plane can prove itself without history.
 // The slight Q slope models a camera facing almost straight at that plane.
 Sample fresh[6];for(unsigned i=0;i<6;++i){const double x=xy[i][0],y=xy[i][1]>.5?1:-1,Q=.25+.0007*y+.00015*x;fresh[i]={x,y,1/Q,(-2*x-1.7*y+14)/Q,(2.6*x-1.2*y+36)/Q,{1,1,1}};if(i>=3)fresh[i].w*=.9988;}
 Tracker cold;assert(!cold.Observe(91,fresh,3,false,plane,true));assert(cold.Observe(91,fresh+3,3,false,plane,true));
 Tracker noRepeat;assert(!noRepeat.Observe(91,fresh,6,false,plane,false));
 Sample flat[6];std::copy(fresh,fresh+6,flat);for(auto&a:flat)a.w=4;Tracker flatUi;assert(!flatUi.Observe(91,flat,6,false,plane,true));
 Sample line[6];std::copy(fresh,fresh+6,line);for(auto&a:line)a.t=2*a.s;Tracker collapsed;assert(!collapsed.Observe(91,line,3,false,plane,true));assert(!collapsed.Observe(91,line+3,3,false,plane,true));
 // RDP setup rounding must be assessed in resulting texels, not numerator
 // magnitude. Small independent W rounding still reconstructs sub-texel UVs.
 Sample rounded[6];for(unsigned i=0;i<6;++i){const double x=xy[i][0],y=xy[i][1]>.5?1:-1,Q=.25+.03*y;rounded[i]={x,y,(1/Q)*(i%2?1.00018:.99982),(2*x+y+4)/Q,(-x+3*y+8)/Q,{1,1,1}};}
 Plane roundedPlane;assert(Recover(rounded,6,roundedPlane));
 for(const auto&a:rounded){const V3 n{a.x,a.y,1};const double Q=Dot(roundedPlane.q,n);assert(std::abs(Dot(roundedPlane.s,n)/Q-a.s)<=1./32);assert(std::abs(Dot(roundedPlane.t,n)/Q-a.t)<=1./32);}
 auto roundBad=rounded[5];rounded[5].s+=.5;assert(!Recover(rounded,6,roundedPlane));rounded[5]=roundBad;rounded[5].w*=1.01;assert(!Recover(rounded,6,roundedPlane));
 // A pitched sky can occupy most, but not all, of the raster. A fresh tall
 // cover needs strong perspective; a thin strip or weak-W UI cannot seed it.
 Sample tall[6];for(unsigned i=0;i<6;++i){const double x=xy[i][0],y=xy[i][1]>.5?1:-.9,Q=.13+.12*y;tall[i]={x,y,1/Q,(2*x+y+4)/Q,(-x+3*y+8)/Q,{1,1,1}};}
 Tracker freshTall;assert(freshTall.Observe(92,tall,6,false,plane,true));
 Sample weak[6];for(unsigned i=0;i<6;++i){const double x=tall[i].x,y=tall[i].y,Q=.25+.001*y;weak[i]={x,y,1/Q,(2*x+y+4)/Q,(-x+3*y+8)/Q,{1,1,1}};}Tracker weakTall;assert(!weakTall.Observe(92,weak,6,false,plane,true));
 Sample strip[6];for(unsigned i=0;i<6;++i){const double x=xy[i][0],y=xy[i][1]>.5?1:.3,Q=.3*y-.05;strip[i]={x,y,1/Q,(2*x+y+4)/Q,(-x+3*y+8)/Q,{1,1,1}};}Tracker thin;assert(!thin.Observe(92,strip,6,false,plane,true));
 // Two complementary RDP triangles can have different valid homographies
 // while agreeing along their shared edge. A single all-ref fit is invalid.
 Sample split[6];const double quad[6][2]={{-1,1},{1,1},{1,-1},{-1,1},{1,-1},{-1,-1}};
 for(unsigned i=0;i<6;++i){const double x=quad[i][0],y=quad[i][1],edge=x+y,Q=.15+.10*y+.01*x+(i>=3?.002*edge:0),S=x+2*y+3+(i>=3?.2*edge:0),T=-2*x+y+4-(i>=3?.3*edge:0);split[i]={x,y,1/Q,S/Q,T/Q,{1,1,1}};}
 Tracker twoPatches;assert(twoPatches.Observe(94,split,6,false,plane,true));assert(plane.pieces);
 const rmgxr::sky::RayMatrix splitRays{1,0,0,0,0,1,0,0,0,0,-1,0};const auto splitMesh=Mesh(plane,splitRays,1,1,320,240);assert(!splitMesh.empty());
 double covered=0;for(unsigned i=0;i<splitMesh.size();i+=3){V3 n{};for(unsigned k=0;k<3;++k){n[0]+=(splitMesh[i+k].position[0]/160.-1)/3;n[1]+=(1-splitMesh[i+k].position[1]/120.)/3;}n[2]=1;const auto&field=plane.pieces->field[Dot(plane.pieces->seam,n)>=0?0:1];
  for(unsigned k=0;k<3;++k){const auto&a=splitMesh[i+k];const V3 v{a.position[0]/160.-1,1-a.position[1]/120.,1};const double Q=Dot(field.q,v);assert(std::abs(a.st[0]-Dot(field.s,v)/Q)<.001);assert(std::abs(a.st[1]-Dot(field.t,v)/Q)<.001);}
  const auto&a=splitMesh[i],&b=splitMesh[i+1],&c=splitMesh[i+2];covered+=std::abs((b.position[0]-a.position[0])*(c.position[1]-a.position[1])-(b.position[1]-a.position[1])*(c.position[0]-a.position[0]))*.5;
 }assert(std::abs(covered-320*240)<.1);
 auto retained=plane;std::weak_ptr<const Pieces> lifetime=plane.pieces;plane={};assert(!lifetime.expired());retained={};assert(lifetime.expired());
 Tracker brokenSeam;for(unsigned i=3;i<6;++i)split[i].s+=.2;assert(!brokenSeam.Observe(94,split,6,false,plane,true));

 // Same material alone is insufficient: missing corner, narrow UI, stale
 // family and an unseeded full cover stay rejected.
 const auto rejectCover=[&](Sample*cover){Tracker guard;assert(guard.Observe(73,v,6,true,plane));guard.EndFrame();assert(!guard.Observe(73,cover,6,false,plane));assert(guard.result==Tracker::Result::Cover);};
 Sample overlap[6];for(unsigned i=0;i<6;++i)overlap[i]=v[i%3];rejectCover(overlap);
 Sample narrow[6];std::copy(v,v+6,narrow);for(auto&a:narrow)a.x*=.25;rejectCover(narrow);
 Tracker unseeded;assert(!unseeded.Observe(73,v,6,false,plane));assert(unseeded.result==Tracker::Result::NoFamily);
 const rmgxr::sky::RayMatrix rays{1,0,0,0,0,1,0,0,0,0,-1,0};
 auto mesh=Mesh(p,rays,1,1,320,240);assert(!mesh.empty()&&mesh.size()<4096);
 for(const auto&a:mesh){V3 h{a.position[0]/160.-1,1-a.position[1]/120.,1};const double Q=Dot(q,h);assert(Q>.00099);assert(std::abs(a.st[0]-Dot(s,h)/Q)<.001+std::abs(a.st[0])*2e-4);assert(std::abs(a.st[1]-Dot(t,h)/Q)<.001+std::abs(a.st[1])*2e-4);for(float c:a.color)assert(std::isfinite(c)&&c>=0&&c<=1);}
 // At the zenith the UV plane stays finite: there is no longitude/polar pinch.
 const rmgxr::sky::RayMatrix up{1,0,0,0,0,0,1,0,0,1,0,0};mesh=Mesh(p,up,1,1,320,240);assert(!mesh.empty());for(const auto&a:mesh)for(float c:a.st)assert(std::isfinite(c));
 // Nonplanar UVs, degenerate geometry and invalid W must decline.
 Sample deg[3]={v[0],v[0],v[0]};assert(!Recover(deg,3,p));v[0].w=0;assert(!Recover(v,6,p));
 std::cout<<"Projective sky PASS: affine UV/Q recovery, outlier rejection, 60-frame gradual pitch, shared-edge W gauges and seam negatives, cold full-repeat seed and fixed-W/rank negatives, rounding/texel bounds, complementary piecewise maps/seam/coverage/lifetime, cover negatives, current-frame grouping, bounded horizon mesh and finite zenith\n";
}
