#include "../../Source/RMG/XR/QuestLinkedGrab.hpp"
#include "../../Source/RMG/XR/PaperBattleLayout.hpp"
#include "../../Source/RMG/XR/PaperBattleProfile.hpp"
#include <cassert>
#include <iostream>
using namespace rmgxr::projection;using namespace XR::quest;
Matrix World(const XrPosef&a,const ResizeSizes&s){return PoseMatrix(PlaceWorld(a,{s.world,s.worldX,s.worldY,s.worldDepth,s.yaw,s.pitch,s.roll}));}
Matrix Hud(const XrPosef&a,const ResizeSizes&s){
 return Multiply(PoseMatrix(a),PoseMatrix({WorldRotation(s.hudYaw,s.hudPitch,s.hudRoll),{s.hudX,s.hudY,-s.hudDistance}}));
}
void Equal(const Matrix&a,const Matrix&b){for(unsigned j=0;j<16;++j)assert(std::abs(a[j]-b[j])<.00015f);}
static void TestLinkedResize(){
 const XrPosef room{WorldRotation(35,10,-15),{.2f,1.3f,.15f}};
 const XrPosef head{WorldRotation(-12,3,5),{.31f,1.2f,-.10f}};
 const auto backdrop=[](const XrPosef& origin,const ResizeSizes& s){
  const auto& b=s.backgroundControls;
  return Multiply(PoseMatrix(origin),PoseMatrix({WorldRotation(b.yaw,b.pitch,b.roll),{b.x,b.y,-b.distance}}));
 };
 for(bool window:{false,true})for(bool fixedHud:{false,true})for(bool fixedBg:{false,true}){
  const auto displayed=[&](const ResizeSizes& s){
   if(!window)return World(room,s);
   auto m=PoseMatrix(PlaceWorld(room,{1,s.worldX,s.worldY,s.worldDepth,s.yaw,s.pitch,s.roll}));
   for(int j=0;j<3;++j)m[12+j]-=2.5f*m[8+j];
   return m;
  };
  ResizeSizes s{.14f,.97f,.21f,.16f,-.74f,-.01f,-.31f,1,-10,-3,-.02f,-.26f,.81f,-2,-1,3};
  s.backgroundControls={.16f,-.45f,.47f,true,-22,-18,-7};
  const auto original=s;
  Resize edit;LinkedGrab grab;ResizeInput in;
  in.focused=true;in.time=1000000000;in.distance=.4f;
  const XrPosef start{WorldRotation(7,-9,6),{.035f,1.24f,-.58f}};
  auto pose=start;
  std::array<bool,2> valid{true,true};
  const auto step=[&](int elapsed=11000000){
   const auto old=s;in.time+=elapsed;
   edit.Step(in,s);
   if(!edit.Linked()||!(in.leftGrip||in.rightGrip)){grab.Reset();return false;}
   std::array<XrPosef,2> hands{pose,pose};
   hands[0].position.x-=.5f*in.distance;hands[1].position.x+=.5f*in.distance;
   return grab.Step(edit,in,valid,hands,room,head,fixedHud,fixedBg,old,s,window);
  };
  step();in.leftClick=in.rightClick=true;for(int j=0;j<65;++j)step();
  in.leftClick=in.rightClick=false;step();assert(edit.Linked());
  in.tracked=true;in.leftGrip=in.rightGrip=1;assert(!step());
  for(int repeat=0;repeat<20;++repeat)for(float factor:{1.4f,.7f,1.f}){
   in.distance=.4f*factor;
   pose=factor==1?start:XrPosef{WorldRotation(-15,9,-8),{.1f,1.19f,-.51f}};
   assert(step());assert(step(0)); // repeated predicted time, same grip
   const auto expected=[&](Matrix baseline){
    auto local=Multiply(InversePose(start),baseline);
    for(unsigned k=12;k<15;++k)local[k]*=factor;
    return Multiply(PoseMatrix(pose),local);
   };
   const auto& h=fixedHud?room:head;
   const auto& b=fixedBg?room:head;
   Equal(displayed(s),expected(displayed(original)));
   Equal(Hud(h,s),expected(Hud(h,original)));
   Equal(backdrop(b,s),expected(backdrop(b,original)));
   assert(std::abs(s.world/original.world-factor)<.00001f&&std::abs(s.hud/original.hud-factor)<.00001f);
   assert(std::abs(s.background/original.background-factor)<.00001f&&std::abs(s.height/original.height-factor)<.00001f);
  }
  // No partial size commit on loss of tracking, stale poses or invalid span.
  valid[1]=false;in.distance=.65f;assert(!step()&&s.world==original.world&&s.hud==original.hud);
  valid[1]=true;assert(!step()&&s.world==original.world);
  in.distance=.9f;assert(!step(300000000)&&s.background==original.background);
  in.distance=.05f;assert(!step()&&s.hud==original.hud);
  in.distance=.4f;assert(!step());
  // One hand translates everything without rotating the layout.
  in.rightGrip=0;assert(!step());pose.position.y+=.125f;pose.orientation=WorldRotation(45,80,0);
  assert(step());
  const auto raised=[](Matrix m){m[13]+=.125f;return m;};
  Equal(displayed(s),raised(displayed(original)));
  Equal(Hud(fixedHud?room:head,s),raised(Hud(fixedHud?room:head,original)));
  Equal(backdrop(fixedBg?room:head,s),raised(backdrop(fixedBg?room:head,original)));
  const auto before=s;pose.position.x+=100;assert(!step());
  Equal(World(room,s),World(room,before));Equal(Hud(room,s),Hud(room,before));
  in.leftGrip=0;in.b=true;step();assert(!edit.Target()&&s.worldDepth==original.worldDepth);
  Equal(World(room,s),World(room,original));Equal(Hud(room,s),Hud(room,original));
 }
 std::cout<<"Linked resize PASS: hand pivot, head and room anchors, rotation, ratios, limits, tracking, repeated timestamps and undo.\n";
}
int main(){
 TestLinkedResize();
 XrPosef anchor{{0,0,0,1},{0,1,0}};anchor.orientation=WorldRotation(35,10,-15);
 {
  // Restore a fresh ROM with a different Field, then cancel a second edit.
  ResizeSizes battle{.206269f,.792071f,4.853377f,3.640033f,.058599f,.092915f,.138616f,
                     18,-3,4,-1.48f,.11f,1.92f,14.25f,-35,73};
  battle.backgroundControls={.25f,-.3f,3.f,true,5,4,3};
  const auto value=battle_profile::Encode(battle);
  ResizeSizes restored;
  assert(!value.empty()&&battle_profile::Decode(value,restored));
  assert(battle_profile::Encode(restored)==value);
  PaperBattleLayout reopened;
  reopened.Keep(restored);
  ResizeSizes field;field.worldX=10;
  assert(reopened.Select(true,field,true,100));
  assert(battle_profile::Encode(reopened.stage)==value);
  ResizeInput input;
  reopened.Update(restored,0,4,false,input,true,100);
  reopened.Update(field,4,4,true,input,true,100);
  input.b=true;reopened.Update(restored,4,0,true,input,true,100);
  assert(reopened.Select(false,field,true,100)&&reopened.Select(true,field,true,100));
  assert(field.worldX==10&&battle_profile::Encode(reopened.stage)==value);
  auto invalid=battle;invalid.hudYaw=NAN;assert(battle_profile::Encode(invalid).empty());
  invalid=battle;invalid.backgroundControls.distance=201;assert(battle_profile::Encode(invalid).empty());
  auto withScale=[&](const char* v){return std::string("v1 ")+v+value.substr(value.find(' ',3));};
  for(auto bad:{std::string{},value.substr(0,value.size()/2),"v2"+value.substr(2),value+" 1",
                withScale("nan"),withScale("0"),withScale("33")}){
   assert(!battle_profile::Decode(bad,restored));
   assert(battle_profile::Encode(restored)==value);
  }
  battle.backgroundControls.enabled=false;
  assert(battle_profile::Decode(battle_profile::Encode(battle),restored)&&!restored.backgroundControls.enabled);
  QuickSettings options{2,false,5,true,1.75f,1,0};
  options.parallax=2.35f;options.copies=9;options.hideSky=true;
  const auto encoded=battle_profile::EncodeOptions(options);
  QuickSettings loaded;
  assert(!encoded.empty() && battle_profile::DecodeOptions(encoded,loaded));
  assert(loaded.mr==2 && !loaded.hideBackdrop && loaded.camera==5 && loaded.window);
  assert(loaded.depth==1.75f && loaded.backgroundPlacement==0 && loaded.hudPlacement==1);
  assert(loaded.parallax==2.35f && loaded.copies==9 && loaded.hideSky);
  for(const std::string bad:{"v1 1","v2 0 0 0 0 0 0 0 0 0 0","v1 2 1 6 1 1 1 0 0 0 0",
          "v1 2 1 5 1 nan 1 0 0 0 0","v1 2 1 5 1 1 1 0 0 17 0","v1 0 0 0 0 0 0 0 0 0 0 extra"}){
   assert(!battle_profile::DecodeOptions(bad,loaded));
   assert(battle_profile::EncodeOptions(loaded)==encoded);
  }
  options.parallax=NAN;assert(battle_profile::EncodeOptions(options).empty());
  std::cout<<"Battle profile PASS: exact poses, disabled layer, fresh ROM, undo and invalid data.\n";
 }
 {
  PaperBattleLayout layout;
  ResizeSizes field{.17f,.88f,6,4,.07f,.12f,-.3f,18,-3,4,-1.48f,.11f,1.92f};
  field.backgroundControls={.25f,-.3f,3.f,true,5,4,3};
  assert(layout.Select(true,field,true,100));
  auto expected=World(anchor,field);
  for(int i=0;i<3;++i)expected[12+i]-=.85f*expected[8+i];
  Equal(Hud(anchor,layout.stage),expected);
  assert(std::abs(layout.stage.hud-.6528f)<.0001f);
  ResizeInput input;
  auto edited=layout.stage;
  layout.Update(edited,0,4,false,input,true,100);
  edited.world=.211f;edited.worldX=3;edited.yaw=15;edited.hudX=.2f;edited.hudYaw=32;
  edited.backgroundControls={3,4,5,false,6,7,8};edited.height=8;
  layout.Update(edited,4,4,true,input,true,100);
  assert(layout.Select(false,field,true,100));
  assert(field.hudX==-1.48f&&field.backgroundControls.yaw==5&&field.yaw==18);
  field.worldX=-3;field.hudX=1;
  assert(layout.Select(true,field,true,100));
  Equal(World(anchor,edited),World(anchor,layout.stage));Equal(Hud(anchor,edited),Hud(anchor,layout.stage));
  assert(layout.stage.height==8&&!layout.stage.backgroundControls.enabled&&layout.stage.backgroundControls.roll==8);
  layout={};layout.Select(true,field,false,100);
  assert(layout.stage.hudX==field.hudX);
  layout.Update(field,0,4,false,input,false,100);
  layout.Update(edited,4,4,true,input,false,100);
  input.b=true;layout.Update(field,4,0,true,input,false,100);
  assert(!layout.edited&&layout.stage.worldX==field.worldX);
  std::cout<<"Battle layout PASS: local HUD fit, undo, independent sizes, rotations and second fight.\n";
 }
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
