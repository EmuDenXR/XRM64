// Session/GL owner only. Pose locations use the same predicted display time
// as the frame; UI persistence consumes a separate synchronized snapshot.
void UpdateQuestSizing(XrTime time,bool battle=false){
 const auto&c=questActions.Raw();quest::ResizeInput i;
 const bool quick=quickMenu.Active();
 if(questDpadToggle.Step(c,questActions.RightClickDown(),sessionRunning&&sessionState==XR_SESSION_STATE_FOCUSED&&CoreXRInputEnabled(),questResize.Target()!=0,time)){const bool dpad=questActions.ToggleDpad();LogInfo(std::string("1.11M QUEST-STICK mode=")+(dpad?"D-PAD":"ANALOG")+"; neutral double left-click");}
 if(questControlsReset.Step(c,questActions.RightClickDown(),sessionRunning&&sessionState==XR_SESSION_STATE_FOCUSED&&CoreXRInputEnabled(),questResize.Target()!=0,time)){XR::RequestControlsReset();LogInfo("1.11L QUEST-RESET neutral left stick click held1s; one request per release");}
 i.focused=!quick&&!resizePanelFailed&&sessionRunning&&sessionState==XR_SESSION_STATE_FOCUSED&&c.active;
 i.leftTrigger=c.z;
 i.leftClick=c.dpad;i.rightClick=questActions.RightClickDown();i.a=c.a;i.b=c.b;i.x=c.x;i.y=c.cUp;i.leftGrip=c.l;i.rightGrip=c.rightGrip;i.time=time;i.cameraAxis=c.ry;i.horizontalAxis=c.lx;i.verticalAxis=c.ly;
 std::lock_guard<std::mutex>lock(g_questSizingMutex);
 const auto epoch=g_questSizingEpoch.load();
 auto sizes=QuestFieldSizesLocked();
 const auto options=SceneOptions();
 const bool roomHud=options.hudPlacement==1 && directPaperMarioTabletop && !directStereoWindow && NativeCameraRequested();
 const float units=battle?NativeUnitsPerMeter():100.f;
 const bool switched=paperBattle.Select(battle,sizes,roomHud,units);
 if(switched||epoch!=questSizingEpoch){
  questSizingEpoch=epoch;
  if(!quick)questResize.Reset();
  questLinkedGrab.Reset();questWorldGrab={};questHudGrab.Reset();questBackgroundGrab.Reset();
 }
 if(battle)sizes=paperBattle.stage;
 if(switched && quick){
  quickMenu.Open(MenuOptions(),sizes,battle);
  quickHadOverrides=paperBattle.hasOptions;
  quickHadLayout=paperBattle.edited;
  quickPosePending=false;
 }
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
 const auto previous=sizes;
 const bool wasLinked=questResize.Linked();
 bool changed=!quick&&questResize.Step(i,sizes);
 if(quickPosePending){
  quickPosePending=false;
  if(battle==quickMenu.Battle()){sizes=quickMenu.Layout();changed=true;}
 }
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
 const bool linked=canGrab&&questResize.Linked()&&!quick;
 if(linked&&gripping){
  const bool fixedHud=options.hudPlacement==1;
  const bool fixedBackground=options.backgroundPlacement==1||!previous.backgroundControls.enabled;
  XrPosef head{};
  if(nativeAnchorValid&&((fixedHud&&fixedBackground)||locateHead(head))){
   changed=questLinkedGrab.Step(questResize,i,valid,hands,nativeAnchor,head,
                                   fixedHud,fixedBackground,previous,sizes,directStereoWindow);
  }else{
   questLinkedGrab.Reset();questResize.EndDrag();
   sizes=previous;changed=false;
  }
 }else questLinkedGrab.Reset();
 if(!before&&target)RememberCalibration(battle);
 if(before&&!target&&i.b&&changed&&!quick)RestoreCalibration(battle);
 if(linked&&changed&&directPaperMarioSupported)LinkPaperLayers(previous,sizes,battle);
 changed=questWorldGrab.Step(canGrab&&!linked&&nativeAnchorValid?target:0,i.leftGrip,i.rightGrip,valid,hands,nativeAnchor,sizes,time)||changed;
 if(canGrab&&!linked&&(target==2||target==4)&&gripping){
  const bool roomFixed=options.hudPlacement==1&&nativeAnchorValid;
  XrPosef anchor=nativeAnchor;
  const bool anchorValid=roomFixed||locateHead(anchor);
  changed=questHudGrab.Step(i,anchorValid,roomFixed,anchor,valid,hands,sizes,target==4)||changed;
 }else questHudGrab.Reset();
 if(canGrab&&!linked&&(target==3||target==4)&&gripping){
  const bool fixed=options.backgroundPlacement==1&&nativeAnchorValid;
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
 if(!target)quickMenu.Cancel(); // Disarm the trigger between editor sessions.
 questActions.SetEditing(target!=0);
 // Keep the settings dialog and per-game save on the exploration layout.
 // All draws and the sizing panel share the selected pose for this frame.
 if(battle){
  paperBattle.Update(sizes,before,target,changed,i,roomHud,units);
  if(!quick&&questResize.Confirmed()){
   paperBattle.Keep(sizes);
   QueuePaperBattleSave(gameProfileSection,sizes);
  }
 }
 directSizing=sizes;
 if(switched||(directPaperMarioTabletop&&before&&!target)){
  LogInfo(std::string("Paper Mario Tabletop layout=")+(battle?"battle":"field")+
          " world="+std::to_string(sizes.world)+" hud="+std::to_string(sizes.hud)+
          " bg="+std::to_string(sizes.background)+" x="+std::to_string(sizes.worldX)+
          " y="+std::to_string(sizes.worldY)+" depth="+std::to_string(sizes.worldDepth));
 }
 if(!battle&&changed)StoreFieldLayoutLocked(sizes);
 directHudRotation={sizes.hudYaw,sizes.hudPitch,sizes.hudRoll};
 const auto& rotation=sizes.backgroundControls;
 directBackgroundRotation={rotation.yaw,rotation.pitch,rotation.roll};
 if(!battle&&(changed||target!=0||before||switched))PublishFieldLayoutLocked(sizes,target);
 if(target==4&&(before!=target||wasLinked!=questResize.Linked()))
  LogInfo(questResize.Linked()?"QUEST-GRAB ALL linked":"QUEST-GRAB ALL separate");
 if(before!=target)LogInfo("QUEST-GRAB target="+std::to_string(target)+" (0=play,1=world,2=HUD,3=background,4=all default)");
}
#include "QuestResizePanel.inl"
