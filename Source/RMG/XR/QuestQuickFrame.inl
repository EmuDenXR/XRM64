// Run after polling hardware, before the direct frame samples its camera,
// window, battle layout and mixed reality state.
quest::QuickMenu quickMenu;
std::string performanceGame;
rmgxr_read_frames readFrames=nullptr;
struct PerformanceUndo { int game=0,culling=0,interpolation=0,scenes=0,overlay=0; } performanceUndo;

quest::QuickSettings MenuOptions()const{
    auto options=SceneOptions();
    auto& p=options.performance;
    p={};
    p.overlay=std::max(0,GetLivePerformanceOverlay());
    if(!performanceGame.empty() && !CoreHasInitNetplay()){
        if(RMGVRFixes::SupportsInterpolation(performanceGame))p.interpolation=CoreLiveInterpolationFPS();
        if(readFrames){
            rmgxr_frame_stats stats{};
            readFrames(&stats);
            p.game=stats.game_mode;
            p.culling=stats.visibility;
            if(p.game!=-2 && RMGVRFixes::SupportsGameFPS(performanceGame))p.scenes=CoreLiveBKScenes();
        }
    }
    return options;
}

// Use the same session-scoped undo tokens as the desktop preview. Keep
// the first token across multiple changes, and drop it only on commit.
void PreviewPerformance(const quest::PerformanceOptions& p,bool cancel){
    using M=quest::QuickMenu;
    const auto row=quickMenu.Selected();
    auto change=[&](M::Row item,auto send,int value,int& undo){
        if(cancel){
            if(undo)send(performanceGame,value,undo);
            undo=0;
        }else if(row==item){
            const int token=send(performanceGame,value,0);
            if(!undo)undo=token;
        }
    };
    change(M::GameRate,CoreSetLiveGameFPS,p.game,performanceUndo.game);
    change(M::Culling,CoreSetLiveVisibility,p.culling,performanceUndo.culling);
    change(M::Interpolation,CoreSetLiveInterpolationFPS,p.interpolation,performanceUndo.interpolation);
    change(M::Scenes,CoreSetLiveBKScenes,p.scenes,performanceUndo.scenes);
    change(M::Overlay,[](const std::string&,int level,int undo){
        return SetLivePerformanceOverlay(level,undo);
    },p.overlay,performanceUndo.overlay);
}
using SaveState = quest::QuickMenu::SaveState;
std::shared_ptr<std::atomic<SaveState>> pendingQuestSave;
bool pendingQuestBattle=false,quickPosePending=false,quickHadOverrides=false,quickHadLayout=false;

void StoreFieldLayoutLocked(const quest::ResizeSizes& sizes){
  g_liveWorldScale.store(sizes.world);g_liveHudWidth.store(sizes.hud);g_liveBackgroundWidth.store(sizes.background);g_liveBackgroundHeight.store(sizes.height);g_liveWorldDepth.store(sizes.worldDepth);g_liveWorldX.store(sizes.worldX);g_liveWorldY.store(sizes.worldY);g_liveWorldYaw=sizes.yaw;g_liveWorldPitch=sizes.pitch;g_liveWorldRoll=sizes.roll;
  g_liveHudOffsetX.store(sizes.hudX);g_liveHudOffsetY.store(sizes.hudY);g_liveHudDistance.store(sizes.hudDistance);
  const auto& background=sizes.backgroundControls;
  g_liveBackgroundX.store(background.x);g_liveBackgroundY.store(background.y);g_liveBackgroundDistance.store(background.distance);
  g_liveBackgroundEnabled.store(background.enabled);
  g_liveBackgroundRotation={background.yaw,background.pitch,background.roll};
  g_liveHudRotation={sizes.hudYaw,sizes.hudPitch,sizes.hudRoll};
}
void PublishFieldLayoutLocked(const quest::ResizeSizes& sizes,int target){
  const auto& background=sizes.backgroundControls;
  g_questSizing={sizes.world,sizes.hud,sizes.background,sizes.height,++questSizingRevision,target,questResize.Dragging(),sizes.worldDepth,sizes.worldX,sizes.worldY,sizes.yaw,sizes.pitch,sizes.roll,sizes.hudX,sizes.hudY,sizes.hudDistance,
                background.x,background.y,background.distance,background.enabled};
}

// Shared by the editor and the save action. The caller holds g_questSizingMutex.
// Paper Mario's temporary battle layout is applied only after this snapshot.
quest::ResizeSizes QuestFieldSizesLocked() const {
 quest::ResizeSizes sizes{g_liveWorldScale.load(),g_liveHudWidth.load(),g_liveBackgroundWidth.load(),g_liveBackgroundHeight.load(),g_liveWorldDepth.load(),g_liveWorldX.load(),g_liveWorldY.load(),g_liveWorldYaw.load(),g_liveWorldPitch.load(),g_liveWorldRoll.load(),g_liveHudOffsetX.load(),g_liveHudOffsetY.load(),g_liveHudDistance.load(),g_liveHudRotation[0],g_liveHudRotation[1],g_liveHudRotation[2]};
 sizes.backgroundControls={g_liveBackgroundX.load(),g_liveBackgroundY.load(),g_liveBackgroundDistance.load(),g_liveBackgroundEnabled.load()!=0,
                           g_liveBackgroundRotation[0],g_liveBackgroundRotation[1],g_liveBackgroundRotation[2]};
 return sizes;
}

void BeginQuestSave(){
    auto* app=QCoreApplication::instance();
    if(!app || gameProfileSection.empty() || pendingQuestSave){
        quickMenu.FinishSave(false);
        return;
    }
    pendingQuestBattle=quickMenu.Battle();
    const auto layout=quickMenu.Layout();
    if(pendingQuestBattle){
        paperBattle.Keep(layout);
        paperBattle.options=quickMenu.Preview();
        paperBattle.hasOptions=true;
    }
    // No pointer into the XR context escapes to Qt. A late completion belongs
    // only to the captured game, even if another ROM has since been opened.
    pendingQuestSave=std::make_shared<std::atomic<SaveState>>(SaveState::Pending);
    if(!QMetaObject::invokeMethod(app,[section=gameProfileSection,options=quickMenu.Preview(),
                                    layout,battle=pendingQuestBattle,result=pendingQuestSave]{
        const bool saved=battle ? quest::SaveBattleProfile(section,options,layout)
                                : quest::SaveGameProfile(section,options,layout);
        if(saved)LogInfo("Quest VR settings saved to game profile.");
        else LogError("Quest VR settings could not be saved to game profile.");
        result->store(saved?SaveState::Saved:SaveState::Failed);
    },Qt::QueuedConnection)){
        pendingQuestSave.reset();
        quickMenu.FinishSave(false);
    }
}

void PollQuestSave(){
    if(!pendingQuestSave)return;
    const auto result=pendingQuestSave->load();
    if(result==SaveState::Pending)return;
    pendingQuestSave.reset();
    if(quickMenu.Battle()==pendingQuestBattle){
        quickMenu.FinishSave(result==SaveState::Saved);
        if(result==SaveState::Saved)performanceUndo={};
        if(result==SaveState::Saved && pendingQuestBattle)quickHadLayout=quickHadOverrides=true;
    }
    if(result==SaveState::Saved && !pendingQuestBattle){
        ++g_quickSettingsRevision;
        ++g_quickSavedRevision;
    }
}

void ApplyQuickSettings(quest::QuickMenu::Event event){
    using Event=quest::QuickMenu::Event;
    if(event==Event::None)return;
    if(event==Event::Save){BeginQuestSave();return;}
    const auto& s=quickMenu.Preview();
    if(event==Event::Apply || event==Event::Open)performanceUndo={};
    if(event==Event::Cancel)PreviewPerformance(s.performance,true);
    if(event==Event::Preview && quickMenu.Page()==quest::QuickMenu::Performance){
        PreviewPerformance(s.performance,false);
        return;
    }
    if(event==Event::Open){
        quickHadOverrides=paperBattle.hasOptions;
        quickHadLayout=paperBattle.edited;
    }
    if(event==Event::Preview || event==Event::Cancel){
        quickPosePending=event==Event::Preview && quickMenu.LayoutEdited();
        // Undo while the old scene is still identifiable, even if the next
        // sizing pass belongs to a different scene or the session is ending.
        if(event==Event::Cancel && quickMenu.LayoutEdited()){
            if(quickMenu.Battle()){
                paperBattle.stage=quickMenu.Layout();
                paperBattle.edited=quickHadLayout;
            }else{
                std::lock_guard<std::mutex> lock(g_questSizingMutex);
                StoreFieldLayoutLocked(quickMenu.Layout());
                PublishFieldLayoutLocked(quickMenu.Layout(),0);
            }
        }
        if(quickMenu.Battle()){
            paperBattle.options=s;
            paperBattle.hasOptions=event==Event::Preview || quickHadOverrides;
        }else{
            XR::SetLiveMixedReality(s.mr,s.hideBackdrop,int(g_liveMrKeyRgb.load()));
            XR::SetLiveGameCameraLock(s.camera);
            XR::SetLiveStereoWindow(s.window,s.depth);
            g_liveHudPlacement.store(s.hudPlacement);
            g_liveBackgroundPlacement.store(s.backgroundPlacement);
            g_liveBackgroundParallax.store(s.parallax);
            g_liveBackgroundCopies.store(s.copies);
            g_liveHideSky.store(s.hideSky);
            ++g_quickSettingsRevision;
        }
        directLastPairValid=directHudLastValid=directDialogueValid=false;
        directDesktopMirror.Invalidate();
    }
    if(event==Event::Apply || (event==Event::Cancel && !quickMenu.Active())){
        questResize.Reset();
        questActions.SetEditing(false);
        std::lock_guard<std::mutex> lock(g_questSizingMutex);
        if(g_questSizing.target){
            g_questSizing.target=0;
            g_questSizing.dragging=false;
            g_questSizing.revision=++questSizingRevision;
        }
    }
    const char* action=event==Event::Open?"open":event==Event::Preview?"preview":
                       event==Event::Apply?"apply":"cancel";
    LogInfo(std::string("Quest VR settings ")+action+" mode="+std::to_string(s.mr)+
        " hide="+std::to_string(s.hideBackdrop)+" camera="+std::to_string(s.camera)+
        " window="+std::to_string(s.window)+" depth="+std::to_string(s.depth)+
        " hud="+std::to_string(s.hudPlacement)+" background="+std::to_string(s.backgroundPlacement)+
        " parallax="+std::to_string(s.parallax)+" scene="+(quickMenu.Battle()?"battle":"field")+
        " hideSky="+std::to_string(s.hideSky));
}

void CancelQuickSettings(){
    ApplyQuickSettings(quickMenu.Cancel());
}
