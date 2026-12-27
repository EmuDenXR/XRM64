#include "RMGXRDK64CameraLoop.h"
#include <cstdio>
#include <cstdlib>
using namespace rmgxr;
using namespace dk64_camera_loop;
using camera_lock::Identity;
using camera::Multiply;
static void require(bool ok,const char* why){
 if(!ok){std::fprintf(stderr,"DK64 temporal regression: %s\n",why);std::exit(1);}
}
static Matrix yaw(float y){
 Matrix a=Identity();a[0]=a[10]=std::cos(y);a[2]=-std::sin(y);a[8]=std::sin(y);return a;
}
static Matrix move(float x,float y,float z){
 Matrix a=Identity();a[12]=-x;a[13]=-y;a[14]=-z;return a;
}
static Matrix lens(const Matrix& view){
 Matrix p{};p[0]=1.25f;p[5]=1.75f;p[10]=-1.1f;p[11]=-1.f;p[14]=-10;
 return Multiply(p,view);
}
static bool close(const Matrix&a,const Matrix&b){
 for(unsigned j=0;j<16;++j)if(!(std::abs(a[j]-b[j])<(j>=12?.025f:.00015f)))return false;
 return true;
}
const auto start=Multiply(yaw(.32f),move(15,24,152));
static Matrix frame(Detector& detector,const Matrix& view,const Matrix& base,bool active){
 auto p=lens(view);Matrix decoded;
 require(camera_lock::ProjectionView(p.data(),decoded),"invalid fixture");
 const bool observed=detector.Observe(p.data(),base);
 require(observed==active,active?"missed camera reset":"suppressed real motion");
 require(detector.Observe(p.data(),base)==observed,"second eye changed lock");
 const auto corrected=Multiply(detector.CorrectionFor(p.data(),base),decoded);
 auto other=p;other[0]+=1;
 require(detector.CorrectionFor(other.data(),base)==base,"changed secondary projection");
 detector.EndFrame(true);
 return corrected;
}
// Same 21-update closed path as the drifting orbit in map 200. The eye
// returns to its starting point before the orientation has converged.
static void orbit(std::uint64_t rom,unsigned mode){
 Detector d;d.Policy(rom,mode,true);
 const auto base=mode?yaw(.17f):Identity();
 auto pos=[](int i,float offset){
  float t=i/20.f;
  return Multiply(yaw(.084f*t+offset),Multiply(move(-6.f*t,1.5f*t,-6.2f*t),start));
 };
 Matrix held{};
 for(int i=0;i<=20;++i)held=frame(d,pos(i,.07f),base,false);
 for(float settling:{.014f,.002f,.0001f,0.f,0.f,0.f,0.f}){
  for(int i=0;i<=20;++i){
   auto v=pos(i,settling);
   require(close(frame(d,v,base,true),held),"orbit jumped on repeat");
   if(i%4==0)require(close(frame(d,v,base,true),held),"duplicate presentation advanced period");
  }
 }
 auto cut=Multiply(move(0,0,70),start);
 require(close(frame(d,cut,base,false),Multiply(base,cut))&&!d.Locked(),"held across real cut");
}
int main(){
 orbit(Us,0);orbit(Eu,camera_lock::FollowYaw);
 Detector d;
 d.Policy(0,0,true);require(!d.Enabled(),"unrelated game");
 d.Policy(Us,2,true);require(!d.Enabled(),"tabletop override");
 d.Policy(Us,0,false);require(!d.Enabled(),"explicit opt-out");
 d.Policy(Us,0,true);
 auto id=Identity();
 // A similar jump after a cut instead of twenty smooth steps is real.
 for(int i=0;i<21;++i)frame(d,Multiply(move(i==7?100.f:i*.45f,0,0),start),id,false);
 frame(d,start,id,false);
 d.Reset();d.Policy(Us,0,true);
 frame(d,Multiply(move(0,.03f,.75f),start),id,false);
 frame(d,start,id,false);
 require(close(frame(d,Multiply(move(0,.414f,13.75f),start),id,true),start),"old translation reset");
 for(int i=0;i<3;++i)d.EndFrame(true);
 require(!d.Locked(),"missing primary did not release");
 frame(d,start,id,false);
 auto snap=[](const Matrix& anchor,float t,float drift){
  return Multiply(yaw(.1f*t),Multiply(move(5.45f*t+drift,-5.84f*t,-6.34f*t),anchor));
 };
 for(int i=0;i<=20;++i){
  float t=i/20.f;
  require(close(frame(d,snap(start,1.f-t,3.f*t),id,true),start),"old rotation reset");
 }
 auto anchor=Multiply(move(3,0,0),start);
 require(close(frame(d,snap(anchor,1,0),id,true),start),"re-anchoring lost the previous target");
 auto last=start;
 for(int i=1;i<=12;++i){
  auto live=Multiply(yaw(.03f),Multiply(move(i*.5f,0,0),snap(anchor,1,0)));
  auto next=frame(d,live,id,i<12);
  auto step=Multiply(last,camera_lock::InverseRigid(next));
  require(std::hypot(step[12],step[13],step[14])<2.5f,"jump on return to live camera");
  if(i==12)require(close(next,live),"continued to override input");
  last=next;
 }
 d.Reset();d.Policy(Us,0,true);
 frame(d,start,id,false);frame(d,snap(start,1,0),id,true);
 d.Policy(Us,0,false);require(!d.Locked(),"disabled while locked");
 std::puts("DK64 camera reset, drift and cut regression PASS");
}
