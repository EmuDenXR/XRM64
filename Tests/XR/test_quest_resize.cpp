#include "../../Source/RMG/XR/QuestResize.hpp"
#include "../../Source/RMG/XR/QuestQuickSettings.hpp"
#include "../../Source/RMG/XR/FrameMeter.hpp"
#include <cassert>
#include <iostream>
static void testQuickMenu(bool battle){
 using namespace XR::quest;
 using M=QuickMenu;
 using E=M::Event;
 using State=M::SaveState;
 M m;
 QuickSettings live{1,true,2,true,2.f,1,1};
 ResizeSizes sizes;
 sizes.yaw=16;sizes.hudPitch=-3;
 sizes.backgroundControls.yaw=7;
 Controls c;c.active=true;
 const auto step=[&]{return m.Step(c,true,live,sizes,battle);};
 const auto release=[&]{c={};c.active=true;assert(step()==E::None);};
 const auto open=[&]{
  release();c.r=1;assert(step()==E::Open&&m.Battle()==battle);
  release();assert(m.Page()==M::MR&&m.Selected()==M::MixedReality&&!m.LayoutEdited());
 };
 const auto move=[&](float x,float y){
  c.lx=x;c.ly=y;const auto result=step();
  for(int n=0;n<12;++n)assert(step()==E::None);
  release();return result;
 };
 const auto down=[&](M::Row row){assert(move(0,-1)==E::None&&m.Selected()==row);};
 const auto up=[&](M::Row row){assert(move(0,1)==E::None&&m.Selected()==row);};
 const auto right=[&]{assert(move(1,0)==E::Preview);};
 const auto left=[&]{assert(move(-1,0)==E::Preview);};
 const auto tab=[&](M::Tab page,bool previous=false){
  c.x=previous;c.cUp=!previous; // physical X / Y
  for(int n=0;n<12;++n)assert(step()==E::None&&m.Page()==page&&m.Index()==0);
  release();
 };
 const auto nearValue=[](float a,float b){return std::abs(a-b)<.0001f;};

 // RT is reserved for gameplay outside edit mode. Held and conflicting inputs
 // must be released before the left stick or face buttons can act in the menu.
 c.r=.9f;assert(m.Step(c,false,live)==E::None&&!m.Active());
 assert(step()==E::None);
 for(int chord=0;chord<4;++chord){
  release();c.r=1;c.rightClick=chord==0;c.dpad=chord==1;
  c.l=chord==2?1.f:0.f;c.rightGrip=chord==3?1.f:0.f;
  assert(step()==E::None&&!m.Active());
  c={};c.active=true;c.r=1;assert(step()==E::None&&!m.Active());
 }
 release();c.r=.9f;c.a=true;c.ly=-1;
 assert(step()==E::Open&&m.Battle()==battle);
 for(int n=0;n<45;n++)assert(step()==E::None&&m.Selected()==M::MixedReality);
 release();c.x=c.cUp=true;assert(step()==E::None&&m.Page()==M::MR);release();
 assert(move(.24f,0)==E::None&&move(NAN,0)==E::None);
 const M::Row first[]={M::MixedReality,M::Window,M::Camera,M::Hud,M::Parallax,M::Overlay};
 const int rows[]={2,2,5,5,10,3};
 for(int i=0;i<M::TabCount;++i){
  assert(m.Page()==i&&m.Rows()==rows[i]&&m.Selected()==first[i]);
  up(M::SaveGame);assert(m.Index()==rows[i]&&move(-1,0)==E::None);
  down(first[i]);tab(M::Tab((i+1)%M::TabCount));
 }

 // Floating keeps the whole source image. MR and Native have independent visibility.
 assert(m.Preview().Hidden());
 right();assert(m.Preview().mr==2&&!m.Preview().Hidden());
 down(M::Backdrop);assert(move(1,0)==E::None&&!m.Preview().hideSky);
 up(M::MixedReality);right();assert(m.Preview().mr==0&&!m.Preview().Hidden());
 down(M::Backdrop);right();assert(m.Preview().hideSky&&m.Preview().hideBackdrop);
 up(M::MixedReality);left();left();assert(m.Preview().mr==1);
 down(M::Backdrop);left();assert(!m.Preview().Hidden()&&m.Preview().hideSky);
 tab(M::Display);tab(M::World);
 right();assert(!m.Preview().window&&m.Preview().camera==5);
 right();assert(m.Preview().camera==3);right();assert(m.Preview().camera==4);
 right();assert(m.Preview().camera==0);
 left();assert(m.Preview().camera==4);
 left();assert(m.Preview().camera==3);
 tab(M::Display,true);
 right();assert(m.Preview().window);
 down(M::Depth);right();assert(nearValue(m.Preview().depth,2.1f));
 for(int j=0;j<11;++j)right();
 assert(m.Preview().depth==3.f);
 for(int j=0;j<32;++j)left();
 assert(m.Preview().depth==0.f&&!m.LayoutEdited());

 tab(M::World);
 down(M::WorldSize);right();down(M::WorldX);left();down(M::WorldY);right();down(M::WorldZ);left();
 const auto& s=m.Layout();
 assert(m.LayoutEdited()&&nearValue(s.world,1.01f)&&nearValue(s.worldX,-.01f));
 assert(nearValue(s.worldY,.01f)&&nearValue(s.worldDepth,-.01f)&&s.yaw==16);
 tab(M::HUD);right();assert(!m.Preview().hudPlacement);
 down(M::HudSize);left();down(M::HudX);right();down(M::HudY);left();down(M::HudDistance);right();
 assert(nearValue(s.hud,1.99f)&&nearValue(s.hudX,.01f)&&nearValue(s.hudY,.14f));
 assert(nearValue(s.hudDistance,2.51f)&&s.hudPitch==-3&&nearValue(s.world,1.01f));
 tab(M::BackdropTab);right();assert(nearValue(m.Preview().parallax,1.1f));
 for(int i=0;i<21;++i)right();
 assert(nearValue(m.Preview().parallax,3));
 for(int i=0;i<32;++i)left();
 assert(m.Preview().parallax==0);
 down(M::Copies);left();assert(m.Preview().copies==0);
 for(int i=0;i<18;++i)right();
 assert(m.Preview().copies==16);
 down(M::Background);right();assert(!m.Preview().backgroundPlacement);
 const auto& bg=s.backgroundControls;
 down(M::Placement);right();assert(bg.enabled);left();assert(!bg.enabled);
 down(M::Width);right();assert(bg.enabled&&nearValue(s.background,20.01f));
 down(M::Height);left();down(M::OffsetX);right();down(M::OffsetY);left();down(M::Distance);right();
 assert(nearValue(s.height,14.99f)&&nearValue(bg.x,.01f)&&nearValue(bg.y,-.01f));
 assert(nearValue(bg.distance,20.01f)&&bg.yaw==7);
 down(M::ResetBackdrop);right();
 assert(bg.enabled&&bg.yaw==0&&bg.x==0&&bg.y==0&&bg.distance==20);
 assert(s.background==20&&s.height==15&&m.Preview().backgroundPlacement==1);
 assert(m.Preview().parallax==0&&m.Preview().copies==16&&nearValue(s.hud,1.99f));
 down(M::SaveGame);
 c.a=true;assert(step()==E::Save&&m.Status()==State::Pending);
 for(int j=0;j<30;++j)assert(step()==E::None);
 c.cUp=c.b=true;c.lx=1;assert(step()==E::None&&m.Page()==M::BackdropTab&&m.Active());
 c.cUp=c.b=false;c.lx=0;
 m.FinishSave(false);assert(step()==E::None&&m.Status()==State::Failed);
 release();c.a=c.b=true;assert(step()==E::Cancel&&!m.Active());
 const auto restored=m.Preview();
 assert(restored.mr==1&&restored.hideBackdrop&&!restored.hideSky&&restored.camera==2&&restored.window);
 assert(restored.depth==2&&restored.hudPlacement==1&&restored.backgroundPlacement==1);
 assert(restored.parallax==1&&restored.copies==0&&s.world==1&&s.hud==2);
 assert(s.worldX==0&&s.worldY==0&&s.worldDepth==0&&s.hudX==0&&s.hudY==.15f&&s.hudDistance==2.5f);
 assert(!bg.enabled&&bg.yaw==7);

 // A on a regular row changes this session. Losing focus rolls back a preview.
 open();left();c.a=true;assert(step()==E::Apply&&!m.Active()&&m.Preview().mr==0);
 open();left();c.active=false;assert(step()==E::Cancel&&m.Preview().mr==1);

 // Retry saves the same edits. A held through completion cannot close the
 // panel. Further changes followed by B restore the most recent save.
 open();tab(M::Performance,true);tab(M::BackdropTab,true);right();down(M::Copies);right();
 tab(M::Performance);tab(M::MR);left();tab(M::Display);tab(M::World);down(M::WorldSize);right();
 up(M::Camera);up(M::SaveGame);c.a=true;assert(step()==E::Save);
 m.FinishSave(false);assert(step()==E::None&&m.Status()==State::Failed&&m.LayoutEdited());
 release();c.a=true;assert(step()==E::Save&&m.Status()==State::Pending);
 m.FinishSave(true);
 assert(m.Status()==State::Saved&&m.Active()&&step()==E::None&&!m.LayoutEdited());
 release();down(M::Camera);down(M::WorldSize);right();
 assert(m.Status()==State::Idle&&nearValue(s.world,1.02f));
 tab(M::HUD);tab(M::BackdropTab);right();tab(M::Performance);tab(M::MR);right();
 c.b=true;assert(step()==E::Cancel&&m.Preview().mr==0);
 assert(nearValue(m.Preview().parallax,1.1f)&&m.Preview().copies==1&&nearValue(s.world,1.01f));

 open();tab(M::Performance,true);
 left();assert(m.Preview().performance.overlay==3);
 down(M::GameRate);assert(move(1,0)==E::None);
 down(M::Culling);assert(move(1,0)==E::None);
 assert(!m.Visible(M::Interpolation));down(M::SaveGame);assert(move(1,0)==E::None);
 c.b=true;assert(step()==E::Cancel && m.Preview().performance.overlay==0);
 // DK64 exposes a live culling mode even with no guest FPS or scenes.
 live.performance={0,-2,1,-2};
 open();tab(M::Performance,true);
 assert(m.Rows()==3 && m.Item(2)==M::Culling && m.Editable(M::Culling));
 assert(!m.Editable(M::GameRate) && !m.Visible(M::Scenes));
 down(M::GameRate);down(M::Culling);
 m.SyncPerformance({2,-2,2,-2});
 assert(m.Preview().performance.overlay==2 && m.Preview().performance.culling==2);
 right();assert(m.Preview().performance.culling==0);
 m.SyncPerformance({1,-2,2,-2});
 assert(m.Preview().performance.overlay==1 && m.Preview().performance.culling==0);
 c.b=true;assert(step()==E::Cancel && m.Preview().performance.culling==2 &&
                 m.Preview().performance.overlay==1);
 live.performance={0,-1,1,0,0};
 open();tab(M::Performance,true);right();
 down(M::GameRate);right();assert(m.Preview().performance.game==60);
 down(M::Culling);right();assert(m.Preview().performance.culling==2);
 if constexpr(RMGVRFixes::DeveloperInterpolation){
    down(M::Interpolation);left();assert(m.Preview().performance.interpolation==-1);
 } else {
    assert(!m.Visible(M::Interpolation)&&!m.Editable(M::Interpolation));
    assert(m.Rows()==4 && m.Item(3)==M::Scenes && m.Item(4)==M::SaveGame);
 }
 down(M::Scenes);right();assert(m.Preview().performance.scenes==1);
 down(M::SaveGame);c.a=true;assert(step()==E::Save);m.FinishSave(true);release();
 down(M::Overlay);right();down(M::GameRate);right();
 c.b=true;assert(step()==E::Cancel && m.Preview().performance.overlay==1 &&
    m.Preview().performance.game==60 && m.Preview().performance.culling==2 &&
    m.Preview().performance.interpolation==(RMGVRFixes::DeveloperInterpolation?-1:0) && m.Preview().performance.scenes==1);
 live.performance.game=0;
 open();tab(M::Performance,true);up(M::SaveGame);up(M::Scenes);
 assert(move(1,0)==E::None);c.b=true;assert(step()==E::Cancel);
}
static void testFrameMeter(){
 // Session 16, DK64 game bits 12, low two bits are the live override.
 for(int mode : {0,1,2}) {
    assert(rmgxr_visibility_selection(16u|12u|3u,mode)==mode);
    assert(rmgxr_visibility_selection(16u|12u|unsigned(mode),0)==mode);
    assert(rmgxr_visibility_selection(16u|3u,mode)==-1);
 }
 assert(rmgxr_dk64_visibility_tier(0,0,0)==-1);
 assert(rmgxr_dk64_visibility_tier(1,0,0)==0);
 assert(rmgxr_dk64_visibility_tier(1,1,0)==-2);
 assert(rmgxr_dk64_visibility_tier(1,1,1)==3);
 using XR::quest::FrameMeter;
 uint32_t origin=0;
 assert(!rmgxr_vi_flip(&origin,0x10000,2));
 assert(!rmgxr_vi_flip(&origin,0x10000+640,2));
 assert(!rmgxr_vi_flip(&origin,0,0));
 assert(rmgxr_vi_flip(&origin,0x50000,2));
 FrameMeter meter;
 rmgxr_frame_stats sample{0,0,-1,1,3,0};
 assert(meter.Tick(0,sample,true,0,0));
 for(unsigned n=1;n<=120;++n){
    const bool swap=(n%4==0);
    if(n%2==0){
        ++sample.vi;
        sample.flips+=rmgxr_vi_flip(&origin,((n/4)%2)?0x10000:0x50000,2);
    }
    meter.Tick(1000.*n/120.,sample,swap,n*3/4,n/2);
 }
 assert(meter.display.game==30 && meter.display.vr==30 && meter.display.xr==90);
 assert(meter.display.vi==60 && meter.display.generated==60 && meter.display.peak==33);
 sample.timing=1;
 for(unsigned i=1;i<=60;++i){
     ++sample.vi;++sample.flips;
     meter.Tick(1000.+i*1000./60.,sample,true,90+i*2,60);
 }
 assert(meter.display.game==60 && meter.display.xr==120 && meter.display.generated==0);
 assert(meter.display.timing==1 && meter.display.tier==3);
 assert(meter.Tick(6000,sample,false,500,60) && meter.display.game==-1);
}
int main(){using namespace XR::quest;
 testFrameMeter();
 testQuickMenu(false);
 testQuickMenu(true);
 std::cout<<"Quest VR settings PASS. Field and Battle tabs, camera routing, sky, placement, retry, save and undo.\n";
 // Saving is a one-frame event, distinct from just closing the editor.
 for(int exit=0;exit<5;++exit){
  Resize r;ResizeSizes s;ResizeInput i;i.focused=true;i.time=1000000000;
  const auto tick=[&]{i.time+=20000000;r.Step(i,s);};
  i.a=exit==4;tick();i.leftClick=i.rightClick=true;
  for(int j=0;j<35;++j)tick();
  assert(r.Target()==4&&!r.Confirmed());
  i.leftClick=i.rightClick=false;tick();
  if(exit==3){i.leftClick=i.rightClick=true;for(int j=0;j<35;++j)tick();}
  else {i.focused=exit!=2;i.a=true;i.b=exit==1;tick();}
  assert(r.Confirmed()==(exit==0));
  assert(r.Target()==(exit==4?4:0));
  tick();assert(!r.Confirmed());
 }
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
  Resize all;ResizeSizes s{1,2,20,15,3};s.backgroundControls.enabled=true;ResizeInput input;input.focused=input.tracked=true;input.time=1000000000;input.distance=.4f;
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
  // Separate mode retains its original behaviour of enabling the panel.
  in.leftTrigger=1;in.time+=20000000;all.Step(in,s);assert(!all.Linked());
  for(int grab=0;grab<2;++grab){in.leftGrip=in.rightGrip=0;in.time+=20000000;all.Step(in,s);in.distance=small?2.4f:.12f;in.leftGrip=in.rightGrip=1;in.time+=20000000;all.Step(in,s);in.distance=small?.12f:2.4f;in.time+=20000000;all.Step(in,s);}
  assert(s.world==(small?.01f:6.f)&&s.hud==2*s.world&&s.backgroundControls.enabled);
  assert(std::abs(s.background-20*s.world)<.0001f&&std::abs(s.height-15*s.world)<.0001f);}
{
  Resize edit;ResizeSizes s;ResizeInput in;in.focused=true;in.time=1000000000;
  const auto tick=[&]{in.time+=20000000;return edit.Step(in,s);};
  in.leftTrigger=1;tick();in.leftClick=in.rightClick=true;for(int n=0;n<36;++n)tick();
  in.leftClick=in.rightClick=false;tick();assert(edit.Linked());
  in.leftTrigger=0;tick();in.leftGrip=1;in.leftTrigger=1;tick();assert(edit.Linked());
  in.leftGrip=0;tick();assert(edit.Linked());
  in.leftTrigger=0;tick();in.leftTrigger=1;tick();assert(!edit.Linked());
  tick();assert(!edit.Linked());in.leftTrigger=0;tick();in.leftTrigger=1;tick();assert(edit.Linked());
  in.leftTrigger=0;in.horizontalAxis=1;tick();assert(!s.backgroundControls.enabled);
  in.horizontalAxis=0;s.background=200;s.height=150;
  in.tracked=true;in.leftGrip=in.rightGrip=1;in.distance=.4f;tick();in.distance=.8f;tick();
  assert(s.world==2&&s.hud==4&&s.background==200&&s.height==150&&!s.backgroundControls.enabled);
  in.leftGrip=in.rightGrip=0;in.horizontalAxis=1;
  s.backgroundControls.enabled=true;s.backgroundControls.x=20;
  const auto old=s;tick();assert(s.worldX==old.worldX&&s.hudX==old.hudX&&s.backgroundControls.x==20);
 }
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
