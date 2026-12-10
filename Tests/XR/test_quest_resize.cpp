#include "../../Source/RMG/XR/QuestResize.hpp"
#include <cassert>
#include <iostream>
int main(){using namespace XR::quest;
 for(int expected:{4,1,2,3}){
  Resize resize;ResizeSizes sizes{.4f,4,40,22,-3,1,2,30,20,10,.8f,-.3f,4};
  const auto original=sizes;
  ResizeInput input;input.focused=true;input.time=1000000000;
  const auto tick=[&]{input.time+=20000000;return resize.Step(input,sizes);};
  input.x=true;assert(!tick()&&sizes.world==original.world);
  input.leftClick=input.rightClick=true;for(int n=0;n<35;++n)tick();
  input.leftClick=input.rightClick=false;assert(resize.Target()==4&&!tick());
  input.x=false;tick();
  while(resize.Target()!=expected){input.y=true;tick();input.y=false;tick();}
  input.tracked=true;input.leftGrip=input.rightGrip=1;input.distance=.5f;tick();
  input.x=true;assert(tick()&&resize.Target()==expected&&resize.GripLocked());
  const bool world=expected==4||expected==1,hud=expected==4||expected==2,bg=expected==4||expected==3;
  assert(sizes.world==(world?1:original.world)&&sizes.worldDepth==(world?0:original.worldDepth));
  assert(sizes.worldX==(world?0:original.worldX)&&sizes.worldY==(world?0:original.worldY));
  assert(sizes.yaw==(world?0:original.yaw)&&sizes.pitch==(world?0:original.pitch)&&sizes.roll==(world?0:original.roll));
  assert(sizes.hud==(hud?2:original.hud)&&sizes.hudX==(hud?0:original.hudX));
  assert(sizes.hudY==(hud?.15f:original.hudY)&&sizes.hudDistance==(hud?2.5f:original.hudDistance));
  assert(sizes.background==(bg?20:original.background)&&sizes.height==(bg?15:original.height));
  input.distance=1;assert(!tick());input.x=false;assert(!tick()&&resize.GripLocked());
  input.leftGrip=input.rightGrip=0;assert(!tick()&&!resize.GripLocked());
  input.b=true;assert(tick()&&resize.Target()==0);
  assert(sizes.world==original.world&&sizes.hud==original.hud&&sizes.background==original.background&&sizes.hudDistance==original.hudDistance&&sizes.yaw==original.yaw);
 }
 {
  Resize all;ResizeSizes s{1,2,20,15,3};ResizeInput input;input.focused=input.tracked=true;input.time=1000000000;input.distance=.4f;
  const auto tick=[&]{input.time+=20000000;return all.Step(input,s);};tick();input.leftClick=input.rightClick=true;for(int j=0;j<35;++j)tick();assert(all.Target()==4);
  input.leftClick=input.rightClick=false;input.leftGrip=input.rightGrip=1;tick();input.distance=.8f;tick();assert(s.world==2&&s.hud==4&&s.background==40&&s.height==30&&s.worldDepth==3);
  input.distance=2.4f;tick();assert(s.world==6&&s.hud==12&&s.background==120&&s.height==90); // common clamp, not independent clipping
  input.leftGrip=input.rightGrip=0;input.cameraAxis=1;for(int j=0;j<50;++j)tick();assert(std::abs(s.worldDepth-2)<.0001f);
  input.cameraAxis=-1;for(int j=0;j<50;++j)tick();assert(std::abs(s.worldDepth-3)<.0001f);
  input.cameraAxis=.19f;assert(!tick());input.cameraAxis=NAN;assert(!tick());
  input.cameraAxis=1;input.time+=1000000000;assert(!tick()); // no movement for a stale frame gap
  input.b=true;assert(tick()&&all.Target()==0&&s.world==1&&s.hud==2&&s.background==20&&s.height==15&&s.worldDepth==3);
 }
 for(int hz:{30,60,120}){
  Resize camera;ResizeSizes s;ResizeInput in;in.focused=true;in.time=1000000000;camera.Step(in,s);in.leftClick=in.rightClick=true;
  for(int j=0;j<100;++j){in.time+=10000000;camera.Step(in,s);}assert(camera.Target()==4);in.leftClick=in.rightClick=false;in.cameraAxis=1;
  for(int j=0;j<hz;++j){in.time+=1000000000/hz;camera.Step(in,s);}assert(std::abs(s.worldDepth+1)<.0001f);
  s.worldDepth=-79.999f;in.time+=20000000;camera.Step(in,s);assert(s.worldDepth==-80);
  in.a=true;in.time+=20000000;camera.Step(in,s);assert(camera.Target()==0);in.a=false;in.time+=20000000;assert(!camera.Step(in,s)&&s.worldDepth==-80);
 }
 for(int hz:{30,60,120}){
  Resize move;ResizeSizes s{1,2,20,15,3,2,-2};ResizeInput in;in.focused=true;in.time=1000000000;move.Step(in,s);in.leftClick=in.rightClick=true;
  for(int j=0;j<70;++j){in.time+=10000000;move.Step(in,s);}in.leftClick=in.rightClick=false;in.horizontalAxis=1;in.verticalAxis=1;
  for(int j=0;j<hz;++j){in.time+=1000000000/hz;move.Step(in,s);}assert(std::abs(s.worldX-3)<.0001f&&std::abs(s.worldY+1)<.0001f&&s.worldDepth==3);
  in.horizontalAxis=-1;in.verticalAxis=-1;for(int j=0;j<hz;++j){in.time+=1000000000/hz;move.Step(in,s);}assert(std::abs(s.worldX-2)<.0001f&&std::abs(s.worldY+2)<.0001f);
  in.horizontalAxis=NAN;in.verticalAxis=.19f;in.time+=20000000;assert(!move.Step(in,s));in.verticalAxis=1;in.time+=1000000000;assert(!move.Step(in,s));
  s.worldX=19.999f;s.worldY=-19.999f;in.horizontalAxis=1;in.verticalAxis=-1;in.time+=20000000;move.Step(in,s);assert(s.worldX==20&&s.worldY==-20);
  in.b=true;in.time+=20000000;assert(move.Step(in,s)&&move.Target()==0&&s.worldX==2&&s.worldY==-2&&s.worldDepth==3);
  in.b=false;in.time+=20000000;assert(!move.Step(in,s)&&s.worldX==2&&s.worldY==-2);
 }
 {
  Resize move;ResizeSizes s;ResizeInput in;in.focused=true;in.time=1000000000;
  const auto tick=[&]{in.time+=20000000;return move.Step(in,s);};
  tick();in.leftClick=in.rightClick=true;for(int j=0;j<35;++j)tick();
  assert(move.Target()==4);in.leftClick=in.rightClick=false;
  in.horizontalAxis=1;in.verticalAxis=-1;in.cameraAxis=-1;
  for(int j=0;j<25;++j)assert(tick());
  assert(std::abs(s.worldX-.5f)<.0001f&&std::abs(s.hudX-.5f)<.0001f);
  assert(std::abs(s.worldY+.5f)<.0001f&&std::abs(s.hudY+.35f)<.0001f);
  assert(std::abs(s.worldDepth-.5f)<.0001f&&std::abs(s.hudDistance-3.f)<.0001f);
  in.b=true;assert(tick()&&s.hudX==0&&s.hudY==.15f&&s.hudDistance==2.5f);
 }
 for(bool small:{true,false}){Resize all;ResizeSizes s;s.world=small?.02f:30.f;ResizeInput in;in.focused=in.tracked=true;in.time=1000000000;in.distance=small?1.f:.2f;all.Step(in,s);in.leftClick=in.rightClick=true;for(int j=0;j<70;++j){in.time+=10000000;all.Step(in,s);}in.leftClick=in.rightClick=false;in.leftGrip=in.rightGrip=1;in.time+=20000000;all.Step(in,s);in.distance=small?.12f:2.4f;in.time+=20000000;all.Step(in,s);assert(s.world==(small?.01f:32.f));assert(s.hud>=.25f&&s.hud<=12.f);}
 for(bool small:{true,false}){Resize all;ResizeSizes s;ResizeInput in;in.focused=in.tracked=true;in.time=1000000000;in.distance=small?2.4f:.12f;all.Step(in,s);in.leftClick=in.rightClick=true;for(int j=0;j<70;++j){in.time+=10000000;all.Step(in,s);}in.leftClick=in.rightClick=false;
  for(int grab=0;grab<2;++grab){in.leftGrip=in.rightGrip=0;in.time+=20000000;all.Step(in,s);in.distance=small?2.4f:.12f;in.leftGrip=in.rightGrip=1;in.time+=20000000;all.Step(in,s);in.distance=small?.12f:2.4f;in.time+=20000000;all.Step(in,s);}
  assert(s.world==(small?.01f:6.f)&&s.hud==2*s.world&&s.backgroundControls.enabled);
  assert(std::abs(s.background-20*s.world)<.0001f&&std::abs(s.height-15*s.world)<.0001f);}
Resize state;ResizeInput i;i.focused=true;i.tracked=true;i.distance=.4f;i.time=1000000000;ResizeSizes sizes;
 auto step=[&]{i.time+=20000000;return state.Step(i,sizes);};
 auto enter=[&]{i.leftClick=i.rightClick=false;step();i.leftClick=i.rightClick=true;for(unsigned n=0;n<35;++n)step();assert(state.Target()==4);i.leftClick=i.rightClick=false;step();i.y=true;step();i.y=false;step();assert(state.Target()==1);};
 sizes.hudYaw=20;sizes.hudPitch=15;sizes.hudRoll=10;
 enter();for(unsigned n=0;n<100;++n)step();assert(state.Target()==1);i.leftClick=i.rightClick=false;step();
 i.leftGrip=i.rightGrip=1;assert(!step());i.distance=.8f;assert(step()&&sizes.world==2);for(int n=0;n<100;++n)assert(step()&&sizes.world==2); // no frame-rate compounding
 i.tracked=false;assert(!step()&&sizes.world==2);i.tracked=true;i.distance=1.2f;assert(!step()&&sizes.world==2);i.distance=.6f;assert(step()&&sizes.world==1);
 i.y=true;step();assert(state.Target()==2);i.y=false;step();i.distance=1.2f;assert(step()&&sizes.hud==4);assert(sizes.world==1);
 i.horizontalAxis=1;i.verticalAxis=-1;i.cameraAxis=1;step();
 assert(sizes.hudX>0&&sizes.hudY<.15f&&sizes.hudDistance<2.5f&&sizes.worldX==0&&sizes.worldY==0&&sizes.worldDepth==0);
 i.horizontalAxis=i.verticalAxis=i.cameraAxis=0;
 i.x=true;step();assert(sizes.hudYaw==0&&sizes.hudPitch==0&&sizes.hudRoll==0);i.x=false;
 i.leftGrip=i.rightGrip=0;step();i.leftGrip=i.rightGrip=1;i.distance=1.2f;step();
 i.y=true;step();assert(state.Target()==3);i.y=false;step();i.distance=.6f;assert(step()&&sizes.background==10&&sizes.height==7.5f);
 assert(sizes.backgroundControls.enabled&&sizes.backgroundControls.distance==20.f);
 i.leftGrip=i.rightGrip=0;i.horizontalAxis=1;i.verticalAxis=-1;i.cameraAxis=1;
 assert(step()&&sizes.backgroundControls.x>0&&sizes.backgroundControls.y<0&&sizes.backgroundControls.distance<20.f);
 assert(sizes.worldX==0&&sizes.worldY==0&&sizes.worldDepth==0);
 i.horizontalAxis=i.verticalAxis=i.cameraAxis=0;
 i.b=true;assert(step()&&state.Target()==0&&sizes.world==1&&sizes.hud==2&&sizes.background==20&&sizes.height==15);
 assert(!sizes.backgroundControls.enabled&&sizes.backgroundControls.x==0&&sizes.backgroundControls.y==0&&sizes.backgroundControls.distance==20.f);
 assert(sizes.hudX==0&&sizes.hudY==.15f&&sizes.hudDistance==2.5f);
 assert(sizes.hudYaw==20&&sizes.hudPitch==15&&sizes.hudRoll==10);
 i.b=false;i.leftGrip=i.rightGrip=0;i.distance=.4f;enter();i.leftClick=i.rightClick=false;step();i.leftGrip=i.rightGrip=1;step();i.distance=.8f;step();assert(sizes.world==2);i.a=true;step();assert(state.Target()==0&&sizes.world==2);i.a=false;
 // Focus loss exits without jumping, rolling back accepted live work, or re-entering on held buttons.
 i.leftGrip=i.rightGrip=0;enter();i.focused=false;step();assert(state.Target()==0);i.focused=true;for(unsigned n=0;n<80;++n)step();assert(state.Target()==0);i.leftClick=i.rightClick=false;step();
 // Long frame gap breaks the grab and requires a new baseline.
 enter();i.leftClick=i.rightClick=false;step();i.leftGrip=i.rightGrip=1;i.distance=.4f;step();i.time+=1000000000;i.distance=1.2f;assert(!step());assert(sizes.world==2);
 i.distance=NAN;assert(!step());i.distance=.05f;assert(!step());i.distance=3;assert(!step());
 // Clamp world/HUD; proportional background must preserve its aspect at both limits.
 i.distance=.2f;step();i.distance=2.4f;step();assert(sizes.world==24);
 i.y=true;step();i.y=false;step();i.leftGrip=i.rightGrip=0;step();i.distance=.2f;i.leftGrip=i.rightGrip=1;step();i.distance=2.4f;step();assert(sizes.hud==12);
 i.y=true;step();i.y=false;step();i.leftGrip=i.rightGrip=0;step();i.distance=.2f;i.leftGrip=i.rightGrip=1;step();i.distance=2.4f;step();assert(sizes.background==200&&sizes.height==150);
 std::cout<<"Quest resize PASS: All default/common proportional clamp + camera near/far30/60/120Hz/deadzone/gap/cancel/profile depth; deliberate entry/hold latch, World/HUD/Background selection, two-grip ratio and no accumulation, aspect-preserving clamps, release/regrab, tracking/focus loss, long gap, invalid distance, accept and whole-session cancel.\n";
}
