#include "../../Source/RMG/XR/QuestWorldGrab.hpp"
#include <cassert>
#include <iostream>
using namespace rmgxr::projection;using namespace XR::quest;
Matrix World(const XrPosef&a,const ResizeSizes&s){return PoseMatrix(PlaceWorld(a,{s.world,s.worldX,s.worldY,s.worldDepth,s.yaw,s.pitch,s.roll}));}
Matrix Hud(const XrPosef&a,const ResizeSizes&s){
 return Multiply(PoseMatrix(a),PoseMatrix({WorldRotation(s.hudYaw,s.hudPitch,s.hudRoll),{s.hudX,s.hudY,-s.hudDistance}}));
}
void Equal(const Matrix&a,const Matrix&b){for(unsigned j=0;j<16;++j)assert(std::abs(a[j]-b[j])<.00015f);}
int main(){
 XrPosef anchor{{0,0,0,1},{0,1,0}};anchor.orientation=WorldRotation(35,10,-15);
 for(float pitch:{-120.f,-90.f,-45.f,0.f,75.f,90.f,140.f})for(float yaw:{-179.f,-60.f,0.f,150.f}){
  XrPosef p{WorldRotation(yaw,pitch,40),{0,0,0}};const auto angles=WorldAngles(PoseMatrix(p));XrPosef reconstructed{WorldRotation(angles[0],angles[1],angles[2]),{0,0,0}};Equal(PoseMatrix(p),PoseMatrix(reconstructed));
 }
 for(int hand=0;hand<2;++hand)for(float scale:{.5f,1.f,2.f}){
  WorldGrab grab;ResizeSizes s{scale,2,20,15,1,.2f,-.1f,20,30,-10};const auto initial=s;
  std::array<XrPosef,2> poses{{{{0,0,0,1},{-.2f,1.2f,-.5f}},{{0,0,0,1},{.2f,1.2f,-.5f}}}};
  std::array<bool,2>valid{true,true};const float left=hand==0?1:0,right=hand==1?1:0;
  const auto start=poses[hand];const auto startWorld=World(anchor,s);
  assert(!grab.Step(4,left,right,valid,poses,anchor,s,1000000000));Equal(World(anchor,s),startWorld);
  poses[hand].orientation=WorldRotation(40,-20,25);poses[hand].position={.3f,1.5f,-.8f};
  assert(grab.Step(4,left,right,valid,poses,anchor,s,1020000000));auto translated=poses[hand];translated.orientation=start.orientation;const auto expected=Multiply(Multiply(PoseMatrix(translated),InversePose(start)),startWorld);Equal(World(anchor,s),expected);assert(std::abs(s.yaw-initial.yaw)<.001f&&std::abs(s.pitch-initial.pitch)<.001f&&std::abs(s.roll-initial.roll)<.001f);
  for(int j=0;j<100;++j){assert(grab.Step(4,left,right,valid,poses,anchor,s,1040000000+j*10000000));Equal(World(anchor,s),expected);}
  // Loss/recovery, second grip, changing hand/target and frame gaps rebase.
  valid[hand]=false;assert(!grab.Step(4,left,right,valid,poses,anchor,s));valid[hand]=true;poses[hand].position.y+=1;assert(!grab.Step(4,left,right,valid,poses,anchor,s));Equal(World(anchor,s),expected);
  assert(!grab.Step(4,1,1,valid,poses,anchor,s));poses[hand].position.x+=1;assert(!grab.Step(4,left,right,valid,poses,anchor,s));Equal(World(anchor,s),expected);
  assert(!grab.Step(2,left,right,valid,poses,anchor,s));assert(!grab.Step(1,left,right,valid,poses,anchor,s));
  grab.Step(1,left,right,valid,poses,anchor,s,3000000000);poses[hand].position.z-=1;assert(!grab.Step(1,left,right,valid,poses,anchor,s,4000000000));Equal(World(anchor,s),expected);
  poses[hand].position.x=NAN;assert(!grab.Step(1,left,right,valid,poses,anchor,s));s=initial;
 }
 // Both grips rotate about their midpoint while the same grab scales the world.
 {WorldGrab grab;ResizeSizes s{1,2,20,15,1,0,0,20,30,10};std::array<bool,2>valid{true,true};std::array<XrPosef,2>hands{{{{0,0,0,1},{-.2f,1,-.5f}},{{0,0,0,1},{.2f,1,-.5f}}}};XrPosef midpoint{{0,0,0,1},{0,1,-.5f}};
 const auto initial=World(anchor,s);assert(!grab.Step(4,1,1,valid,hands,anchor,s));
 const auto q=WorldRotation(40,-20,15);for(auto&h:hands){h.orientation=q;h.position.y+=.3f;}s.world=2;
 assert(grab.Step(4,1,1,valid,hands,anchor,s));auto relative=Multiply(InversePose(midpoint),initial);relative[12]*=2;relative[13]*=2;relative[14]*=2;midpoint.orientation=q;midpoint.position.y+=.3f;const auto expected=Multiply(PoseMatrix(midpoint),relative);Equal(World(anchor,s),expected);
 assert(!grab.Step(4,1,0,valid,hands,anchor,s));hands[0].orientation=WorldRotation(-80,70,100);assert(grab.Step(4,1,0,valid,hands,anchor,s));Equal(World(anchor,s),expected);
 valid[1]=false;assert(!grab.Step(4,1,1,valid,hands,anchor,s));}
 // Resize cancellation copies rotation along with all positions and sizes.
 Resize resize;ResizeSizes s{1,2,20,15,0,0,0,30,20,10};ResizeInput i;i.focused=true;i.time=1000000000;resize.Step(i,s);i.leftClick=i.rightClick=true;for(int j=0;j<70;++j){i.time+=10000000;resize.Step(i,s);}s.yaw=-90;s.pitch=0;s.roll=50;i.leftClick=i.rightClick=false;i.b=true;i.time+=20000000;assert(resize.Step(i,s)&&s.yaw==30&&s.pitch==20&&s.roll==10);
 // HUD movement uses panel axes and rebases on hand transitions.
 {HudGrab hud;ResizeSizes panel;ResizeInput input;input.leftGrip=1;input.time=1000000000;
  std::array<bool,2> valid{true,true};std::array<XrPosef,2> hands{};
  for(auto& hand:hands)hand.orientation.w=1;
  const auto m=PoseMatrix(anchor);
  assert(!hud.Step(input,true,true,anchor,valid,hands,panel));
  hands[0].position={m[0]*.3f+m[4]*.2f+m[8]*.4f,m[1]*.3f+m[5]*.2f+m[9]*.4f,m[2]*.3f+m[6]*.2f+m[10]*.4f};
  input.time+=20000000;assert(hud.Step(input,true,true,anchor,valid,hands,panel));
  assert(std::abs(panel.hudX-.3f)<.0001f&&std::abs(panel.hudY-.35f)<.0001f&&std::abs(panel.hudDistance-2.1f)<.0001f&&panel.worldX==0);
  input.rightGrip=1;input.time+=20000000;assert(!hud.Step(input,true,true,anchor,valid,hands,panel));
  panel.hud=4;input.time+=20000000;hud.Step(input,true,true,anchor,valid,hands,panel);
  assert(std::abs(panel.hudDistance-2.1f)<.0001f);
  const float depth=panel.hudDistance;input.rightGrip=0;input.time+=20000000;
  assert(!hud.Step(input,true,true,anchor,valid,hands,panel)&&panel.hudDistance==depth);
  valid[0]=false;input.time+=20000000;assert(!hud.Step(input,true,true,anchor,valid,hands,panel));
  valid[0]=true;input.time+=20000000;assert(!hud.Step(input,true,true,anchor,valid,hands,panel));
  auto recentered=anchor;recentered.position.y+=.5f;input.time+=20000000;
  assert(!hud.Step(input,true,true,recentered,valid,hands,panel)&&panel.hudDistance==depth);}
 // A dedicated twist rotates the HUD about its centre.
 {HudGrab hud;ResizeSizes panel;panel.hudRoll=15;
  ResizeInput input;input.leftGrip=input.rightGrip=1;input.time=1000000000;
  std::array<bool,2> valid{true,true};
  std::array<XrPosef,2> hands{{{{0,0,0,1},{-.2f,1,-.5f}},{{0,0,0,1},{.2f,1,-.5f}}}};
  XrPosef midpoint{{0,0,0,1},{0,1,-.5f}};
  const auto initial=Hud(anchor,panel);
  const auto relative=Multiply(InversePose(midpoint),initial);
  assert(!hud.Step(input,true,true,anchor,valid,hands,panel));
  const auto twist=WorldRotation(16,-9,24);
  hands[0].orientation=twist;hands[1].orientation={-twist.x,-twist.y,-twist.z,-twist.w};
  midpoint.orientation=twist;
  input.time+=20000000;assert(hud.Step(input,true,true,anchor,valid,hands,panel));
  auto rotated=Multiply(PoseMatrix(midpoint),relative);
  for(unsigned axis=12;axis<15;++axis)rotated[axis]=initial[axis];
  Equal(Hud(anchor,panel),rotated);
  input.rightGrip=0;input.time+=20000000;
  assert(!hud.Step(input,true,true,anchor,valid,hands,panel));Equal(Hud(anchor,panel),rotated);
  hands[0].orientation=WorldRotation(-40,10,20);
  input.time+=20000000;hud.Step(input,true,true,anchor,valid,hands,panel);
  Equal(Hud(anchor,panel),rotated);
 }
 // The three layers use one similarity transform in All, including behind the anchor.
 {WorldGrab world;HudGrab hud,background;ResizeSizes panel,backdrop;
  panel.hudYaw=16;panel.hudRoll=20;backdrop.hud=20;backdrop.hudDistance=12;
  ResizeInput input;input.leftGrip=input.rightGrip=1;input.time=1000000000;
  std::array<bool,2> valid{true,true};
  std::array<XrPosef,2> hands{{{{0,0,0,1},{-.2f,1,-.5f}},{{0,0,0,1},{.2f,1,-.5f}}}};
  const XrPosef midpoint{{0,0,0,1},{0,1,-.5f}};
  const auto startWorld=World(anchor,panel),startHud=Hud(anchor,panel),startBackground=Hud(anchor,backdrop);
  assert(!world.Step(4,1,1,valid,hands,anchor,panel,input.time));
  assert(!hud.Step(input,true,true,anchor,valid,hands,panel,true));
  assert(!background.Step(input,true,true,anchor,valid,hands,backdrop,true,true));
  const auto twist=WorldRotation(175,0,10);
  for(auto& hand:hands){hand.orientation=twist;hand.position.x+=.3f;hand.position.y-=.1f;hand.position.z-=.2f;}
  const XrPosef grip{twist,{.3f,.9f,-.7f}};
  for(float factor:{.5f,1.5f}){
   panel.world=factor;panel.hud=2*factor;backdrop.hud=20*factor;
   input.time+=20000000;
   assert(world.Step(4,1,1,valid,hands,anchor,panel,input.time));
   assert(hud.Step(input,true,true,anchor,valid,hands,panel,true));
   assert(background.Step(input,true,true,anchor,valid,hands,backdrop,true,true));
   const auto expected=[&](const Matrix& start){
    auto relative=Multiply(InversePose(midpoint),start);
    for(unsigned axis=12;axis<15;++axis)relative[axis]*=factor;
    return Multiply(PoseMatrix(grip),relative);
   };
   Equal(World(anchor,panel),expected(startWorld));
   Equal(Hud(anchor,panel),expected(startHud));
   Equal(Hud(anchor,backdrop),expected(startBackground));
   assert(backdrop.hudDistance<0);
  }
 }
 // Separately, a background pinch keeps depth, while both grips pull it freely.
 {HudGrab background;ResizeSizes backdrop;backdrop.hud=20;backdrop.hudDistance=20;
  ResizeInput input;input.leftGrip=input.rightGrip=1;input.time=1000000000;
  const std::array<bool,2> valid{true,true};
  const XrPosef room{{0,0,0,1},{0,0,0}};
  std::array<XrPosef,2> hands{{{{0,0,0,1},{-.2f,0,0}},{{0,0,0,1},{.2f,0,0}}}};
  assert(!background.Step(input,true,true,room,valid,hands,backdrop,false,true));
  backdrop.hud=10;hands[0].position.x=-.1f;hands[1].position.x=.1f;
  hands[0].position.z=hands[1].position.z=-.12f;
  input.time+=20000000;background.Step(input,true,true,room,valid,hands,backdrop,false,true);
  assert(backdrop.hudDistance==20);
  backdrop.hud=30;hands[0].position.x=-.3f;hands[1].position.x=.3f;
  hands[0].position.z=hands[1].position.z=.1f;
  input.time+=20000000;background.Step(input,true,true,room,valid,hands,backdrop,false,true);
  assert(backdrop.hudDistance==20);
  input.time+=80000000;background.Step(input,true,true,room,valid,hands,backdrop,false,true);
  for(auto& hand:hands){hand.position.x+=.2f;hand.position.z+=.35f;hand.orientation=WorldRotation(45,0,10);}
  input.time+=20000000;assert(background.Step(input,true,true,room,valid,hands,backdrop,false,true));
  assert(std::abs(backdrop.hudX-2)<.0001f&&std::abs(backdrop.hudDistance-6.f)<.0001f&&std::abs(backdrop.hudYaw-45)<.0001f);
  input.rightGrip=0;input.time+=20000000;
  assert(!background.Step(input,true,true,room,valid,hands,backdrop,false,true));
  hands[0].position.z+=.25f;input.time+=20000000;
  assert(background.Step(input,true,true,room,valid,hands,backdrop,false,true));
  assert(std::abs(backdrop.hudDistance-3.f)<.0001f);
 }
 std::cout<<"Quest world grab PASS: exact rigid hand-pivot transform with rotated room anchor, both hands, three scales, quaternion/Euler round trips including poles, no frame accumulation, tracking/regrab/two-hand/target/gap/NaN guards, cancel restores orientation.\n";
}
