#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace XR::quest {
inline constexpr float PanelMinSize=.01f;
inline constexpr float PanelOffsetLimit=20.f;
inline constexpr float PanelDepthLimit=200.f;
struct BackgroundControls {
 float x=0,y=0,distance=20;
 bool enabled=false;
 float yaw=0,pitch=0,roll=0;
};
struct ResizeSizes {
 float world=1,hud=2,background=20,height=15,worldDepth=0,worldX=0,worldY=0,yaw=0,pitch=0,roll=0;
 float hudX=0,hudY=.15f,hudDistance=2.5f;
 float hudYaw=0,hudPitch=0,hudRoll=0;
 BackgroundControls backgroundControls{};
};
struct ResizeInput {bool focused=false,leftClick=false,rightClick=false,a=false,b=false,x=false,y=false,tracked=false;float leftGrip=0,rightGrip=0,distance=0,cameraAxis=0;std::int64_t time=0;float horizontalAxis=0,verticalAxis=0;};
// Session-only editing. No disk writes, game input or OpenXR ownership here.
class Resize {
 int target=0;bool chordArmed=false,drag=false,gripLocked=false,previousA=false,previousB=false,previousX=false,previousY=false;
 std::int64_t chordStart=0,lastTime=0;float startDistance=0;ResizeSizes entry{},grab{};
public:
 int Target()const{return target;}
 bool Dragging()const{return drag;}
 bool GripLocked()const{return gripLocked;}
 void Reset(){target=0;drag=false;gripLocked=false;chordArmed=false;chordStart=lastTime=0;previousA=previousB=previousX=previousY=false;}
 bool Step(const ResizeInput&i,ResizeSizes&sizes){
  if(!i.focused||i.time<=0){Reset();return false;}
  const bool a=i.a&&!previousA,b=i.b&&!previousB,x=i.x&&!previousX,y=i.y&&!previousY;
  previousA=i.a;previousB=i.b;previousX=i.x;previousY=i.y;
  if(i.leftGrip<.65f&&i.rightGrip<.65f)gripLocked=false;
  const auto elapsed=lastTime?i.time-lastTime:0;
  const bool gap=lastTime&&(i.time<=lastTime||i.time-lastTime>250000000);lastTime=i.time;
  const float dt=gap?0.f:std::clamp(float(elapsed)*1e-9f,0.f,.1f);
  if(gap){drag=false;chordStart=0;chordArmed=false;}
  if(!i.leftClick&&!i.rightClick){chordArmed=true;chordStart=0;}
  if(chordArmed&&i.leftClick&&i.rightClick){
   if(!chordStart)chordStart=i.time;
   if(i.time-chordStart>=650000000){target=target?0:4;entry=sizes;drag=false;gripLocked=false;chordArmed=false;chordStart=0;return false;}
  }else chordStart=0;
  if(!target)return false;
  if(b){sizes=entry;target=0;drag=false;return true;}
  if(a){target=0;drag=false;return false;}
  if(y){target=target%4+1;drag=false;}
  if(x){
   const ResizeSizes defaults;
   if(target==4){const bool enabled=sizes.backgroundControls.enabled;sizes=defaults;sizes.backgroundControls.enabled=enabled;}
   if(target==1){
    sizes.world=defaults.world;sizes.worldX=defaults.worldX;sizes.worldY=defaults.worldY;
    sizes.worldDepth=defaults.worldDepth;sizes.yaw=defaults.yaw;sizes.pitch=defaults.pitch;sizes.roll=defaults.roll;
   }
   if(target==2){
    sizes.hud=defaults.hud;sizes.hudX=defaults.hudX;sizes.hudY=defaults.hudY;sizes.hudDistance=defaults.hudDistance;
    sizes.hudYaw=defaults.hudYaw;sizes.hudPitch=defaults.hudPitch;sizes.hudRoll=defaults.hudRoll;
   }
   if(target==3){
    sizes.background=defaults.background;sizes.height=defaults.height;
    sizes.backgroundControls=defaults.backgroundControls;sizes.backgroundControls.enabled=true;
   }
   drag=false;gripLocked=true;return true;
  }
  if(i.x||gripLocked)return false;
  bool moved=false;
  const auto translate=[&](float input,float&value,float low,float high){
   if(!std::isfinite(input)||std::abs(input)<=.2f||dt<=0)return;
   const float axis=std::copysign((std::min(1.f,std::abs(input))-.2f)/.8f,input);
   const float next=std::clamp(value+axis*dt,low,high);moved|=next!=value;value=next;
  };
  if(target==2||target==4){
   translate(i.horizontalAxis,sizes.hudX,-PanelOffsetLimit,PanelOffsetLimit);
   translate(i.verticalAxis,sizes.hudY,-PanelOffsetLimit,PanelOffsetLimit);
   translate(-i.cameraAxis,sizes.hudDistance,-PanelDepthLimit,PanelDepthLimit);
  }
  if(target==3||target==4){
   auto&background=sizes.backgroundControls;
   bool backgroundMoved=moved;
   moved=false;
   translate(i.horizontalAxis,background.x,-PanelOffsetLimit,PanelOffsetLimit);
   translate(i.verticalAxis,background.y,-PanelOffsetLimit,PanelOffsetLimit);
   translate(-i.cameraAxis,background.distance,-PanelDepthLimit,PanelDepthLimit);
   if(moved)background.enabled=true;
   moved|=backgroundMoved;
  }
  if(target==1||target==4){
   translate(i.horizontalAxis,sizes.worldX,-20.f,20.f);
   translate(i.verticalAxis,sizes.worldY,-20.f,20.f);
   translate(-i.cameraAxis,sizes.worldDepth,-80.f,80.f);
  }
  if(!i.tracked||!std::isfinite(i.distance)||i.distance<.12f||i.distance>2.5f||
     !std::isfinite(i.leftGrip)||!std::isfinite(i.rightGrip)||i.leftGrip<.65f||i.rightGrip<.65f){drag=false;return moved;}
  if(!drag){drag=true;startDistance=i.distance;grab=sizes;return moved;}
  const float factor=i.distance/startDistance;
  if(target==1)sizes.world=std::clamp(grab.world*factor,.01f,32.f);
  if(target==2)sizes.hud=std::clamp(grab.hud*factor,PanelMinSize,12.f);
  const float backgroundMin=std::max(PanelMinSize/grab.background,PanelMinSize/grab.height);
  const float backgroundMax=std::min(200.f/grab.background,150.f/grab.height);
  if(target==3){
   const float f=std::clamp(factor,backgroundMin,backgroundMax);
   const float width=grab.background*f,height=grab.height*f;
   if(width!=sizes.background||height!=sizes.height)sizes.backgroundControls.enabled=true;
   sizes.background=width;sizes.height=height;
  }
  if(target==4){
   const float low=std::max({.01f/grab.world,PanelMinSize/grab.hud,backgroundMin});
   const float high=std::min({32.f/grab.world,12.f/grab.hud,backgroundMax});
   const float f=std::clamp(factor,low,high);
   if(sizes.world!=grab.world*f)sizes.backgroundControls.enabled=true;
   sizes.world=grab.world*f;sizes.hud=grab.hud*f;
   sizes.background=grab.background*f;sizes.height=grab.height*f;
  }
  return true;
 }
};
}
