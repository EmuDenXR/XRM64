#include "../../Source/RMG/XR/FixedWorldInput.hpp"
#include "../../Source/RMG-Core/XRInputMailbox.hpp"
#include <cassert>
#include <iostream>
using namespace rmgxr::projection;
std::array<float,2> project(const Matrix&m,std::array<float,3>p){float x=m[0]*p[0]+m[4]*p[1]+m[8]*p[2]+m[12],y=m[1]*p[0]+m[5]*p[1]+m[9]*p[2]+m[13],z=m[2]*p[0]+m[6]*p[1]+m[10]*p[2]+m[14];return{x/-z,y/-z};}
int main(){
 std::array<XrView,2>views{};for(auto&v:views){v.pose.orientation=WorldRotation(10,-5,0);v.pose.position={.2f,.1f,.3f};}
 auto reference=PoseMatrix(XrPosef{WorldRotation(0,40,0),{0,0,-300}});
 unsigned checked=0;for(float yaw:{-130.f,-40.f,0.f,60.f,150.f})for(float pitch:{-20.f,15.f,40.f})for(float roll:{-45.f,0.f,60.f})for(float x:{-.6f,.5f}){
  XrPosef world{WorldRotation(yaw,pitch,roll),{x,.2f,-3.f}};const float scale=.1f;
  const auto current=PoseMatrix(XrPosef{WorldRotation(75,20,0),{2,3,-400}});std::array<float,4>basis;
  if(!XR::FixedWorldInput(views,world,scale,100,current,reference,basis))continue;
  auto unit=Matrix{};unit[0]=unit[5]=unit[10]=scale/100;unit[15]=1;const auto m=Multiply(InversePose(views[0].pose),Multiply(PoseMatrix(world),Multiply(unit,reference)));const auto origin=project(m,{0,0,0});
  float rx=current[0],rz=current[8],n=std::hypot(rx,rz);rx/=n;rz/=n;
  for(auto desired:{std::array<float,2>{1,0},std::array<float,2>{0,1},std::array<float,2>{-.7f,.5f}}){float sx=basis[0]*desired[0]+basis[1]*desired[1],sy=basis[2]*desired[0]+basis[3]*desired[1];auto screen=project(m,{(rx*sx+rz*sy)*.01f,0,(rz*sx-rx*sy)*.01f});float dx=screen[0]-origin[0],dy=screen[1]-origin[1];assert(dx*desired[0]+dy*desired[1]>0);assert(std::abs(dx*desired[1]-dy*desired[0])<.00002f);}
  ++checked;
 }
 assert(checked>60);
 // SM64: rotating the world and changing Lakitu's heading independently
 // must leave stick up pointing away and stick right towards viewer right.
 {
  std::array<XrView,2> eyes{};
  for(auto& eye:eyes) eye.pose.orientation.w=1;
  auto ref=PoseMatrix(XrPosef{WorldRotation(0,0,0),{3000,0,7000}});
  XrPosef table{WorldRotation(0,0,0),{0,-1,-2}};
  std::array<float,4> basis{};
  for(float yaw:{-180.f,-90.f,-45.f,0.f,45.f,90.f,180.f})
  for(float heading:{-90.f,0.f,70.f,180.f})
  for(float viewer:{-35.f,0.f,45.f}){
   for(auto& eye:eyes)eye.pose.orientation=WorldRotation(viewer,-35,0);
   table.orientation=WorldRotation(yaw,0,0);
   // A game view matrix applies world heading before local pitch.
   auto live=PoseMatrix(XrPosef{QuaternionProduct(WorldRotation(0,22,0),WorldRotation(heading,0,0)),{}});
   assert(XR::CameraRelativeTabletopInput(eyes,table,live,ref,basis));
   const float angle=(yaw-viewer-heading)*.01745329252f;
   assert(std::abs(basis[0]-std::cos(angle))<1e-5f&&std::abs(basis[1]-std::sin(angle))<1e-5f);
   assert(std::abs(basis[2]+basis[1])<1e-5f&&std::abs(basis[3]-basis[0])<1e-5f);
  }
  for(auto& eye:eyes)eye.pose.orientation=WorldRotation(0,-45,0);
  table.orientation=WorldRotation(90,0,0);
  assert(XR::CameraRelativeTabletopInput(eyes,table,ref,ref,basis));
  rmgxr::input::Mailbox input;
  input.CameraBasis(true,basis[0],basis[1],basis[2],basis[3]);
  std::uint32_t up=0x32000090U;
  input.Transform(up);assert(up==0x00320090U);
  auto moved=ref;moved[12]=-7000;moved[14]=-500;
  table.position={3,-2,-8};std::array<float,4> after{};
  assert(XR::CameraRelativeTabletopInput(eyes,table,ref,moved,after)&&after==basis);
  // Follow normally: the N64 game already accounts for Lakitu.
  const auto identity=PoseMatrix(XrPosef{WorldRotation(0,0,0),{}});
  for(float yaw:{-90.f,90.f,180.f}){
   table.orientation=WorldRotation(yaw,0,0);
   assert(XR::CameraRelativeTabletopInput(eyes,table,identity,identity,basis));
   input.CameraBasis(true,basis[0],basis[1],basis[2],basis[3]);
   std::uint32_t keys=0x32000090U;
   input.Transform(keys);
   assert(keys==(yaw==-90.f?0x00ce0090U:yaw==90.f?0x00320090U:0xce000090U));
  }
  table.orientation={};assert(!XR::CameraRelativeTabletopInput(eyes,table,ref,ref,after));
  table.orientation=WorldRotation(0,0,90);assert(!XR::CameraRelativeTabletopInput(eyes,table,ref,ref,after));
 }
 std::cout<<"SM64 tabletop PASS: 84 camera/world/head combinations, offscreen origin, packed stick and invalid orientations\n";
 rmgxr::input::Mailbox mailbox;mailbox.CameraBasis(true,2,.5f,-.3f,4);std::uint32_t stick=0x90U|(30U<<16)|(40U<<24);mailbox.Transform(stick);assert((stick&0xffffU)==0x90);assert(std::abs(std::hypot(float(std::int8_t(stick>>16)),float(std::int8_t(stick>>24)))-50)<1);
 std::cout<<"Fixed world input PASS: perspective screen derivative oracle across world yaw/pitch/roll/XY, head pose and camera heading; analog magnitude/buttons retained.\n";
}
