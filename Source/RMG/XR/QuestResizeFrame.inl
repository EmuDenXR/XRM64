// Session/GL owner only. Pose locations use the same predicted display time
// as the frame; UI persistence consumes a separate synchronized snapshot.
void UpdateQuestSizing(XrTime time){
 const auto&c=questActions.Raw();quest::ResizeInput i;
 if(questDpadToggle.Step(c,questActions.RightClickDown(),sessionRunning&&sessionState==XR_SESSION_STATE_FOCUSED&&CoreXRInputEnabled(),questResize.Target()!=0,time)){const bool dpad=questActions.ToggleDpad();LogInfo(std::string("1.11M QUEST-STICK mode=")+(dpad?"D-PAD":"ANALOG")+"; neutral double left-click");}
 if(questControlsReset.Step(c,questActions.RightClickDown(),sessionRunning&&sessionState==XR_SESSION_STATE_FOCUSED&&CoreXRInputEnabled(),questResize.Target()!=0,time)){XR::RequestControlsReset();LogInfo("1.11L QUEST-RESET neutral left stick click held1s; one request per release");}
 i.focused=!resizePanelFailed&&sessionRunning&&sessionState==XR_SESSION_STATE_FOCUSED&&c.active;
 i.leftClick=c.dpad;i.rightClick=questActions.RightClickDown();i.a=c.a;i.b=c.b;i.x=c.x;i.y=c.cUp;i.leftGrip=c.l;i.rightGrip=c.rightGrip;i.time=time;i.cameraAxis=c.ry;i.horizontalAxis=c.lx;i.verticalAxis=c.ly;
 std::lock_guard<std::mutex>lock(g_questSizingMutex);
 const auto epoch=g_questSizingEpoch.load();
 if(epoch!=questSizingEpoch){questSizingEpoch=epoch;questResize.Reset();questHudGrab.Reset();questBackgroundGrab.Reset();}
 quest::ResizeSizes sizes{g_liveWorldScale.load(),g_liveHudWidth.load(),g_liveBackgroundWidth.load(),g_liveBackgroundHeight.load(),g_liveWorldDepth.load(),g_liveWorldX.load(),g_liveWorldY.load(),g_liveWorldYaw.load(),g_liveWorldPitch.load(),g_liveWorldRoll.load(),g_liveHudOffsetX.load(),g_liveHudOffsetY.load(),g_liveHudDistance.load(),g_liveHudRotation[0],g_liveHudRotation[1],g_liveHudRotation[2]};
 sizes.backgroundControls={g_liveBackgroundX.load(),g_liveBackgroundY.load(),g_liveBackgroundDistance.load(),g_liveBackgroundEnabled.load()!=0,
                           g_liveBackgroundRotation[0],g_liveBackgroundRotation[1],g_liveBackgroundRotation[2]};
 const auto before=questResize.Target();
 const bool gripping=i.leftGrip>=.65f||i.rightGrip>=.65f;
 std::array<XrPosef,2> hands{};std::array<bool,2> valid{};
 if(i.focused&&before&&gripping){
  for(unsigned h=0;h<2;++h)if((h==0?i.leftGrip:i.rightGrip)>=.65f)valid[h]=questActions.HandPose(h,localSpace,time,hands[h]);
  if(valid[0]&&valid[1]){
   const auto a=hands[0].position,b=hands[1].position;
   i.distance=std::hypot(a.x-b.x,a.y-b.y,a.z-b.z);
   i.tracked=std::isfinite(i.distance);
  }
 }
 questHandsTracked=i.tracked;
 if(before&&gripping)i.cameraAxis=i.horizontalAxis=i.verticalAxis=0;
 bool changed=questResize.Step(i,sizes);
 const int target=questResize.Target();
 const bool canGrab=i.focused&&!i.x&&!questResize.GripLocked();
 const auto locateHead=[&](XrPosef& anchor){
  if(!viewSpace||!localSpace)return false;
  XrSpaceLocation head{XR_TYPE_SPACE_LOCATION};
  const auto required=XR_SPACE_LOCATION_POSITION_VALID_BIT|XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
  if(!XR_SUCCEEDED(xrLocateSpace(viewSpace,localSpace,time,&head))||(head.locationFlags&required)!=required)return false;
  anchor=head.pose;
  return true;
 };
 changed=questWorldGrab.Step(canGrab&&nativeAnchorValid?target:0,i.leftGrip,i.rightGrip,valid,hands,nativeAnchor,sizes,time)||changed;
 if(canGrab&&(target==2||target==4)&&gripping){
  const bool roomFixed=g_liveHudPlacement.load()==1&&nativeAnchorValid;
  XrPosef anchor=nativeAnchor;
  const bool anchorValid=roomFixed||locateHead(anchor);
  changed=questHudGrab.Step(i,anchorValid,roomFixed,anchor,valid,hands,sizes,target==4)||changed;
 }else questHudGrab.Reset();
 if(canGrab&&(target==3||target==4)&&gripping){
  const bool fixed=g_liveBackgroundPlacement.load()==1&&nativeAnchorValid;
  XrPosef anchor=nativeAnchor;
  const bool anchorValid=fixed||locateHead(anchor);
  auto& background=sizes.backgroundControls;
  quest::ResizeSizes panel;
  panel.hud=sizes.background;
  panel.hudX=background.x;panel.hudY=background.y;panel.hudDistance=background.distance;
  panel.hudYaw=background.yaw;panel.hudPitch=background.pitch;panel.hudRoll=background.roll;
  if(questBackgroundGrab.Step(i,anchorValid,fixed,anchor,valid,hands,panel,target==4,true)){
   background={panel.hudX,panel.hudY,panel.hudDistance,true,panel.hudYaw,panel.hudPitch,panel.hudRoll};
   changed=true;
  }
 }else questBackgroundGrab.Reset();
 questActions.SetEditing(target!=0);
 if(changed){
  g_liveWorldScale.store(sizes.world);g_liveHudWidth.store(sizes.hud);g_liveBackgroundWidth.store(sizes.background);g_liveBackgroundHeight.store(sizes.height);g_liveWorldDepth.store(sizes.worldDepth);g_liveWorldX.store(sizes.worldX);g_liveWorldY.store(sizes.worldY);g_liveWorldYaw=sizes.yaw;g_liveWorldPitch=sizes.pitch;g_liveWorldRoll=sizes.roll;
  g_liveHudOffsetX.store(sizes.hudX);g_liveHudOffsetY.store(sizes.hudY);g_liveHudDistance.store(sizes.hudDistance);
  const auto& background=sizes.backgroundControls;
  g_liveBackgroundX.store(background.x);g_liveBackgroundY.store(background.y);g_liveBackgroundDistance.store(background.distance);
  g_liveBackgroundEnabled.store(background.enabled);
  g_liveBackgroundRotation={background.yaw,background.pitch,background.roll};
  g_liveHudRotation={sizes.hudYaw,sizes.hudPitch,sizes.hudRoll};
 }
 directHudRotation=g_liveHudRotation;
 directBackgroundRotation=g_liveBackgroundRotation;
 if(changed||target!=0||before){
  const auto& background=sizes.backgroundControls;
  g_questSizing={sizes.world,sizes.hud,sizes.background,sizes.height,++questSizingRevision,target,questResize.Dragging(),sizes.worldDepth,sizes.worldX,sizes.worldY,sizes.yaw,sizes.pitch,sizes.roll,sizes.hudX,sizes.hudY,sizes.hudDistance,
                background.x,background.y,background.distance,background.enabled};}
 if(before!=target)LogInfo("QUEST-GRAB target="+std::to_string(target)+" (0=play,1=world,2=HUD,3=background,4=all default)");
}
#include "QuestResizePanel.inl"
