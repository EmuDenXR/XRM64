#pragma once
#include "QuestResize.hpp"
#include "NativeCameraProjection.hpp"
namespace XR::quest {
inline bool TwoHandPose(XrPosef& left,XrPosef right){
 using namespace rmgxr::projection;
 if(!Normalize(left.orientation)||!Normalize(right.orientation))return false;
 const auto a=left.orientation,b=right.orientation;
 const float sign=a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w<0?-1.f:1.f;
 left.orientation={a.x+sign*b.x,a.y+sign*b.y,a.z+sign*b.z,a.w+sign*b.w};
 left.position={(left.position.x+right.position.x)*.5f,
                (left.position.y+right.position.y)*.5f,
                (left.position.z+right.position.z)*.5f};
 return Normalize(left.orientation);
}

inline rmgxr::projection::Matrix PlaceHeld(const XrPosef& grip,rmgxr::projection::Matrix relative,float scale){
 using namespace rmgxr::projection;
 for(unsigned axis=12;axis<15;++axis)relative[axis]*=scale;
 return Multiply(PoseMatrix(grip),relative);
}

class WorldGrab {
 int hand=-1,target=0;std::int64_t lastTime=0;
 rmgxr::projection::Matrix initialInverse{},initialWorld{},anchorMatrix{};XrQuaternionf initialRotation{};float initialScale=1;
public:
 bool Step(int layer,float left,float right,const std::array<bool,2>&valid,const std::array<XrPosef,2>&poses,const XrPosef&anchor,ResizeSizes&s,std::int64_t time=0){
  using namespace rmgxr::projection;
  const bool l=std::isfinite(left)&&left>=.65f,r=std::isfinite(right)&&right>=.65f;
  const int selected=l&&r?2:l?0:r?1:-1;
  const bool gap=time&&lastTime&&(time<=lastTime||time-lastTime>250000000);lastTime=time;
  if((layer!=1&&layer!=4)||selected<0||(selected==2?(!valid[0]||!valid[1]):!valid[selected])||gap){hand=-1;return false;}
  auto pose=poses[selected==2?0:selected];auto origin=anchor;
  const bool validGrip=selected==2?TwoHandPose(pose,poses[1]):Normalize(pose.orientation);
  if(!validGrip||!Normalize(origin.orientation)||!std::isfinite(pose.position.x)||!std::isfinite(pose.position.y)||!std::isfinite(pose.position.z)){hand=-1;return false;}
  const auto anchorNow=PoseMatrix(origin);
  if(hand!=selected||target!=layer||anchorNow!=anchorMatrix){
   hand=selected;target=layer;anchorMatrix=anchorNow;initialInverse=InversePose(pose);initialRotation=pose.orientation;initialScale=s.world;
   initialWorld=PoseMatrix(PlaceWorld(origin,{s.world,s.worldX,s.worldY,s.worldDepth,s.yaw,s.pitch,s.roll}));return false;
  }
  if(selected!=2)pose.orientation=initialRotation; // One hand translates only.
  const auto relative=Multiply(initialInverse,initialWorld);
  const auto placed=Multiply(InversePose(origin),PlaceHeld(pose,relative,selected==2?s.world/initialScale:1.f));
  for(float v:placed)if(!std::isfinite(v)){hand=-1;return false;}
  const auto angles=WorldAngles(placed);
  s.worldX=std::clamp(placed[12],-20.f,20.f);s.worldY=std::clamp(placed[13],-20.f,20.f);
  s.worldDepth=std::clamp(-placed[14]-(1.f-s.world),-80.f,80.f);
  s.yaw=angles[0];s.pitch=angles[1];s.roll=angles[2];return true;
 }
};

class HudGrab {
 int hand=-1;
 bool fixedInRoom=false;
 bool groupedGrab=false;
 std::int64_t lastTime=0;
 rmgxr::projection::Matrix anchorMatrix{};
 rmgxr::projection::Matrix initialPanelInGrip{};
 XrVector3f initialHand{},initialPanel{};
 float initialWidth=1,translationGain=1,depthGain=1,backgroundSpan=0;
 std::int64_t lastBackgroundPinch=0;
public:
 void Reset(){hand=-1;lastTime=0;}
 bool Step(const ResizeInput& input,bool anchorValid,bool fixed,const XrPosef& anchor,
           const std::array<bool,2>& valid,const std::array<XrPosef,2>& poses,ResizeSizes& sizes,bool grouped=false,
           bool distantPanel=false){
  using namespace rmgxr::projection;
  const bool left=input.leftGrip>=.65f,right=input.rightGrip>=.65f;
  const int selected=left&&right?2:left?0:right?1:-1;
  const auto elapsed=input.time-lastTime;
  const bool gap=lastTime&&(elapsed<=0||elapsed>250000000);
  lastTime=input.time;
  if(!anchorValid||selected<0||(selected==2?(!valid[0]||!valid[1]):!valid[selected])||gap){
   hand=-1;
   return false;
  }
  const auto origin=PoseMatrix(anchor);
  const auto inverse=InversePose(anchor);
  auto grip=poses[selected==2?0:selected];
  if(selected==2&&!TwoHandPose(grip,poses[1])){hand=-1;return false;}
  const auto point=grip.position;
  const XrVector3f local{
   inverse[0]*point.x+inverse[4]*point.y+inverse[8]*point.z+inverse[12],
   inverse[1]*point.x+inverse[5]*point.y+inverse[9]*point.z+inverse[13],
   inverse[2]*point.x+inverse[6]*point.y+inverse[10]*point.z+inverse[14]};
  if(!std::isfinite(local.x)||!std::isfinite(local.y)||!std::isfinite(local.z)){
   hand=-1;
   return false;
  }
  const bool independentBackground=distantPanel&&!grouped;
  const bool backgroundPair=independentBackground&&selected==2;
  const auto& a=poses[0].position;
  const auto& b=poses[1].position;
  const float span=backgroundPair?std::hypot(a.x-b.x,a.y-b.y,a.z-b.z):0.f;
  if(selected!=hand||grouped!=groupedGrab||fixed!=fixedInRoom||(fixed&&origin!=anchorMatrix)){
   hand=selected;groupedGrab=grouped;fixedInRoom=fixed;anchorMatrix=origin;initialHand=local;
   initialPanel={sizes.hudX,sizes.hudY,-sizes.hudDistance};initialWidth=sizes.hud;
   translationGain=independentBackground?std::clamp(std::hypot(initialPanel.x,initialPanel.y,initialPanel.z)/2.f,1.f,20.f):1.f;
   // A half-metre pull can bring a distant backdrop to the anchor in one grab.
   depthGain=independentBackground?std::max(1.f,std::abs(initialPanel.z)/.5f):1.f;
   backgroundSpan=span;lastBackgroundPinch=0;
   if(selected==2){
    const XrPosef panel{WorldRotation(sizes.hudYaw,sizes.hudPitch,sizes.hudRoll),initialPanel};
    initialPanelInGrip=Multiply(InversePose(grip),Multiply(origin,PoseMatrix(panel)));
   }
   return false;
  }
  if(backgroundPair){
   constexpr float spanTolerance=.005f;
   constexpr std::int64_t settleTime=60000000;
   if(std::abs(span-backgroundSpan)>=spanTolerance){
    backgroundSpan=span;
    lastBackgroundPinch=input.time;
   }
   if(lastBackgroundPinch&&input.time-lastBackgroundPinch<=settleTime){
    // Hold the displayed depth during a pinch and resume the pull from here.
    initialHand.z=local.z;
    initialPanel.z=-sizes.hudDistance;
   }
  }
  XrVector3f panel{initialPanel.x+(local.x-initialHand.x)*translationGain,
                  initialPanel.y+(local.y-initialHand.y)*translationGain,
                  initialPanel.z+(local.z-initialHand.z)*depthGain};
  bool rotated=false;
  if(selected==2){
   const auto placed=Multiply(inverse,PlaceHeld(grip,initialPanelInGrip,grouped?sizes.hud/initialWidth:1.f));
   if(grouped)panel={placed[12],placed[13],placed[14]};
   const auto angles=WorldAngles(placed);
   rotated=angles[0]!=sizes.hudYaw||angles[1]!=sizes.hudPitch||angles[2]!=sizes.hudRoll;
   sizes.hudYaw=angles[0];sizes.hudPitch=angles[1];sizes.hudRoll=angles[2];
  }
  const float x=std::clamp(panel.x,-PanelOffsetLimit,PanelOffsetLimit);
  const float y=std::clamp(panel.y,-PanelOffsetLimit,PanelOffsetLimit);
  const float distance=std::clamp(-panel.z,-PanelDepthLimit,PanelDepthLimit);
  const bool changed=rotated||x!=sizes.hudX||y!=sizes.hudY||distance!=sizes.hudDistance;
  sizes.hudX=x;sizes.hudY=y;sizes.hudDistance=distance;
  return changed;
 }
};
}
