#include <QApplication>
#include <QSignalBlocker>
#include <QDialog>
#include <QColorDialog>
#include <QScrollArea>
#include <QSlider>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QKeyEvent>
#include "UserInterface/Dialog/VRNumericControls.hpp"
#include "UserInterface/Dialog/VRSettingsPresentation.hpp"
#include "UserInterface/Dialog/XR/HunterProfileEditor.hpp"
#include <QTimer>
#include <QTemporaryDir>
#include "UserInterface/Dialog/QuestBindingsWidget.hpp"
std::filesystem::path CoreGetUserConfigDirectory(){static QTemporaryDir dir;return dir.path().toStdWString();}
#include <map>
#include <cmath>
#include <cassert>
#include <iostream>
#include <RMG-Core/Settings.hpp>
#include <RMG-Core/XRInput.hpp>
bool questEnabled=true;
void CoreXRInputSetEnabled(bool on){questEnabled=on;}
#include <RMG-Core/VRSettings.hpp>
#include <RMG-Core/RomHeader.hpp>
#include <RMG-Core/PaperMarioTabletop.hpp>
#include "3rdParty/mupen64plus-video-GLideN64/src/Graphics/OpenGLContext/RMGXRCameraModes.h"
#include "XR/OpenXRContext.hpp"
#include "XR/QuestQuickSettings.hpp"
#include "XR/QuestGameProfile.hpp"
#include "UserInterface/Widget/VRFixesWidget.hpp"
#include "UserInterface/Widget/KeybindButton.hpp"
using namespace UserInterface::Widget;
#include "ui_VRFixture.h"
std::map<SettingsID,float> values,defaults;
float CoreSettingsGetFloatValue(SettingsID id){return values[id];}
int CoreSettingsGetIntValue(SettingsID id){return int(values[id]);}
bool CoreSettingsGetBoolValue(SettingsID id){return bool(values[id]);}
float CoreSettingsGetDefaultFloatValue(SettingsID id){return defaults[id];}
int CoreSettingsGetDefaultIntValue(SettingsID id){return int(defaults[id]);}
bool CoreSettingsSetValue(SettingsID id,float v){values[id]=v;return true;}
bool CoreSettingsSetValue(SettingsID id,int v){values[id]=float(v);return true;}
bool CoreSettingsSetValue(SettingsID id,bool v){values[id]=float(v);return true;}
std::map<std::pair<std::string,SettingsID>,float> profiles;
bool CoreSettingsKeyExists(std::string section, std::string key)
{
    if(key=="MixedReality")return profiles.count({section, SettingsID::GUI_XR_MixedReality})!=0;
    if(key=="MRHideBackdrop")return profiles.count({section, SettingsID::GUI_XR_MRHideBackdrop})!=0;
    assert(key == RMGVRSettings::ResolutionScaleKey);
    return profiles.count({section, SettingsID::GUI_XR_ResolutionScalePercent}) != 0;
}
bool romOpen=false;
std::string activeMD5;
bool CoreHasRomOpen(){return romOpen;}
int saves=0;bool CoreSettingsSave(){++saves;return true;}
bool CoreGetCurrentRomSettings(CoreRomSettings& r){r.MD5=activeMD5;return romOpen;}
bool CoreSettingsGetBoolValue(SettingsID id,std::string profile){auto i=profiles.find({profile,id});return i==profiles.end()?(id==SettingsID::GUI_XR_FixWorldVisibility||id==SettingsID::GUI_XR_FixGameCameraZoom):bool(i->second);}
float CoreSettingsGetFloatValue(SettingsID id,std::string profile){auto i=profiles.find({profile,id});return i==profiles.end()?defaults[id]:i->second;}
int CoreSettingsGetIntValue(SettingsID id,std::string profile){return int(CoreSettingsGetFloatValue(id,profile));}
bool CoreSettingsSetValue(SettingsID id,std::string profile,float value){profiles[{profile,id}]=value;return true;}
bool CoreSettingsSetValue(SettingsID id,std::string profile,int value){return CoreSettingsSetValue(id,profile,float(value));}
bool CoreSettingsSetValue(SettingsID id,std::string profile,bool value){return CoreSettingsSetValue(id,profile,float(value));}
namespace XR {
int activeMode=-1,requestedMode=-1;void SetLiveMode(int mode){requestedMode=mode;}int GetLiveMode(){return activeMode;}
bool stereoWindow=false;float stereoWindowDepth=2;void SetLiveStereoWindow(bool on,float depth){stereoWindow=on;stereoWindowDepth=depth;}
void GetLiveStereoWindow(bool& on,float& depth){on=stereoWindow;depth=stereoWindowDepth;}
int controlsResets=0;void RequestControlsReset(){++controlsResets;}
int cameraLock=0;void SetLiveGameCameraLock(int mode){cameraLock=mode;}int GetLiveGameCameraLock(){return cameraLock;}
int mrMode=0,mrKeyRgb=0xff00ff;bool mrHide=true;void SetLiveMixedReality(int mode,bool hide,int key){mrMode=mode;mrHide=hide;mrKeyRgb=key;}
quest::QuickSettings quick;
quest::QuickSettings quest::LiveQuickSettings(){
    if(quick.revision)return quick;
    return {mrMode,mrHide,cameraLock,stereoWindow,stereoWindowDepth,1,1};
}
QuestSizing sizing;bool sizingActive=false;bool GetQuestSizing(QuestSizing&out){out=sizing;return sizingActive;}
std::array<float,3> hudRotation{};bool hudRotationReady=false;
bool GetLiveHudRotation(std::array<float,3>& out){if(!hudRotationReady)return false;out=hudRotation;return true;}
std::array<float, 3> backgroundRotation{};
std::array<float, 3> GetLiveBackgroundRotation() { return backgroundRotation; }
void SetLiveLayerRotations(const std::array<float, 3>& hud, const std::array<float, 3>& background) {
    hudRotation = hud;
    backgroundRotation = background;
    hudRotationReady = true;
}
float sbsSize=1,sbsDepth=1,sbsConvergence=2.5f;void SetLiveStandaloneSbs(float size,float depth,float convergence){sbsSize=size;sbsDepth=depth;sbsConvergence=convergence;}
int desktopMode=0;void SetLiveDesktopDisplay(int mode){desktopMode=mode;}
struct{int enabled=0,placement=0;float width=2,distance=2.5f,x=0,y=.15f,height=15;int copies=0;float parallax=1;}background;
void SetLiveBackground(int enabled,int placement,float width,float height,float distance,float x,float y,int copies,float parallax){background={enabled,placement,width,distance,x,y,height>0?height:width*.75f,copies,parallax};}
struct{float scale=1,x=0,y=0,depth=0;int calls=0;}world;
float yaw=0,pitch=0,roll=0;void SetLiveWorldRotation(float y,float p,float r){yaw=y;pitch=p;roll=r;}
void SetLiveWorld(float scale,float x,float y,float depth){world={scale,x,y,depth,world.calls+1};}
struct {int calls=0,placement=0;float width=2,distance=2.5f,x=0,y=.15f;} live;
void SetLiveHud(int p,float w,float d,float x,float y){++live.calls;live.placement=p;live.width=w;live.distance=d;live.x=x;live.y=y;}
void SetLiveStereoStrength(float){}
void SetLiveStereoConvergence(float){}
}
class HunterControlDialog : public QWidget {
public:
 std::string scopedTitle;
 bool scopedRunning=false;
 void setGameScope(const std::string& title,bool running){scopedTitle=title;scopedRunning=running;}
 HunterControlDialog(QWidget* parent,bool embedded):QWidget(parent){assert(embedded);setObjectName("hunterFixture");}
};
class SettingsDialog : public QDialog, public Ui::SettingsDialog {
 Q_OBJECT
 public:
 bool xrLiveTuningReady=false,xrLiveTuningCommitted=false,xrModeChangedInDialog=false;
 bool xrLayerRotationsReset=false,xrLayerRotationPreview=false;
 std::array<float, 3> initialHudRotation{}, initialBackgroundRotation{};
 void resetVrSceneLayers();
 std::uint64_t questSizingSeen=0,questQuickSeen=0,questQuickSavedSeen=0;void syncQuestSizing(bool initial=false);
 VRFixesWidget* vrFixesWidget=nullptr;
 QPushButton* xrSaveToGame=nullptr;
 QCheckBox* xrUseGameProfile=nullptr;
 QLabel* xrProfileLabel=nullptr;
 bool xrGameProfileMode=false,showGameSettings=true;
 std::string gameSection="20B854B239203BAF6C961B850A4A51A2";
 CoreRomSettings currentGameSettings;
 CoreRomHeader currentGameHeader{};
 float xrFloat(SettingsID);int xrInt(SettingsID);
 bool writeVRValues(bool,bool=true);bool saveCurrentVRToGame();
 bool canPreviewVR();
 bool isRunningVRProfileGame() const;
 void updateVRProfileControls();void ShowGameVRTab();
 QGroupBox*stereoWindowGroup=nullptr;QSlider*stereoWindowDepth=nullptr;bool initialStereoWindow=false;float initialStereoWindowDepth=2;void setupStereoWindow();void previewStereoWindow();
 QGroupBox*sbsGroup=nullptr;QSlider *sbsSize=nullptr,*sbsDepth=nullptr,*sbsConvergence=nullptr;float initialSbsSize=1,initialSbsDepth=1,initialSbsConvergence=2.5f;void setupStandaloneSbs();void setupVRNumericControls();void previewStandaloneSbs();
 bool initialQuestControllers=true;QCheckBox* xrQuestControllers=nullptr;
 void setupMixedReality();QWidget*xrMixedRealityPage=nullptr;QComboBox*xrMrMode=nullptr;QCheckBox*xrMrHide=nullptr;int initialMrMode=0;bool initialMrHide=true;
 int initialMrKeyRgb=0xff00ff,xrMrKeyRgb=0xff00ff;
 int initialDesktopDisplay=0,initialXrMode=0;QComboBox* xrDesktopDisplay=nullptr;void setupDesktopDisplay();
 int initialXrHudPlacement=1;
 int initialBackgroundEnabled=0,initialBackgroundPlacement=1;float initialBackgroundWidth=20,initialBackgroundDistance=20,initialBackgroundX=0,initialBackgroundY=0;
 float initialBackgroundHeight=0,initialBackgroundParallax=1;int initialBackgroundCopies=0;
 double xrBackgroundAspect=4.0/3.0;void syncBackgroundAspect(bool);
 void previewXrBackground();
 float initialXrHudWidth=2,initialXrHudDistance=2.5f,initialXrHudOffsetX=0,initialXrHudOffsetY=.15f;
 int initialGameCameraLock=0;
 float initialWorldScale=1,initialWorldX=0,initialWorldY=0,initialWorldDepth=0,initialWorldYaw=0,initialWorldPitch=0,initialWorldRoll=0;
 void previewXrWorld();
 float initialXrStereoStrength=1.5f,initialXrStereoConvergence=.1f;
 SettingsDialog(QWidget*parent=nullptr):QDialog(parent){setupUi(this);setupDesktopDisplay();setupVRResolution();setupStandaloneSbs();setupStereoWindow();setupVRNumericControls();xrUseGameProfile=new QCheckBox(this);xrProfileLabel=new QLabel(this);xrSaveToGame=new QPushButton(this);connect(xrSaveToGame,&QPushButton::clicked,this,[this]{saveCurrentVRToGame();});
 connect(xrUseGameProfile,&QCheckBox::toggled,this,[this]{updateVRProfileControls();previewXrWorld();previewXrHud();previewStandaloneSbs();previewStereoWindow();});
 connect(tabWidget,&QTabWidget::currentChanged,this,[this]{emit VRTabActive(tabWidget->currentWidget()==vrTab);});loadVRSettings();initialStereoWindow=RMGVRSettings::Int(SettingsID::GUI_XR_StereoWindow)!=0;initialStereoWindowDepth=RMGVRSettings::Float(SettingsID::GUI_XR_StereoWindowDepth);initialSbsSize=RMGVRSettings::Float(SettingsID::GUI_XR_SbsImageSize);initialSbsDepth=RMGVRSettings::Float(SettingsID::GUI_XR_SbsDepth);initialSbsConvergence=RMGVRSettings::Float(SettingsID::GUI_XR_SbsConvergence);initialGameCameraLock=RMGVRSettings::Int(SettingsID::GUI_XR_GameCameraLock);initialWorldYaw=RMGVRSettings::Float(SettingsID::GUI_XR_WorldYaw);initialWorldPitch=RMGVRSettings::Float(SettingsID::GUI_XR_WorldPitch);initialWorldRoll=RMGVRSettings::Float(SettingsID::GUI_XR_WorldRoll);xrLiveTuningReady=true;}
 void setupResetButton() {
#include "vr_reset_button.inl"
 }
 ~SettingsDialog();
 void setupVRResolution();
 QSlider* xrResolutionScale = nullptr;
 void ShowVRTab();int currentIndex();void previewXrHud();void loadVRSettings();void loadDefaultVRSettings();void saveVRSettings();
 void ShowShaderHunter();
 HunterControlDialog* xrHunterPanel=nullptr;
 void setupHunterFixture(QTabWidget* xrSettingsTabs){
#include "vr_hunter_page.inl"
 }
 signals:
 void VRTabActive(bool active);
 void RequestXrCapture();
 public slots:
 void on_xrModeComboBox_currentIndexChanged(int);
 void on_xrHudPlacementComboBox_currentIndexChanged(int);
 void on_xrHudSizeSlider_valueChanged(int);
 void on_xrWorldSizeSlider_valueChanged(int);
 void on_xrWorldXSlider_valueChanged(int);
 void on_xrWorldYSlider_valueChanged(int);
 void on_xrWorldDepthSlider_valueChanged(int);
 void on_xrWorldResetButton_clicked();
 void on_xrHudDistanceSlider_valueChanged(int);
 void on_xrBackgroundGroupBox_toggled(bool);
 void on_xrBackgroundSizeSlider_valueChanged(int);
 void on_xrBackgroundHeightSlider_valueChanged(int);
 void on_xrBackgroundLockAspectCheckBox_toggled(bool);
 void on_xrBackgroundCopiesSlider_valueChanged(int);
 void on_xrBackgroundParallaxSlider_valueChanged(int);
 void on_xrBackgroundPlacementComboBox_currentIndexChanged(int);
 void on_xrBackgroundOffsetXSlider_valueChanged(int);
 void on_xrBackgroundOffsetYSlider_valueChanged(int);
 void on_xrBackgroundDistanceSlider_valueChanged(int);
 void on_xrBackgroundResetButton_clicked();
 void on_xrHudOffsetXSlider_valueChanged(int);
 void on_xrHudOffsetYSlider_valueChanged(int);
 void on_xrHudResetButton_clicked();
};
#include "vr_methods.inl"
#include "test_vr_settings.moc"
namespace UserInterface::Dialog {using SettingsDialog=::SettingsDialog;}
namespace Dialog=UserInterface::Dialog;
bool running=true,paused=false;int toggles=0;
bool CoreIsEmulationRunning(){return running;}
bool CoreIsEmulationPaused(){return paused;}
class MainWindow:public QWidget {
 public:
 struct Thread {bool isRunning(){return running;}} thread;
 struct Callbacks {void LoadSettings(){}} callbacks;
 Thread*emulationThread=&thread;Callbacks*coreCallBacks=&callbacks;
 void on_Action_System_Pause(){paused=!paused;++toggles;}
 void updateActions(bool,bool){}
 void requestXrCapture(){}
 void openSettings(bool vr,bool gameProfile=false,bool shaderHunter=false);
};
#include "vr_open_settings.inl"
static bool near(float a,float b){return std::abs(a-b)<.00001f;}
int main(int argc,char**argv){
 {
  using Id=SettingsID;
  const auto section=RMGVRSettings::ProfileSection(RMGVRFixes::TooieUS);
  const auto other=RMGVRSettings::ProfileSection(RMGVRFixes::KazooieUS);
  // A queued save must use the captured ROM and never write Banjo keys
  // to DK64 (even if a stale value arrives in a hidden control).
  const auto dk=RMGVRSettings::ProfileSection(RMGVRFixes::DK64US);
  const auto unknown=RMGVRSettings::ProfileSection("Unknown");
  for(int mode : {0,1,2}) {
      assert(XR::quest::SavePerformance(dk,{2,60,mode,120,1}));
      assert(profiles.at({dk,Id::GUI_XR_FixDK64Visibility})==(mode!=0));
      assert(profiles.at({dk,Id::GUI_XR_FixDK64NoBudget})==(mode==2));
      for(auto key:{Id::GUI_XR_FixBanjoVisibility, Id::GUI_XR_FixBanjoNoBudget,
                    Id::GUI_XR_FixWorldVisibility, Id::GUI_XR_GameFPS,
                    Id::GUI_XR_BTScenes, Id::GUI_XR_BKScenes, Id::GUI_XR_InterpolationFPS})
          assert(!profiles.count({dk,key}));
  }
  assert(XR::quest::SavePerformance(dk,{1,-2,-1,-2}));
  assert(profiles.at({dk,Id::GUI_XR_FixDK64NoBudget}));
  assert(XR::quest::SavePerformance(unknown,{0,60,1,120,1}));
  assert(!profiles.count({unknown,Id::GUI_XR_FixDK64Visibility}));
  assert(!profiles.count({unknown,Id::GUI_XR_FixBanjoVisibility}));
  assert(!profiles.count({unknown,Id::GUI_XR_GameFPS}));
  assert(XR::quest::SavePerformance(other,{0,-2,0,-2}));
  assert(!profiles.at({other,Id::GUI_XR_FixWorldVisibility}));
  profiles.clear();
  // Profiles can move from a dev build to a public build and back.
  profiles[{section,Id::GUI_XR_InterpolationFPS}]=60;
  assert(XR::quest::SavePerformance(section,{3,-1,1,0}));
  assert(CoreSettingsGetBoolValue(Id::GUI_XR_FixBanjoVisibility,section));
  assert(!CoreSettingsGetBoolValue(Id::GUI_XR_FixBanjoNoBudget,section));
  assert(CoreSettingsGetIntValue(Id::GUI_XR_GameFPS,section)==-1);
  assert(CoreSettingsGetIntValue(Id::GUI_XR_PerformanceOverlay,section)==3);
  assert(!profiles.count({other,Id::GUI_XR_PerformanceOverlay}));
  assert(!profiles.count({section,Id::GUI_XR_BKScenes}));
  assert(!profiles.count({section,Id::GUI_XR_BTScenes}));
  assert(XR::quest::SavePerformance(section,{3,60,1,0,0}));
  assert(profiles.at({section,Id::GUI_XR_BTScenes})==0);
  assert(XR::quest::SavePerformance(section,{3,60,1,0,1}));
  assert(XR::quest::SavePerformance(other,{3,60,1,0,1}));
  assert(profiles.at({other,Id::GUI_XR_FixWorldVisibility}));
  assert(!profiles.count({section,Id::GUI_XR_FixWorldVisibility}));
  assert(XR::quest::SavePerformance(other,{3,-2,-1,-2}));
  assert(CoreSettingsGetIntValue(Id::GUI_XR_BKScenes,other)==1);
  assert(XR::quest::SavePerformance(section,{2,60,2,120}));
  assert(XR::quest::SavePerformance(section,{1,-2,-1,-2}));
  assert(CoreSettingsGetIntValue(Id::GUI_XR_BTScenes,section)==1);
  assert(!profiles.count({section,Id::GUI_XR_BKScenes})&&!profiles.count({other,Id::GUI_XR_BTScenes}));
  assert(CoreSettingsGetIntValue(Id::GUI_XR_PerformanceOverlay,section)==1);
  assert(CoreSettingsGetIntValue(Id::GUI_XR_GameFPS,section)==60);
  assert(CoreSettingsGetIntValue(Id::GUI_XR_InterpolationFPS,section)==
         (RMGVRFixes::DeveloperInterpolation?120:60));
  assert(CoreSettingsGetBoolValue(Id::GUI_XR_FixBanjoNoBudget,section));
  profiles.clear();
 }
 QApplication app(argc,argv);
 {
  using namespace UserInterface::Dialog;
  QTemporaryDir storage;
  const QString path=storage.filePath("GAUNTLET_LEGENDS.rmgxr-hunter.csv");
  HunterProfileEditor editor(storage.path());
  unsigned previews=0;
  editor.previewActive=[&](const rmgxr::hunter_profile::Profile&,bool){++previews;return true;};
  editor.session("GAUNTLET_LEGENDS",path,true,0);
  editor.selection(RMGXR_HUNTER_SCOPE_MATERIAL,42,"Compass");
  rmgxr::hunter_profile::Rule rule;
  assert(editor.currentRule(rule));
  rule.mode=RMGXR_HUNTER_RENDER_MANUAL_HUD;
  editor.editCurrent(rule);
  editor.show();
  app.processEvents();
  auto*x=editor.findChild<QDoubleSpinBox*>("hunterProfileOffsetXSliderValue");
  auto*y=editor.findChild<QSlider*>("hunterProfileOffsetYSlider");
  assert(x&&y&&x->isEnabled()&&y->isEnabled()&&x->singleStep()==1&&y->singleStep()==100);
  x->setValue(.25);
  y->setValue(-40);
  assert(editor.currentRule(rule)&&near(rule.offsetX,.25f)&&near(rule.offsetY,-.40f)&&previews>=3);
  rule.offsetY=.35f;
  editor.editCurrent(rule);
  assert(y->value()==35&&near(x->value(),.25f));
  editor.saveEditor();
  auto*reset=editor.findChild<QToolButton*>("hunterProfileOffsetYSliderReset");
  assert(reset&&!reset->isHidden());reset->click();
  assert(editor.currentRule(rule)&&rule.offsetY==0);
  editor.discardEdits();
  assert(editor.currentRule(rule)&&near(rule.offsetY,.35f));
  HunterProfileEditor reloaded(storage.path());
  reloaded.session("GAUNTLET_LEGENDS",path,true,0);
  reloaded.selection(RMGXR_HUNTER_SCOPE_MATERIAL,42,"Compass");
  assert(reloaded.currentRule(rule)&&near(rule.offsetX,.25f)&&near(rule.offsetY,.35f));
  std::cout<<"Hunter offset editor Qt PASS: shared draft, slider, typed value, reset, save and reload\n";
 }
 {const auto saved=profiles;const auto army=RMGVRSettings::ProfileSection("B8085C2EDB1C6D23E52ED8C06D92B4F8");
  {VRFixesWidget w("B8085C2EDB1C6D23E52ED8C06D92B4F8","Army Men");auto*box=w.findChild<QCheckBox*>("RMG_XR_GAME_CAMERA_ZOOM");assert(box&&box->isChecked());box->setChecked(false);w.Save();}
  {VRFixesWidget w("B8085C2EDB1C6D23E52ED8C06D92B4F8","Army Men");assert(!w.findChild<QCheckBox*>("RMG_XR_GAME_CAMERA_ZOOM")->isChecked());w.Reload(true);assert(w.findChild<QCheckBox*>("RMG_XR_GAME_CAMERA_ZOOM")->isChecked());}
  {VRFixesWidget w("unknown","Other");assert(!w.findChild<QCheckBox*>("RMG_XR_GAME_CAMERA_ZOOM"));}
  profiles=saved;std::cout<<"Game zoom profile Qt PASS: supported Army revision default-on, explicit checkbox save/reload/reset, no checkbox for other revisions.\n";
 }

 values={{SettingsID::GUI_XR_ResolutionScalePercent,100},{SettingsID::GUI_XR_StereoWindow,0},{SettingsID::GUI_XR_StereoWindowDepth,2},{SettingsID::GUI_XR_SbsImageSize,1},{SettingsID::GUI_XR_SbsDepth,1},{SettingsID::GUI_XR_SbsConvergence,2.5f},{SettingsID::GUI_XR_HudPlacement,1},{SettingsID::GUI_XR_BackgroundImageHeight,0},{SettingsID::GUI_XR_BackgroundCopies,0},{SettingsID::GUI_XR_BackgroundParallax,1},{SettingsID::GUI_XR_BackgroundScreen,0},{SettingsID::GUI_XR_BackgroundWidth,20},{SettingsID::GUI_XR_BackgroundDistance,20},{SettingsID::GUI_XR_BackgroundPlacement,1},{SettingsID::GUI_XR_BackgroundOffsetX,0},{SettingsID::GUI_XR_BackgroundOffsetY,0},{SettingsID::GUI_XR_WorldScale,1},{SettingsID::GUI_XR_Mode,2},{SettingsID::GUI_XR_HudWidth,2},{SettingsID::GUI_XR_HudDistance,2.5f},{SettingsID::GUI_XR_HudOffsetY,.15f}};defaults=values;
 {SettingsDialog d;assert(!d.stereoWindowGroup->isChecked());assert(d.stereoWindowDepth->value()==200);d.stereoWindowGroup->setChecked(true);d.stereoWindowDepth->setValue(450);assert(d.stereoWindowDepth->value()==300&&XR::stereoWindow&&near(XR::stereoWindowDepth,3.f));assert(values[SettingsID::GUI_XR_StereoWindow]==0);auto*spin=d.findChild<QDoubleSpinBox*>("stereoWindowDepthValue");assert(spin&&spin->maximum()==300&&spin->singleStep()==1);spin->setValue(599);assert(d.stereoWindowDepth->value()==300);d.resize(1000,800);d.ShowVRTab();d.show();app.processEvents();assert(d.stereoWindowGroup->grab().save("Tests/XR/results/stereo-window-settings-1.17I.png"));}
 assert(!XR::stereoWindow&&near(XR::stereoWindowDepth,2));
 {SettingsDialog d;d.stereoWindowGroup->setChecked(true);d.stereoWindowDepth->setValue(275);d.saveVRSettings();d.xrLiveTuningCommitted=true;}
 {SettingsDialog d;assert(d.stereoWindowGroup->isChecked()&&d.stereoWindowDepth->value()==275);d.loadDefaultVRSettings();assert(!d.stereoWindowGroup->isChecked()&&d.stereoWindowDepth->value()==200);}
 values[SettingsID::GUI_XR_StereoWindow]=0;values[SettingsID::GUI_XR_StereoWindowDepth]=2;XR::SetLiveStereoWindow(false,2);
 {
 const auto priorProfiles=profiles;const auto priorValues=values;
 romOpen=true;activeMD5="20B854B239203BAF6C961B850A4A51A2";
 {SettingsDialog d;d.stereoWindowGroup->setChecked(true);d.stereoWindowDepth->setValue(175);assert(d.saveCurrentVRToGame());assert(RMGVRSettings::Int(SettingsID::GUI_XR_StereoWindow)==1&&near(RMGVRSettings::Float(SettingsID::GUI_XR_StereoWindowDepth),1.75f));d.stereoWindowDepth->setValue(50);}
 assert(XR::stereoWindow&&near(XR::stereoWindowDepth,1.75f));
 {SettingsDialog d;d.ShowGameVRTab();assert(d.stereoWindowGroup->isChecked()&&d.stereoWindowDepth->value()==175);}
 // A running independent game must not leak live changes into global preferences.
 const auto gameSnapshot=profiles;
 XR::SetLiveGameCameraLock(2);
 XR::SetLiveStereoWindow(true,1.25f);
 XR::sizingActive=true;
 XR::sizing={2.f,3.f,40.f,30.f,1,4,true};
 {
  SettingsDialog d;
  d.syncQuestSizing(true);
  assert(d.initialGameCameraLock==2&&near(d.initialWorldScale,2));
  assert(d.xrGameCameraLockComboBox->currentIndex()==0&&d.xrWorldSizeSlider->value()==200);
  assert(!d.stereoWindowGroup->isChecked()&&d.stereoWindowDepth->value()==200);
  d.saveVRSettings();d.xrLiveTuningCommitted=true;
  assert(CoreSettingsGetIntValue(SettingsID::GUI_XR_GameCameraLock)==0);
  assert(CoreSettingsGetIntValue(SettingsID::GUI_XR_StereoWindow)==0);
  assert(near(CoreSettingsGetFloatValue(SettingsID::GUI_XR_StereoWindowDepth),2));
  assert(near(CoreSettingsGetFloatValue(SettingsID::GUI_XR_WorldScale),1));
  assert(profiles==gameSnapshot);
 }
 {
  SettingsDialog d;d.ShowGameVRTab();
  assert(d.xrGameCameraLockComboBox->currentIndex()==2&&d.xrWorldSizeSlider->value()==400);
  assert(d.stereoWindowGroup->isChecked()&&d.stereoWindowDepth->value()==125);
  d.xrLiveTuningCommitted=true;
 }
 XR::sizingActive=false;XR::sizing={};XR::SetLiveGameCameraLock(0);
 activeMD5="another-game";assert(RMGVRSettings::Int(SettingsID::GUI_XR_StereoWindow)==0&&near(RMGVRSettings::Float(SettingsID::GUI_XR_StereoWindowDepth),2));
 profiles=priorProfiles;values=priorValues;romOpen=false;activeMD5.clear();XR::SetLiveStereoWindow(false,2);
 }
 {
  const auto previousValues=values;
  const auto previousProfiles=profiles;
  const auto id=SettingsID::GUI_XR_ResolutionScalePercent;
  {SettingsDialog dialog;
   assert(dialog.xrResolutionScale->value()==100);
   dialog.xrResolutionScale->setValue(75);
   dialog.saveVRSettings();
   dialog.xrLiveTuningCommitted=true;
  }
  assert(RMGVRSettings::ResolutionScalePercent({})==75);
  {SettingsDialog dialog;
   assert(dialog.xrResolutionScale->value()==75);
   dialog.loadDefaultVRSettings();
   assert(dialog.xrResolutionScale->value()==100);
  }
  assert(values[id]==75);
  romOpen=true;
  activeMD5="existing-game-profile";
  const auto section=RMGVRSettings::ProfileSection(activeMD5);
  CoreSettingsSetValue(SettingsID::GUI_XR_UseGameProfile,section,true);
  assert(RMGVRSettings::ResolutionScalePercent(RMGVRSettings::ActiveProfile())==75);
  {SettingsDialog dialog;
   dialog.gameSection=activeMD5;
   dialog.ShowGameVRTab();
   assert(dialog.xrResolutionScale->value()==75);
   dialog.xrResolutionScale->setValue(125);
   assert(dialog.saveCurrentVRToGame());
   dialog.xrResolutionScale->setValue(90);
  }
  assert(values[id]==75);
  assert(RMGVRSettings::ResolutionScalePercent(RMGVRSettings::ActiveProfile())==125);
  {SettingsDialog dialog;
   dialog.gameSection=activeMD5;
   dialog.ShowGameVRTab();
   assert(dialog.xrResolutionScale->value()==125);
  }
  CoreSettingsSetValue(id,section,500);
  assert(RMGVRSettings::ResolutionScalePercent(section)==150);
  CoreSettingsSetValue(id,section,5);
  assert(RMGVRSettings::ResolutionScalePercent(section)==50);
  romOpen=false;
  activeMD5.clear();
  profiles=previousProfiles;
  values=previousValues;
  std::cout<<"VR resolution Qt PASS: default, global, older profiles, independent save, discard and bounds.\n";
 }
 std::cout<<"Stereo window Qt PASS: live mode/depth, global save/reload, defaults, Cancel rollback\n";

 {
  values[SettingsID::GUI_XR_QuestControllers]=1;SettingsDialog d;assert(d.xrQuestControllers->isChecked());d.xrQuestControllers->setChecked(false);assert(!questEnabled&&values[SettingsID::GUI_XR_QuestControllers]==1);
 }
 assert(questEnabled); // Cancel restored the live bridge, never wrote settings.
 {
  SettingsDialog d;d.xrQuestControllers->setChecked(false);d.saveVRSettings();d.xrLiveTuningCommitted=true;assert(!questEnabled&&values[SettingsID::GUI_XR_QuestControllers]==0);
 }
 {SettingsDialog d;assert(!d.xrQuestControllers->isChecked());d.xrQuestControllers->setChecked(true);assert(questEnabled);}
 assert(!questEnabled);values[SettingsID::GUI_XR_QuestControllers]=1;CoreXRInputSetEnabled(true);
 std::cout<<"Quest controllers Qt PASS: global checkbox, live enable, explicit save/reload and Cancel rollback\n";
 {
  SettingsDialog d;d.ShowVRTab();
  assert(d.xrBackgroundControlsLayout->itemAtPosition(1,0)->widget()==d.xrBackgroundLockAspectCheckBox);
  assert(d.xrBackgroundControlsLayout->itemAtPosition(2,1)->layout()==d.xrBackgroundSizeSliderLayout);
  d.xrBackgroundGroupBox->setChecked(true);d.xrBackgroundPlacementComboBox->setCurrentIndex(0);d.xrBackgroundCopiesSlider->setValue(4);d.xrBackgroundResetButton->click();
  assert(d.xrBackgroundPlacementComboBox->currentIndex()==1&&d.xrBackgroundCopiesSlider->value()==0);
  assert(d.xrBackgroundGroupBox->grab().save("Tests/XR/results/background-defaults-1.14O.png"));

  d.xrWorldSizeSlider->setValue(200);QKeyEvent right(QEvent::KeyPress,Qt::Key_Right,Qt::NoModifier);QApplication::sendEvent(d.xrWorldSizeSlider,&right);
  assert(d.xrWorldSizeSlider->value()==202&&d.xrWorldSizeValue->value()==101&&near(XR::world.scale,1.01f));
  d.xrWorldSizeSlider->triggerAction(QAbstractSlider::SliderPageStepSub);assert(d.xrWorldSizeSlider->value()==200);
  d.xrWorldSizeValue->setValue(237);assert(d.xrWorldSizeSlider->value()==474&&near(XR::world.scale,2.37f));
  auto*line=d.xrWorldSizeValue->findChild<QLineEdit*>();assert(line);line->setText("238");d.xrWorldSizeValue->interpretText();assert(d.xrWorldSizeSlider->value()==476);
  d.xrWorldSizeValue->setValue(238.1);assert(d.xrWorldSizeValue->value()==238&&d.xrWorldSizeSlider->value()==476);
  assert(!d.xrWorldSizeValue->keyboardTracking());
  d.xrWorldSizeValue->stepUp();assert(d.xrWorldSizeValue->value()==239&&d.xrWorldSizeSlider->value()==478);d.xrWorldSizeValue->stepDown();assert(d.xrWorldSizeValue->value()==238);
  d.xrWorldDepthValue->setValue(2.5);d.xrWorldDepthValue->stepUp();assert(d.xrWorldDepthSlider->value()==350&&near(XR::world.depth,3.5f));
  d.xrWorldDepthSlider->triggerAction(QAbstractSlider::SliderSingleStepSub);assert(d.xrWorldDepthValue->value()==2.5);
  d.xrBackgroundParallaxValue->setValue(100);d.xrBackgroundParallaxValue->stepUp();assert(d.xrBackgroundParallaxSlider->value()==101);
  d.xrBackgroundCopiesValue->setValue(3);d.xrBackgroundCopiesValue->stepDown();assert(d.xrBackgroundCopiesSlider->value()==2);
  d.xrWorldResetButton->click();assert(d.xrWorldSizeValue->value()==100&&d.xrWorldDepthValue->value()==0);
  d.xrModeComboBox->setCurrentIndex(0);assert(!d.xrWorldSizeValue->isEnabled());d.xrModeComboBox->setCurrentIndex(2);assert(d.xrWorldSizeValue->isEnabled());
  d.xrGroupBox->setEnabled(false);d.on_xrModeComboBox_currentIndexChanged(2);d.xrGroupBox->setEnabled(true);assert(d.xrWorldSizeValue->isEnabled());
  d.xrModeComboBox->setCurrentIndex(7);auto*sbs=d.findChild<QDoubleSpinBox*>("sbsDepthValue");assert(sbs);sbs->setValue(150);sbs->stepUp();assert(d.sbsDepth->value()==151&&near(XR::sbsDepth,1.51f));
 }
 {
    SettingsDialog d;d.ShowVRTab();d.xrModeComboBox->setCurrentIndex(2);d.show();app.processEvents();
    for(auto*slider:d.findChildren<QSlider*>())if(slider->objectName().startsWith("xr")||slider->objectName().startsWith("sbs")){
     auto*reset=d.findChild<QToolButton*>(slider->objectName()+"Reset");assert(reset&&"missing per-slider reset");
     if(!slider->isEnabled())continue;const int baseline=slider->value();slider->setValue(baseline==slider->maximum()?slider->minimum():slider->maximum());app.processEvents();
     reset->click();assert(slider->value()!=slider->maximum()||baseline==slider->maximum());
    }
    auto*reset=d.findChild<QToolButton*>("xrWorldSizeSliderReset");d.xrWorldSizeSlider->setValue(350);assert(!reset->isHidden());reset->click();assert(d.xrWorldSizeSlider->value()==200&&reset->isHidden());
   }
 std::cout<<"VR numeric controls Qt PASS: keyboard/rail steps1percent and1metre, typed values, spin arrows, live updates, reset, mode/profile enablement and SBS\n";
 {
 SettingsDialog d;assert(d.xrDesktopDisplay->count()==3);d.xrDesktopDisplay->setCurrentIndex(2);assert(XR::desktopMode==3&&CoreSettingsGetIntValue(SettingsID::GUI_XR_DesktopDisplay)==0);d.xrDesktopDisplay->setCurrentIndex(0);d.ShowVRTab();assert(!d.findChild<QWidget*>("xrResolutionGroupBox"));assert(d.tabWidget->currentWidget()==d.vrTab&&d.currentIndex()==14);
 assert(d.vrTab->isAncestorOf(d.xrGroupBox)&&!d.interfaceTab->isAncestorOf(d.xrGroupBox));
 assert(d.xrHudSizeSlider->value()==200&&d.xrHudDistanceSlider->value()==250&&d.xrHudOffsetYSlider->value()==15);
 assert(d.xrHudOffsetYSliderValue->text()=="0.15 m");
 assert(!d.xrBackgroundGroupBox->isChecked()&&d.xrBackgroundSizeSlider->value()==2000&&d.xrBackgroundDistanceSlider->value()==2000);
 for(auto pair:{std::pair<QSlider*,QSlider*>{d.xrHudOffsetXSlider,d.xrBackgroundOffsetXSlider},{d.xrHudOffsetYSlider,d.xrBackgroundOffsetYSlider}}){
  assert(pair.first->minimum()==pair.second->minimum()&&pair.first->maximum()==pair.second->maximum()&&pair.first->singleStep()==pair.second->singleStep()&&pair.first->pageStep()==pair.second->pageStep());}
 assert(d.xrBackgroundSizeSlider->minimum()==1&&d.xrBackgroundSizeSlider->maximum()==20000);
 assert(d.xrBackgroundDistanceSlider->minimum()==-20000&&d.xrBackgroundDistanceSlider->maximum()==20000);
 assert(d.xrBackgroundSizeSliderValue->text()=="20.00 m"&&d.xrBackgroundDistanceSliderValue->text()=="20.00 m");
 assert(d.xrBackgroundPlacementComboBox->count()==d.xrHudPlacementComboBox->count());
 for(int i=0;i<d.xrHudPlacementComboBox->count();++i)assert(d.xrBackgroundPlacementComboBox->itemText(i)==d.xrHudPlacementComboBox->itemText(i));
 assert(d.xrBackgroundHeightSlider->value()==1500&&d.xrBackgroundCopiesSlider->value()==0&&d.xrBackgroundParallaxSlider->value()==100);
 assert(d.xrBackgroundCopiesValue->text()=="0 per side (1 total)");
 d.xrBackgroundGroupBox->setChecked(true);d.xrBackgroundSizeSlider->setValue(800);d.xrBackgroundDistanceSlider->setValue(400);
 d.xrBackgroundPlacementComboBox->setCurrentIndex(1);d.xrBackgroundOffsetXSlider->setValue(-25);d.xrBackgroundOffsetYSlider->setValue(40);
 assert(XR::background.enabled&&XR::background.placement==1&&near(XR::background.width,8)&&near(XR::background.distance,4)&&near(XR::background.x,-.25f)&&near(XR::background.y,.4f));
 assert(d.xrBackgroundSizeSliderValue->text()=="8.00 m"&&d.xrBackgroundOffsetYSliderValue->text()=="0.40 m");
 d.xrBackgroundHeightSlider->setValue(3000);d.xrBackgroundCopiesSlider->setValue(0);d.xrBackgroundParallaxSlider->setValue(50);
 assert(near(XR::background.height,30)&&near(XR::background.width,8)&&XR::background.copies==0&&near(XR::background.parallax,.5f));
 assert(d.xrBackgroundCopiesValue->text()=="0 per side (1 total)"&&d.xrBackgroundParallaxValue->text()=="50 %");
 const auto resetValues=values;d.xrBackgroundResetButton->click();
 assert(d.xrBackgroundGroupBox->isChecked()&&XR::background.placement==1&&near(XR::background.width,20)&&near(XR::background.distance,20)&&near(XR::background.x,0)&&near(XR::background.y,0)&&near(XR::background.height,15)&&XR::background.copies==0&&near(XR::background.parallax,1)&&values==resetValues);
 assert(near(values[SettingsID::GUI_XR_BackgroundWidth],20)&&near(XR::live.width,2));
 d.xrBackgroundGroupBox->setChecked(false);
 assert(d.xrHudGroupBox->isAncestorOf(d.xrHudSizeSlider)&&!d.xrHudGroupBox->isAncestorOf(d.xrWorldSizeSlider));
 assert(d.xrWorldGroupBox->isAncestorOf(d.xrWorldSizeSlider)&&!d.xrWorldGroupBox->isAncestorOf(d.xrHudSizeSlider));
 d.xrWorldSizeSlider->setValue(25);assert(near(XR::world.scale,.125f)&&d.xrWorldSizeValue->text()=="12.5 %");d.xrWorldSizeSlider->setValue(1600);assert(near(XR::world.scale,8));d.xrWorldResetButton->click();
 d.xrHudSizeSlider->setValue(25);assert(near(XR::live.width,.25f)&&d.xrHudSizeSliderValue->text()=="12.5 %");d.xrHudSizeSlider->setValue(1200);assert(near(XR::live.width,12));d.xrHudSizeSlider->setValue(200);

 assert(d.xrWorldDepthSlider->minimum()==-8000&&d.xrWorldDepthSlider->maximum()==8000);
 d.xrWorldDepthSlider->setValue(4000);assert(near(XR::world.depth,40)&&d.xrWorldDepthValue->text()=="40.00 m");
 d.xrWorldDepthSlider->setValue(-4000);assert(near(XR::world.depth,-40)&&d.xrWorldDepthValue->text()=="-40.00 m");
 d.xrWorldResetButton->click();
 assert(d.xrWorldSizeSlider->value()==200&&d.xrWorldSizeSlider->isEnabled());
 d.xrWorldSizeSlider->setValue(350);d.xrWorldXSlider->setValue(-25);d.xrWorldYSlider->setValue(35);d.xrWorldDepthSlider->setValue(100);
 assert(near(XR::world.scale,1.75f)&&near(XR::world.x,-.25f)&&near(XR::world.y,.35f)&&near(XR::world.depth,1));
 assert(near(values[SettingsID::GUI_XR_WorldScale],1));
 d.xrWorldResetButton->click();assert(near(XR::world.scale,1)&&near(XR::world.depth,0));d.xrWorldDepthSlider->setValue(50);
 const int calls=XR::live.calls;d.xrHudSizeSliderValue->setValue(150);d.xrHudDistanceSlider->setValue(375);d.xrHudOffsetXSlider->setValue(-25);d.xrHudOffsetYSlider->setValue(40);
 assert(XR::live.calls==calls+4&&near(XR::live.width,3)&&near(XR::live.distance,3.75f)&&near(XR::live.x,-.25f)&&near(XR::live.y,.4f));
 assert(d.xrHudSizeSliderValue->value()==150&&d.xrHudOffsetXSliderValue->text()=="-0.25 m");
 assert(near(values[SettingsID::GUI_XR_HudWidth],2)); // preview never saves
 d.xrHudPlacementComboBox->setCurrentIndex(1);assert(XR::live.placement==1);
 const auto beforeHudReset=values;const auto beforeHudProfiles=profiles;const auto backgroundBefore=XR::background;const int beforeHudCalls=XR::live.calls;
 d.xrHudResetButton->click();assert(XR::live.calls==beforeHudCalls+1&&XR::live.placement==1&&near(XR::live.width,2)&&near(XR::live.distance,2.5f)&&near(XR::live.x,0)&&near(XR::live.y,.15f));
 assert(values==beforeHudReset&&profiles==beforeHudProfiles&&near(XR::background.width,backgroundBefore.width)&&near(XR::background.distance,backgroundBefore.distance)&&XR::background.placement==backgroundBefore.placement);
 assert(near(XR::world.depth,.5f));
 d.resize(620,680);d.show();app.processEvents();
 assert(d.xrHudSizeSlider->width()>100);d.grab().save("Tests/XR/results/vr-settings.png");
 } // production destructor restores entry values on cancel
 assert(near(XR::world.scale,1)&&near(XR::world.depth,0));
 assert(near(XR::live.width,2)&&near(XR::live.y,.15f)&&near(XR::live.x,0));
 {
 SettingsDialog d;d.xrWorldDepthValue->setValue(40);d.xrWorldSizeValue->setValue(125);d.xrHudOffsetYSliderValue->setValue(.45);d.xrHudDistanceSliderValue->setValue(3.1);d.saveVRSettings();d.xrLiveTuningCommitted=true;
 }
 assert(near(values[SettingsID::GUI_XR_WorldScale],1.25f)&&near(values[SettingsID::GUI_XR_WorldDepth],40));
 assert(near(values[SettingsID::GUI_XR_HudOffsetY],.45f)&&near(values[SettingsID::GUI_XR_HudDistance],3.1f)&&near(XR::live.y,.45f));
 {SettingsDialog d;assert(d.xrWorldDepthSlider->value()==4000&&near(XR::world.depth,40));assert(d.xrHudOffsetYSlider->value()==45&&d.xrHudDistanceSlider->value()==310);d.loadDefaultVRSettings();assert(d.xrHudOffsetYSlider->value()==15&&near(XR::live.y,.15f));d.xrModeComboBox->setCurrentIndex(0);assert(!d.xrHudSizeSlider->isEnabled()&&!d.xrHudResetButton->isEnabled());}

 const std::string marioMD5="20B854B239203BAF6C961B850A4A51A2",conkerMD5="00E2920665F2329B95797A7EAABC2390";
 const std::string mario=RMGVRSettings::ProfileSection(marioMD5),conker=RMGVRSettings::ProfileSection(conkerMD5);
 assert(mario!=marioMD5); // upstream game-section cleanup cannot erase the VR namespace
 const auto globalBefore=values;
 {
  SettingsDialog d;d.ShowGameVRTab();assert(!d.xrGroupBox->isEnabled());
  d.xrUseGameProfile->setChecked(true);d.xrHudSizeSliderValue->setValue(225);d.xrWorldSizeValue->setValue(160);
  d.saveVRSettings();d.xrLiveTuningCommitted=true;
 }
 assert(values==globalBefore);
 assert(CoreSettingsGetBoolValue(SettingsID::GUI_XR_UseGameProfile,mario));
 assert(near(CoreSettingsGetFloatValue(SettingsID::GUI_XR_HudWidth,mario),4.5f));
 values[SettingsID::GUI_XR_HudWidth]=9;values[SettingsID::GUI_XR_WorldScale]=3;
 {SettingsDialog d;d.ShowGameVRTab();assert(d.xrHudSizeSlider->value()==450&&d.xrWorldSizeSlider->value()==320);}
 romOpen=true;activeMD5=marioMD5;
 assert(near(RMGVRSettings::Float(SettingsID::GUI_XR_HudWidth),4.5f));
 {SettingsDialog d;d.xrHudSizeSlider->setValue(800);const int calls=XR::live.calls;d.previewXrHud();assert(XR::live.calls==calls+1);} // global preview overrides without persisting game values


 const auto beforeGlobalSave=profiles; // capture profile storage independently from global defaults
 const auto oldGlobalValues=values;
 {SettingsDialog d;d.xrHudSizeSlider->setValue(650);d.saveVRSettings();d.xrLiveTuningCommitted=true;}
 assert(profiles==beforeGlobalSave);values=oldGlobalValues;
 const auto beforePreview=profiles;
 {SettingsDialog d;d.xrWorldSizeSlider->setValue(500);d.xrHudSizeSlider->setValue(700);assert(near(XR::world.scale,2.5f)&&near(XR::live.width,7));assert(profiles==beforePreview);}
 assert(profiles==beforePreview);
 const auto globalsBeforeButton=values;
 {SettingsDialog d;d.xrWorldSizeSlider->setValue(500);d.xrHudSizeSlider->setValue(700);int old=saves;d.xrSaveToGame->click();assert(saves==old+1&&d.xrSaveToGame->text()=="Saved to per-game settings");d.xrHudSizeSlider->setValue(800);}
 assert(values==globalsBeforeButton&&near(XR::live.width,7)); // Cancel preserves explicit save, discards later preview
 assert(near(CoreSettingsGetFloatValue(SettingsID::GUI_XR_HudWidth,mario),7));
 // Restore earlier fixture values for existing profile-isolation checks.
 CoreSettingsSetValue(SettingsID::GUI_XR_HudWidth,mario,4.5f);
 const auto savedProfiles=profiles;
 {SettingsDialog d;d.ShowGameVRTab();d.xrHudSizeSlider->setValue(500);} // cancel: no profile write
 assert(profiles==savedProfiles);
 activeMD5=conkerMD5;assert(near(RMGVRSettings::Float(SettingsID::GUI_XR_HudWidth),9));
 CoreSettingsSetValue(SettingsID::GUI_XR_UseGameProfile,mario,false);activeMD5=marioMD5;
 assert(near(RMGVRSettings::Float(SettingsID::GUI_XR_HudWidth),9));
 assert(near(CoreSettingsGetFloatValue(SettingsID::GUI_XR_HudWidth,mario),4.5f));
 {
  const auto savedGlobals=values;
  const auto savedGameProfiles=profiles;
  XR::activeMode=0;
  {SettingsDialog d;d.ShowGameVRTab();assert(d.xrModeComboBox->currentIndex()==0&&d.xrModeComboBox->isEnabled()&&!d.xrHudSizeSlider->isEnabled());}
  // The game started in Flat and Tab has now activated native OpenXR.
  XR::activeMode=2;
  {SettingsDialog d;d.initialXrMode=2;d.ShowGameVRTab();
   assert(!d.xrUseGameProfile->isChecked()&&d.xrModeComboBox->currentIndex()==2);
   assert(d.xrHudSizeSlider->isEnabled()&&d.xrHudSizeSliderValue->isEnabled());
   assert(d.xrWorldSizeValue->isEnabled()&&d.xrBackgroundGroupBox->isEnabled()&&d.stereoWindowGroup->isEnabled());
   d.xrHudSizeSlider->setValue(525);
   d.xrWorldSizeSlider->setValue(340);
   assert(near(XR::live.width,5.25f)&&near(XR::world.scale,1.7f));
   d.saveVRSettings();d.xrLiveTuningCommitted=true;
  }
  assert(near(XR::live.width,5.25f)&&near(CoreSettingsGetFloatValue(SettingsID::GUI_XR_HudWidth,mario),4.5f));
  assert(!CoreSettingsGetBoolValue(SettingsID::GUI_XR_UseGameProfile,mario));
  values=savedGlobals;profiles=savedGameProfiles;
  {SettingsDialog d;d.initialXrMode=2;d.initialXrHudWidth=RMGVRSettings::Float(SettingsID::GUI_XR_HudWidth);
   d.ShowGameVRTab();d.xrHudSizeSlider->setValue(600);}
  assert(near(XR::live.width,9)&&XR::requestedMode==2);
  {SettingsDialog d;d.ShowGameVRTab();d.xrHudSizeSlider->setValue(520);assert(d.saveCurrentVRToGame());
   assert(d.xrUseGameProfile->isChecked()&&near(CoreSettingsGetFloatValue(SettingsID::GUI_XR_HudWidth,mario),5.2f));}
  values=savedGlobals;profiles=savedGameProfiles;XR::activeMode=-1;
  std::cout<<"Flat to OpenXR Qt PASS: running game with inherited settings unlocks native controls; session preview, Cancel and explicit per-game save\n";
 }
 {SettingsDialog d;d.ShowGameVRTab();assert(!d.xrUseGameProfile->isChecked()&&d.xrHudSizeSlider->value()==450);d.xrUseGameProfile->setChecked(true);d.saveVRSettings();}
 assert(near(RMGVRSettings::Float(SettingsID::GUI_XR_HudWidth),4.5f));
 romOpen=false;values=globalBefore;
 {
  const auto savedProfiles=profiles;const auto oldGlobals=values;
  {
   SettingsDialog d;
   d.gameSection="9EC41ABF2519FC386CADD0731F6E868C";
   d.vrFixesWidget=new VRFixesWidget(d.gameSection,"Donkey Kong 64",&d);
   d.ShowGameVRTab();
   auto* menu=d.vrFixesWidget->findChild<QComboBox*>("RMG_XR_DK64_WORLD_VISIBILITY");
   assert(menu);
   menu->setCurrentIndex(menu->findData(static_cast<int>(RMGVRFixes::DK64Mode::Enabled)));
   d.xrSaveToGame->click();
   const auto profile=RMGVRSettings::ProfileSection(d.gameSection);
   assert(CoreSettingsGetBoolValue(SettingsID::GUI_XR_FixDK64Visibility,profile));
   assert(CoreSettingsGetBoolValue(SettingsID::GUI_XR_FixDK64NoBudget,profile));
   d.xrUseGameProfile->setChecked(false);
   menu->setCurrentIndex(menu->findData(static_cast<int>(RMGVRFixes::DK64Mode::Adaptive)));
   d.saveVRSettings();
   assert(!CoreSettingsGetBoolValue(SettingsID::GUI_XR_UseGameProfile,profile));
   assert(CoreSettingsGetBoolValue(SettingsID::GUI_XR_FixDK64Visibility,profile));
   assert(!CoreSettingsGetBoolValue(SettingsID::GUI_XR_FixDK64NoBudget,profile));
   // A detached or stale widget must never update the previous ROM.
   menu->setCurrentIndex(menu->findData(static_cast<int>(RMGVRFixes::DK64Mode::Enabled)));
   d.showGameSettings=false;
   d.xrGameProfileMode=false;
   d.saveVRSettings();
   assert(!d.saveCurrentVRToGame());
   assert(!CoreSettingsGetBoolValue(SettingsID::GUI_XR_FixDK64NoBudget,profile));
   d.showGameSettings=true;
   d.gameSection=conkerMD5;
   assert(d.saveCurrentVRToGame());
   assert(!CoreSettingsGetBoolValue(SettingsID::GUI_XR_FixDK64NoBudget,profile));
   assert(!CoreSettingsGetBoolValue(SettingsID::GUI_XR_FixDK64NoBudget,conker));
  }
  profiles=savedProfiles;values=oldGlobals;
  std::cout<<"DK64 culling save paths PASS: explicit per-game save and OK with inherited settings\n";
 }
 {
  VRFixesWidget w(conkerMD5,"Conker");auto* world=w.findChild<QCheckBox*>("RMG_XR_CONKER_WORLD_CULL_TEST");
  auto* sectors=w.findChild<QCheckBox*>("RMG_XR_CONKER_SKY_SECTORS");auto* horizontal=w.findChild<QCheckBox*>("RMG_XR_CONKER_SKY_HORIZONTAL");
  assert(world&&world->isChecked()&&sectors&&!sectors->isChecked()&&horizontal&&!horizontal->isEnabled());
  world->setChecked(false);sectors->setChecked(true);horizontal->setChecked(true);w.Save();
  assert(!CoreSettingsGetBoolValue(SettingsID::GUI_XR_FixWorldVisibility,conker));
  assert(CoreSettingsGetBoolValue(SettingsID::GUI_XR_FixWorldVisibility,mario));
  world->setChecked(true);w.Reload();assert(!world->isChecked());w.Reload(true);assert(world->isChecked()&&!sectors->isChecked());
  VRFixesWidget unknown("unknown","Other game");assert(unknown.findChildren<QCheckBox*>().empty());
  w.resize(560,230);w.show();app.processEvents();w.grab().save("Tests/XR/results/vr-fixes.png");
 }
 const auto oldValues=values;const auto oldProfiles=profiles;
 romOpen=true;activeMD5=marioMD5;
 {SettingsDialog d;d.xrBackgroundGroupBox->setChecked(true);d.xrBackgroundSizeSlider->setValue(650);d.xrBackgroundHeightSlider->setValue(3000);d.xrBackgroundCopiesSlider->setValue(2);d.xrBackgroundParallaxSlider->setValue(50);d.xrBackgroundDistanceSlider->setValue(350);d.xrBackgroundPlacementComboBox->setCurrentIndex(1);d.xrBackgroundOffsetXSlider->setValue(-25);d.xrBackgroundOffsetYSlider->setValue(30);
  assert(profiles==oldProfiles);d.xrSaveToGame->click();assert(near(CoreSettingsGetFloatValue(SettingsID::GUI_XR_BackgroundWidth,mario),6.5f)&&near(CoreSettingsGetFloatValue(SettingsID::GUI_XR_BackgroundOffsetY,mario),.3f));
  d.xrBackgroundSizeSlider->setValue(1200);d.xrBackgroundHeightSlider->setValue(8000);d.xrBackgroundCopiesSlider->setValue(0);d.xrBackgroundParallaxSlider->setValue(300);d.xrBackgroundOffsetYSlider->setValue(80);assert(near(XR::background.width,12));}
 assert(near(XR::background.width,6.5f)&&near(XR::background.height,30)&&XR::background.copies==2&&near(XR::background.parallax,.5f)&&near(XR::background.y,.3f)&&near(XR::background.distance,3.5f)&&XR::background.enabled&&XR::background.placement==1&&values==oldValues);
 {SettingsDialog d;d.xrBackgroundSizeSlider->setValue(900);d.saveVRSettings();d.xrLiveTuningCommitted=true;}
 assert(near(CoreSettingsGetFloatValue(SettingsID::GUI_XR_BackgroundWidth,mario),6.5f)&&near(values[SettingsID::GUI_XR_BackgroundWidth],9));
 {SettingsDialog d;d.ShowGameVRTab();assert(d.xrBackgroundGroupBox->isChecked()&&d.xrBackgroundSizeSlider->value()==650&&d.xrBackgroundHeightSlider->value()==3000&&d.xrBackgroundCopiesSlider->value()==2&&d.xrBackgroundParallaxSlider->value()==50&&d.xrBackgroundOffsetYSlider->value()==30&&d.xrBackgroundPlacementComboBox->currentIndex()==1);}
 profiles.erase({mario,SettingsID::GUI_XR_BackgroundImageHeight});
 profiles.erase({mario,SettingsID::GUI_XR_BackgroundPlacement});profiles.erase({mario,SettingsID::GUI_XR_BackgroundOffsetX});profiles.erase({mario,SettingsID::GUI_XR_BackgroundOffsetY});
 {SettingsDialog d;d.ShowGameVRTab();assert(d.xrBackgroundHeightSlider->value()==488&&d.xrBackgroundPlacementComboBox->currentIndex()==1&&d.xrBackgroundOffsetXSlider->value()==0&&d.xrBackgroundOffsetYSlider->value()==0);}
 profiles=oldProfiles;values=oldValues;romOpen=false;
 std::cout<<"Background screen Qt PASS: restored 20m defaults, 200m width/200m distance ranges and room origin; HUD-style choices/XY; independent live placement/size/distance/XY; reset, Cancel, profile isolation and missing-key defaults.\n";
 std::cout<<"VR profiles Qt PASS: independent game snapshots, global changes isolated, effective runtime selection, Cancel, disable/inherit, supported fix checkboxes and dependencies.\n";
 // Aspect lock captures the user's current ratio, including non-4:3 artwork.
 const auto aspectValues=values;const auto aspectProfiles=profiles;
 {
  SettingsDialog d;d.xrBackgroundGroupBox->setChecked(true);
  d.xrBackgroundLockAspectCheckBox->setChecked(false);
  d.xrBackgroundSizeSlider->setValue(1200);d.xrBackgroundHeightSlider->setValue(500);
  d.xrBackgroundLockAspectCheckBox->setChecked(true);
  d.xrBackgroundSizeSlider->setValue(2400);
  assert(d.xrBackgroundHeightSlider->value()==1000&&near(XR::background.width,24)&&near(XR::background.height,10));
  d.xrBackgroundHeightSlider->setValue(1500);assert(d.xrBackgroundSizeSlider->value()==3600);
  d.xrBackgroundHeightSlider->setValue(15000);
  assert(d.xrBackgroundSizeSlider->value()==20000&&d.xrBackgroundHeightSlider->value()==8333);
  d.xrBackgroundLockAspectCheckBox->setChecked(false);
  d.xrBackgroundSizeSlider->setValue(1200);assert(d.xrBackgroundHeightSlider->value()==8333);
  d.xrBackgroundHeightSlider->setValue(500);d.xrBackgroundLockAspectCheckBox->setChecked(true);
  d.saveVRSettings();d.xrLiveTuningCommitted=true;
 }
 assert(values[SettingsID::GUI_XR_BackgroundLockAspect]==1&&profiles==aspectProfiles);
 float rollbackWidth=0,rollbackHeight=0;
 {
  SettingsDialog d;rollbackWidth=d.initialBackgroundWidth;rollbackHeight=d.initialBackgroundHeight;assert(d.xrBackgroundLockAspectCheckBox->isChecked());
  d.xrBackgroundHeightSlider->setValue(1000);assert(d.xrBackgroundSizeSlider->value()==2400);
 } // Cancel rolls back the linked dimensions too.
 assert(near(XR::background.width,rollbackWidth)&&near(XR::background.height,rollbackHeight>0?rollbackHeight:rollbackWidth*.75f));
 {
  SettingsDialog d;d.ShowGameVRTab();d.xrUseGameProfile->setChecked(true);
  d.xrBackgroundLockAspectCheckBox->setChecked(false);
  d.xrBackgroundSizeSlider->setValue(1500);d.xrBackgroundHeightSlider->setValue(1000);
  d.xrBackgroundLockAspectCheckBox->setChecked(true);d.saveVRSettings();d.xrLiveTuningCommitted=true;
 }
 assert(CoreSettingsGetIntValue(SettingsID::GUI_XR_BackgroundLockAspect,mario)==1&&near(values[SettingsID::GUI_XR_BackgroundWidth],12));
 {
  SettingsDialog d;d.ShowGameVRTab();assert(d.xrBackgroundLockAspectCheckBox->isChecked());
  d.xrBackgroundSizeSlider->setValue(3000);assert(d.xrBackgroundHeightSlider->value()==2000);
  d.xrBackgroundPlacementComboBox->setCurrentIndex(0);d.xrBackgroundCopiesSlider->setValue(4);d.on_xrBackgroundResetButton_clicked();assert(!d.xrBackgroundLockAspectCheckBox->isChecked());
   assert(d.xrBackgroundPlacementComboBox->currentIndex()==1&&d.xrBackgroundCopiesSlider->value()==0);
  assert(d.xrBackgroundSizeSlider->value()==2000&&d.xrBackgroundHeightSlider->value()==1500);
 }
 values=aspectValues;profiles=aspectProfiles;
 std::cout<<"Background aspect Qt PASS: current ratio, both slider directions, range clamp, unlock, live preview, Cancel, global/game persistence, reload and reset.\n";
 MainWindow window;
 romOpen=true;activeMD5="20B854B239203BAF6C961B850A4A51A2";
 QTimer::singleShot(0,[]{auto*d=qobject_cast<SettingsDialog*>(QApplication::activeModalWidget());assert(d&&d->xrGameProfileMode&&!paused);d->reject();});
 paused=false;window.openSettings(true,true);assert(!paused);romOpen=false;

 for(bool vr:{false,true}){
   paused=false;toggles=0;
   QTimer::singleShot(0,[vr]{
     auto*d=qobject_cast<SettingsDialog*>(QApplication::activeModalWidget());assert(d);
     assert(paused==!vr);d->ShowVRTab();assert(!paused);
     d->tabWidget->setCurrentIndex(0);assert(paused);d->ShowVRTab();assert(!paused);
     d->reject();
   });
   window.openSettings(vr);assert(!paused);
 }
 paused=true;toggles=0;
 QTimer::singleShot(0,[]{auto*d=qobject_cast<SettingsDialog*>(QApplication::activeModalWidget());d->ShowVRTab();assert(paused);d->reject();});
 window.openSettings(true);assert(paused&&toggles==0);
 {
  SettingsDialog d;d.xrDesktopDisplay->setCurrentIndex(2);assert(XR::desktopMode==3);d.saveVRSettings();d.xrLiveTuningCommitted=true;
 }
 assert(CoreSettingsGetIntValue(SettingsID::GUI_XR_DesktopDisplay)==3);
 {SettingsDialog d;assert(d.xrDesktopDisplay->currentIndex()==2);d.xrDesktopDisplay->setCurrentIndex(1);assert(XR::desktopMode==1);}
 assert(XR::desktopMode==3); // Cancel restores the mode active on dialog entry.
 values[SettingsID::GUI_XR_DesktopDisplay]=2;
 {SettingsDialog d;assert(d.xrDesktopDisplay->currentIndex()==1&&d.xrDesktopDisplay->currentData().toInt()==1&&d.xrDesktopDisplay->itemText(1)=="Headset mirror");assert(d.xrDesktopDisplay->findData(2)==-1);}
 assert(CoreSettingsGetIntValue(SettingsID::GUI_XR_DesktopDisplay)==2);values[SettingsID::GUI_XR_DesktopDisplay]=3;XR::SetLiveDesktopDisplay(3);
 std::cout<<"Desktop mirror Qt PASS: normal/headset/SBS choices with stable saved IDs, live preview, global save/reload and Cancel rollback\n";
 {
  SettingsDialog d;d.ShowVRTab();d.xrModeComboBox->setCurrentIndex(7);assert(d.sbsGroup->isVisible()||!d.isVisible());assert(d.sbsDepth->maximum()==200);d.sbsDepth->setValue(600);assert(near(XR::sbsDepth,2.f));d.sbsSize->setValue(75);d.sbsDepth->setValue(150);d.sbsConvergence->setValue(350);assert(near(XR::sbsSize,.75f)&&near(XR::sbsDepth,1.5f)&&near(XR::sbsConvergence,3.5f));
  d.show();app.processEvents();d.grab().save("Tests/XR/results/standalone-sbs-settings.png");d.saveVRSettings();d.xrLiveTuningCommitted=true;
 }
 assert(near(CoreSettingsGetFloatValue(SettingsID::GUI_XR_SbsImageSize),.75f));
 {SettingsDialog d;assert(d.sbsSize->value()==75&&d.sbsDepth->value()==150&&d.sbsConvergence->value()==350);d.sbsDepth->setValue(0);assert(XR::sbsDepth==0);}
 assert(near(XR::sbsDepth,1.5f));
 std::cout<<"Standalone SBS Qt PASS: mode7, live size/depth/convergence sliders and global save/reload\n";
 // Runtime controller sizes enter the same desktop controls, without re-previewing
 // into XR or writing settings, then persist through the existing game save path.
 romOpen=true;activeMD5="20B854B239203BAF6C961B850A4A51A2";
 {
  SettingsDialog d;d.ShowGameVRTab();const auto globalWorld=CoreSettingsGetFloatValue(SettingsID::GUI_XR_WorldScale);const auto count=XR::world.calls;
  XR::sizingActive=true;XR::sizing={2.f,3.f,40.f,30.f,1,4,true,3.f,1.25f,-.75f,25,-15,10};
  XR::sizing.backgroundEnabled=true;XR::sizing.backgroundX=.25f;XR::sizing.backgroundY=.5f;XR::sizing.backgroundDistance=12.75f;
  d.syncQuestSizing(true);
  assert(d.xrWorldYawSlider->value()==25&&d.xrWorldPitchValue->value()==-15&&d.xrWorldRollValue->value()==10&&d.initialWorldYaw==25);
  assert(d.xrWorldXSlider->value()==125&&d.xrWorldYSlider->value()==-75&&d.initialWorldX==1.25f&&d.initialWorldY==-.75f);
  assert(d.xrWorldSizeSlider->value()==400&&d.xrHudSizeSlider->value()==300&&d.xrBackgroundSizeSlider->value()==4000&&d.xrBackgroundHeightSlider->value()==3000);
  assert(d.xrBackgroundGroupBox->isChecked()&&d.xrBackgroundOffsetXSlider->value()==25&&d.xrBackgroundOffsetYSlider->value()==50&&d.xrBackgroundDistanceSlider->value()==1275);
  assert(XR::world.calls==count&&CoreSettingsGetFloatValue(SettingsID::GUI_XR_WorldScale)==globalWorld);
  assert(d.initialWorldScale==2&&d.initialXrHudWidth==3&&d.initialWorldDepth==3&&d.xrWorldDepthSlider->value()==300);assert(d.saveCurrentVRToGame());
  const auto section=RMGVRSettings::ProfileSection(activeMD5);assert(CoreSettingsGetFloatValue(SettingsID::GUI_XR_WorldScale,section)==2&&CoreSettingsGetFloatValue(SettingsID::GUI_XR_HudWidth,section)==3&&CoreSettingsGetFloatValue(SettingsID::GUI_XR_BackgroundWidth,section)==40&&CoreSettingsGetFloatValue(SettingsID::GUI_XR_WorldDepth,section)==3);
  assert(CoreSettingsGetIntValue(SettingsID::GUI_XR_BackgroundScreen,section)==1&&CoreSettingsGetFloatValue(SettingsID::GUI_XR_BackgroundDistance,section)==12.75f);
  assert(CoreSettingsGetFloatValue(SettingsID::GUI_XR_WorldScale)==globalWorld);
  assert(CoreSettingsGetFloatValue(SettingsID::GUI_XR_WorldOffsetX,section)==1.25f&&CoreSettingsGetFloatValue(SettingsID::GUI_XR_WorldOffsetY,section)==-.75f);
  assert(CoreSettingsGetFloatValue(SettingsID::GUI_XR_WorldYaw,section)==25&&CoreSettingsGetFloatValue(SettingsID::GUI_XR_WorldPitch,section)==-15&&CoreSettingsGetFloatValue(SettingsID::GUI_XR_WorldRoll,section)==10);
  XR::sizing={4.f,5.f,60.f,45.f,2,1,true};d.syncQuestSizing();assert(d.xrWorldSizeSlider->value()==800);
  d.xrGameProfileMode=true;activeMD5="foreign";XR::sizing.revision=3;XR::sizing.world=6;d.syncQuestSizing();assert(d.xrWorldSizeSlider->value()==800);activeMD5=d.gameSection;
  XR::sizingActive=false;
 }
 assert(XR::world.scale==2&&XR::world.depth==3&&XR::live.width==3&&XR::background.width==40);
 {
  const auto beforeValues=values;
  const auto beforeProfiles=profiles;
  const auto section=RMGVRSettings::ProfileSection(activeMD5);
  const auto globalYaw=CoreSettingsGetFloatValue(SettingsID::GUI_XR_HudYaw);
  XR::hudRotationReady=true;XR::hudRotation={16.25f,-9.5f,24.75f};
  SettingsDialog d;
  d.saveVRSettings();
  assert(CoreSettingsGetFloatValue(SettingsID::GUI_XR_HudYaw)==globalYaw);
  assert(d.saveCurrentVRToGame());
  assert(RMGVRSettings::Float(SettingsID::GUI_XR_HudYaw)==16.25f);
  assert(RMGVRSettings::Float(SettingsID::GUI_XR_HudPitch)==-9.5f);
  assert(RMGVRSettings::Float(SettingsID::GUI_XR_HudRoll)==24.75f);
  XR::hudRotation={30,20,10};activeMD5="foreign";
  assert(RMGVRSettings::Float(SettingsID::GUI_XR_HudRoll)==0);
  assert(d.saveCurrentVRToGame());
  assert(CoreSettingsGetFloatValue(SettingsID::GUI_XR_HudYaw,section)==16.25f);
  activeMD5=d.gameSection;XR::hudRotationReady=false;
  assert(d.saveCurrentVRToGame());
  assert(RMGVRSettings::Float(SettingsID::GUI_XR_HudYaw)==16.25f);
  d.xrLiveTuningCommitted=true;
  values=beforeValues;profiles=beforeProfiles;
 }
 romOpen=false;
 {
  const auto before=profiles;
  const auto globals=values;
  constexpr char paperMd5[]="A722F8161FF489943191330BF8416496";
  static_assert(rmgxr::camera_lock::FollowYaw==4);
  {
   SettingsDialog d;
   const int row=d.xrGameCameraLockComboBox->findData(rmgxr::camera_lock::FollowYaw);
   assert(row==5);
   d.xrGameCameraLockComboBox->setCurrentIndex(row);
   assert(XR::cameraLock==4);
   d.saveVRSettings();
   assert(CoreSettingsGetIntValue(SettingsID::GUI_XR_GameCameraLock)==4);
  }
  {
   SettingsDialog d;
   assert(d.xrGameCameraLockComboBox->currentData().toInt()==4);
   assert(d.xrGameCameraLockComboBox->currentText()=="Follow game camera (yaw only)");
   d.gameSection=paperMd5;
   d.setupHunterFixture(new QTabWidget(&d));
   assert(d.xrHunterPanel->scopedTitle.empty());
   d.currentGameHeader.Name="PAPER MARIO";
   d.currentGameHeader.CRC1=0x65eee53a;
   d.currentGameHeader.CRC2=0xed7d733c;
   d.ShowGameVRTab();
   assert(d.xrHunterPanel->scopedTitle=="PAPER MARIO"&&d.xrHunterPanel->scopedRunning==d.isRunningVRProfileGame());
   assert(d.xrGameCameraLockComboBox->currentData().toInt()==4);
   assert(d.xrGameCameraLockComboBox->currentText()=="Follow game camera (yaw only)");
  }
  {
   // Restore Normal after a saved Yaw Only selection. The menu rows and
   // persisted IDs intentionally differ for other modes.
   SettingsDialog d;
   const auto camera=SettingsID::GUI_XR_GameCameraLock;
   auto* menu=d.xrGameCameraLockComboBox;
   assert(menu->currentData().toInt()==4);
   d.on_xrWorldResetButton_clicked();
   assert(menu->currentText()=="Game camera: follow normally"&&menu->currentData().toInt()==0);
   assert(XR::cameraLock==0&&CoreSettingsGetIntValue(camera)==4);
   menu->setCurrentIndex(menu->findData(4));
   d.loadDefaultVRSettings();
   assert(menu->currentData().toInt()==0&&XR::cameraLock==0);
   assert(CoreSettingsGetIntValue(camera)==4);
   d.saveVRSettings();
   assert(CoreSettingsGetIntValue(camera)==0);
  }
  {
   SettingsDialog d;
   assert(d.xrGameCameraLockComboBox->currentData().toInt()==0);
   assert(XR::quest::QuickSettings{}.camera==0);
   std::cout<<"Camera defaults PASS: saved Yaw Only, World reset and Restore Defaults, preview before save, Normal on reopen and Quest\n";
  }
  values=globals;
  const auto profile=RMGVRSettings::ProfileSection(paperMd5);
  const auto oldBattle=profile+"-Battle";
  CoreSettingsSetValue(SettingsID::GUI_XR_GameProfileSaved,oldBattle,true);
  CoreSettingsSetValue(SettingsID::GUI_XR_WorldYaw,oldBattle,-45.f);
  // The order shown on desktop and Quest differs from the stored camera IDs.
  const auto checkGeneric=[](SettingsDialog& d){
   auto* cameras=d.xrGameCameraLockComboBox;
   constexpr int ids[]={0,1,2,5,3,4};
   assert(cameras->count()==6);
   for(int i=0;i<6;++i)assert(cameras->itemData(i).toInt()==ids[i]);
   assert(cameras->itemText(3).contains("Experimental"));
   assert(cameras->itemText(4)=="Tabletop: All Still Camera");
   for(int row:{3,4})assert(!cameras->itemData(row,Qt::ToolTipRole).toString().isEmpty());
   const auto* help=d.findChild<QLabel*>("xrTabletopCameraHelp");
   assert(help&&help->wordWrap()&&help->text().contains("scene change")&&help->text().contains("across rooms"));
   assert(!help->text().contains("Mario"));
  };
  const auto priorLive=XR::cameraLock;
  {
   SettingsDialog d;
   checkGeneric(d);
   assert(d.xrWorldSizeSlider->toolTip().contains("linked layer"));
   auto* cameras=d.xrGameCameraLockComboBox;
   for(int id:{5,3,0}){
    d.stereoWindowGroup->setChecked(true);
    const int row=cameras->findData(id);
    cameras->setCurrentIndex(row);
    assert(XR::cameraLock==id&&XR::stereoWindow);
    cameras->activated(row);
    assert(!XR::stereoWindow&&!d.stereoWindowGroup->isChecked());
    d.stereoWindowGroup->setChecked(true);
    cameras->activated(row);
    assert(!XR::stereoWindow);
   }
   cameras->setCurrentIndex(cameras->findData(5));
   d.stereoWindowGroup->setChecked(true);
   d.saveVRSettings();
   assert(CoreSettingsGetIntValue(SettingsID::GUI_XR_GameCameraLock)==5);
  }
  const auto genericProfile=RMGVRSettings::ProfileSection("generic-tabletop");
  {
   SettingsDialog d;
   assert(d.xrGameCameraLockComboBox->currentData().toInt()==5&&d.stereoWindowGroup->isChecked());
   d.gameSection="generic-tabletop";
   d.ShowGameVRTab();
   checkGeneric(d);
   assert(d.xrGameCameraLockComboBox->currentData().toInt()==5);
   d.xrUseGameProfile->setChecked(true);
   const int fixed=d.xrGameCameraLockComboBox->findData(3);
   d.xrGameCameraLockComboBox->setCurrentIndex(fixed);
   d.xrGameCameraLockComboBox->activated(fixed);
   assert(d.saveCurrentVRToGame());
   assert(CoreSettingsGetIntValue(SettingsID::GUI_XR_GameCameraLock,genericProfile)==3);
   assert(CoreSettingsGetIntValue(SettingsID::GUI_XR_StereoWindow,genericProfile)==0);
   assert(CoreSettingsGetIntValue(SettingsID::GUI_XR_GameCameraLock)==5);
   assert(CoreSettingsGetIntValue(SettingsID::GUI_XR_StereoWindow)==1);
  }
  {
   SettingsDialog d;
   d.gameSection="generic-tabletop";
   d.ShowGameVRTab();
   checkGeneric(d);
   assert(d.xrGameCameraLockComboBox->currentData().toInt()==3&&!d.stereoWindowGroup->isChecked());
   d.xrGameCameraLockComboBox->setCurrentIndex(d.xrGameCameraLockComboBox->findData(5));
   assert(d.saveCurrentVRToGame());
   assert(CoreSettingsGetIntValue(SettingsID::GUI_XR_GameCameraLock,genericProfile)==5);
  }
  values=globals;
  XR::cameraLock=priorLive;
  {
   SettingsDialog d;
   d.gameSection=paperMd5;
   d.currentGameHeader.CRC1=0x65eee53a;
   d.currentGameHeader.CRC2=0xed7d733c;
   d.ShowGameVRTab();
   assert(d.xrGameCameraLockComboBox->count()==6);
   const int fixedRow=d.xrGameCameraLockComboBox->findData(rmgxr::paper_tabletop::Mode);
   const int interactiveRow=d.xrGameCameraLockComboBox->findData(rmgxr::paper_tabletop::Hybrid);
   assert(fixedRow==4&&interactiveRow==3&&d.xrGameCameraLockComboBox->findData(rmgxr::camera_lock::FollowYaw)==5);
   const auto* help=d.findChild<QLabel*>("xrTabletopCameraHelp");
   assert(help&&help->wordWrap()&&help->text().contains("each room")&&help->text().contains("across rooms"));
   for(int row:{fixedRow,interactiveRow})assert(!d.xrGameCameraLockComboBox->itemData(row,Qt::ToolTipRole).toString().isEmpty());
   d.xrUseGameProfile->setChecked(true);
   d.xrGameCameraLockComboBox->setCurrentIndex(fixedRow);
   d.xrWorldYawSlider->setValue(23);
   assert(d.saveCurrentVRToGame());
   assert(CoreSettingsGetFloatValue(SettingsID::GUI_XR_WorldYaw,profile)==23.f);
   assert(CoreSettingsGetFloatValue(SettingsID::GUI_XR_WorldYaw,oldBattle)==-45.f);
   assert(CoreSettingsGetIntValue(SettingsID::GUI_XR_GameCameraLock,
       RMGVRSettings::ProfileSection(paperMd5))==rmgxr::paper_tabletop::Mode);
   assert(CoreSettingsGetIntValue(SettingsID::GUI_XR_GameCameraLock)==0);
  }
  {
   SettingsDialog d;
   d.gameSection=paperMd5;
   d.currentGameHeader.CRC1=0x65eee53a;
   d.currentGameHeader.CRC2=0xed7d733c;
   d.ShowGameVRTab();
   assert(d.xrGameCameraLockComboBox->currentData().toInt()==3);
   assert(d.xrGameCameraLockComboBox->currentText()=="Tabletop: All Still Camera");
   assert(d.xrWorldYawSlider->value()==23);
   d.xrGameCameraLockComboBox->setCurrentIndex(d.xrGameCameraLockComboBox->findData(rmgxr::paper_tabletop::Hybrid));
   assert(d.saveCurrentVRToGame());
   assert(CoreSettingsGetIntValue(SettingsID::GUI_XR_GameCameraLock,profile)==5);
   assert(CoreSettingsGetIntValue(SettingsID::GUI_XR_GameCameraLock)==0);
  }
  {
   SettingsDialog d;
   d.gameSection=paperMd5;
   d.currentGameHeader.CRC1=0x65eee53a;
   d.currentGameHeader.CRC2=0xed7d733c;
   d.ShowGameVRTab();
   assert(d.xrGameCameraLockComboBox->currentText()=="Tabletop: Interactive Camera (Recommended)");
   assert(d.xrGameCameraLockComboBox->currentData().toInt()==5);
   assert(d.xrWorldYawSlider->value()==23);
  }
  profiles=before;
  values=globals;
 }
 std::cout<<"Paper Mario Tabletop Qt PASS: fixed and hybrid modes, independent save and reload.\n";
 std::cout<<"Quest sizing Qt PASS: current runtime sizes synchronize without feedback/writes, initial rollback, explicit per-game save, globals and foreign profiles isolated.\n";
 {const auto priorMD5=activeMD5;activeMD5="inherited-camera";
  const int oldMr=CoreSettingsGetIntValue(SettingsID::GUI_XR_MixedReality),oldLock=CoreSettingsGetIntValue(SettingsID::GUI_XR_GameCameraLock);romOpen=true;XR::sizingActive=false;CoreSettingsSetValue(SettingsID::GUI_XR_GameCameraLock,0);XR::SetLiveGameCameraLock(2);
  {SettingsDialog d;d.syncQuestSizing(true);assert(d.xrGameCameraLockComboBox->currentIndex()==2&&d.initialGameCameraLock==2);for(int j=0;j<20;++j){d.xrMrMode->setCurrentIndex(0);d.syncQuestSizing();d.xrMrMode->setCurrentIndex(1);d.syncQuestSizing();assert(XR::cameraLock==2&&d.xrGameCameraLockComboBox->currentIndex()==2);}d.saveVRSettings();assert(CoreSettingsGetIntValue(SettingsID::GUI_XR_GameCameraLock)==2);d.xrLiveTuningCommitted=true;}
  {SettingsDialog d;d.syncQuestSizing(true);d.xrMrMode->setCurrentIndex(0);}assert(XR::cameraLock==2);
  CoreSettingsSetValue(SettingsID::GUI_XR_MixedReality,oldMr);CoreSettingsSetValue(SettingsID::GUI_XR_GameCameraLock,oldLock);XR::cameraLock=oldLock;romOpen=false;activeMD5=priorMD5;
 }
 {
  SettingsDialog d;assert(d.xrWorldSizeSlider->minimum()==2&&d.xrWorldSizeSlider->maximum()==6400);d.xrWorldSizeValue->setValue(1);assert(d.xrWorldSizeSlider->value()==2&&XR::world.scale==.01f);d.xrWorldSizeValue->setValue(3200);assert(XR::world.scale==32);d.xrWorldSizeValue->setValue(100);
  d.xrGameCameraLockComboBox->setCurrentIndex(2);assert(XR::cameraLock==2);d.xrWorldYawSlider->setValue(35);d.xrWorldPitchValue->setValue(-20);d.xrWorldRollSlider->setValue(15);
  const int resets=XR::controlsResets,worldCalls=XR::world.calls,oldSaves=saves;d.xrResetControlsToCameraButton->click();assert(XR::controlsResets==resets+1&&XR::world.calls==worldCalls&&XR::cameraLock==2&&saves==oldSaves&&d.xrWorldYawSlider->value()==35);
  assert(XR::yaw==35&&XR::pitch==-20&&XR::roll==15&&d.xrWorldYawValue->value()==35);
  assert(d.xrWorldYawSlider->singleStep()==1&&d.xrWorldRollValue->singleStep()==1);d.saveVRSettings();d.xrLiveTuningCommitted=true;
 }
 {SettingsDialog d;assert(d.xrGameCameraLockComboBox->currentIndex()==2);assert(d.xrWorldYawSlider->value()==35&&d.xrWorldPitchSlider->value()==-20&&d.xrWorldRollSlider->value()==15);d.on_xrWorldResetButton_clicked();assert(XR::cameraLock==0&&XR::yaw==0&&XR::pitch==0&&XR::roll==0);}
 assert(XR::cameraLock==2);
 assert(XR::yaw==35&&XR::pitch==-20&&XR::roll==15);
 {
  const auto beforeProfiles=profiles;
  const auto beforeValues=values;
  const auto wasRomOpen=romOpen;
  romOpen=true;
  const std::array<float, 3> hudBefore{24, 3, -6}, backgroundBefore{40, 2, 7}, zero{};
  XR::SetLiveLayerRotations(hudBefore, backgroundBefore);
  {
   SettingsDialog d;
   d.setupResetButton();
   d.xrModeComboBox->setCurrentIndex(2);
   d.xrWorldSizeSlider->setValue(450);
   d.xrHudSizeSlider->setValue(570);
   d.xrBackgroundGroupBox->setChecked(true);
   d.xrBackgroundCopiesSlider->setValue(3);
   d.xrBackgroundPlacementComboBox->setCurrentIndex(0);
   d.findChild<QPushButton*>("xrResetAllLayers")->click();
   assert(d.xrModeComboBox->currentIndex()==2);
   assert(near(XR::world.scale,1.f)&&near(XR::live.width,defaults[SettingsID::GUI_XR_HudWidth]));
   assert(XR::background.enabled==0&&XR::background.placement==1&&XR::background.copies==0);
   assert(XR::hudRotation==zero&&XR::backgroundRotation==zero);
   assert(profiles==beforeProfiles);
  }
  assert(XR::hudRotation==hudBefore&&XR::backgroundRotation==backgroundBefore);
  values=beforeValues;
  romOpen=wasRomOpen;
  XR::SetLiveLayerRotations({}, {});
 }
 {
  values[SettingsID::GUI_XR_MRKeyRgb]=0xff00ff;
  SettingsDialog d;assert(d.xrMrMode->count()==3&&d.xrMrMode->currentIndex()==0);d.xrMrMode->setCurrentIndex(1);d.xrMrHide->setChecked(true);assert(XR::mrMode==1&&XR::mrHide);
  auto* key=d.findChild<QPushButton*>("xrMrKeyColor");
  const auto chooseKey=[key](bool accept){
      QTimer::singleShot(0,[accept]{
          auto* picker=qobject_cast<QColorDialog*>(QApplication::activeModalWidget());
          assert(picker);
          picker->setCurrentColor(QColor("#2266aa"));
          assert(XR::mrKeyRgb==0x2266aa);
          if(accept)picker->accept();else picker->reject();
      });
      key->click();
  };
  chooseKey(false);assert(XR::mrKeyRgb==0xff00ff);
  chooseKey(true);assert(key->text().contains("#2266AA")&&XR::mrKeyRgb==0x2266aa);
  d.saveVRSettings();d.xrLiveTuningCommitted=true;
 }
 {SettingsDialog d;assert(d.xrMrMode->currentIndex()==1&&d.xrMrHide->isChecked()&&d.xrMrKeyRgb==0x2266aa);d.xrMrMode->setCurrentIndex(2);assert(XR::mrMode==2);d.findChild<QPushButton*>("xrMrResetKeyColor")->click();assert(XR::mrKeyRgb==0xff00ff);}
 assert(XR::mrMode==1&&XR::mrHide&&XR::mrKeyRgb==0x2266aa);values[SettingsID::GUI_XR_MixedReality]=0;
 {
  // Existing profiles inherit the global MR options until explicitly saved.
  const auto oldValues=values;
  const auto oldProfiles=profiles;
  const auto oldId=activeMD5;
  const bool oldOpen=romOpen;
  activeMD5="1000000000000000000000000000000F";
  romOpen=true;
  const auto profile=RMGVRSettings::ProfileSection(activeMD5);
  using Id=SettingsID;
  CoreSettingsSetValue(Id::GUI_XR_MixedReality,2);
  CoreSettingsSetValue(Id::GUI_XR_MRHideBackdrop,true);
  CoreSettingsSetValue(Id::GUI_XR_UseGameProfile,profile,true);
  assert(RMGVRSettings::MixedReality(profile)==2&&RMGVRSettings::HideBackdrop(profile));
  {
   SettingsDialog d;
   d.gameSection=activeMD5;
   d.ShowGameVRTab();
   assert(d.xrMrMode->currentIndex()==2&&d.xrMrHide->isChecked());
   d.xrMrMode->setCurrentIndex(0);
   d.xrMrHide->setChecked(false);
   assert(d.saveCurrentVRToGame());
   assert(RMGVRSettings::MixedReality(profile)==0&&!RMGVRSettings::HideBackdrop(profile));
   assert(RMGVRSettings::MixedReality({})==2&&RMGVRSettings::HideBackdrop({}));
  }
  // A successful headset save updates the open game editor and its Cancel point.
  CoreSettingsSetValue(Id::GUI_XR_UseGameProfile,profile,false);
  {
   SettingsDialog d;
   d.gameSection=activeMD5;
   d.ShowGameVRTab();
   assert(!d.xrUseGameProfile->isChecked());
   CoreSettingsSetValue(Id::GUI_XR_UseGameProfile,profile,true);
   XR::quick={0,false,1,true,1.3f,0,1,2,1};
   XR::cameraLock=1;
   d.syncQuestSizing();
   assert(d.xrUseGameProfile->isChecked()&&d.xrMrMode->currentIndex()==0&&!d.xrMrHide->isChecked());
   d.xrMrMode->setCurrentIndex(2);
  }
  assert(XR::mrMode==0&&!XR::mrHide&&XR::cameraLock==1);
  {
   SettingsDialog global;
   global.syncQuestSizing(true);
   assert(global.xrMrMode->currentIndex()==2&&global.xrMrHide->isChecked());
  }
  XR::quick={};activeMD5=oldId;romOpen=oldOpen;
  values=oldValues;profiles=oldProfiles;
 }
 std::cout<<"MR settings Qt PASS: three global modes, live world/screen selection, background toggle, explicit save/reload, Cancel restores.\n";
 {
  const bool wasOpen=romOpen;romOpen=true;XR::activeMode=7;
  const auto modeBefore=CoreSettingsGetIntValue(SettingsID::GUI_XR_Mode);
  {SettingsDialog d;assert(d.xrModeComboBox->currentIndex()==7);
   d.saveVRSettings();d.xrLiveTuningCommitted=true;
   assert(CoreSettingsGetIntValue(SettingsID::GUI_XR_Mode)==modeBefore);}
  {SettingsDialog d;d.initialXrMode=7;assert(d.xrModeComboBox->currentIndex()==7);d.xrModeComboBox->setCurrentIndex(2);assert(XR::requestedMode==2);}
  assert(XR::requestedMode==7);XR::activeMode=-1;romOpen=wasOpen;
  std::cout<<"Live mode settings Qt PASS: active standalone backend shown instead of saved profile mode, selection requests immediately, Cancel queues original backend\n";
 }
 {
  app.setFont(QFont("Segoe UI",10));SettingsDialog d;d.xrModeComboBox->setCurrentIndex(2);const auto priorValues=values;const auto priorProfiles=profiles;
  d.xrProfileLabel->setObjectName("xrProfileLabel");d.xrProfileLabel->setText("Global VR settings");d.xrSaveToGame->setObjectName("xrSaveToGame");d.xrSaveToGame->setText("Save to per-game settings");
  d.xrSaveToGame->setEnabled(false);
  d.vrPageLayout->removeWidget(d.vrScrollArea);d.vrPageLayout->addWidget(d.xrProfileLabel);d.vrPageLayout->addWidget(d.xrSaveToGame);
  auto*tabs=new QTabWidget(d.vrTab);tabs->addTab(d.vrScrollArea,"VR settings");auto*fixes=new QWidget;fixes->setObjectName("xrFixesPage");tabs->addTab(fixes,"VR fixes");tabs->addTab(d.xrMixedRealityPage,"Mixed reality");d.vrPageLayout->addWidget(tabs);
  {
   using namespace XR::quest;
   {QSettings file(BindingFile(),QSettings::IniFormat);file.clear();file.sync();}ApplySavedBindings();
   const auto before=LoadBindings();
   {QuestBindingsWidget w(nullptr);auto*button=w.findChild<QComboBox*>("questBinding0");button->setCurrentIndex(7);assert(Bindings::Unpack(liveBindings.load()).buttons[0]==7);}
   assert(liveBindings.load()==before.Pack());assert(LoadBindings().Pack()==before.Pack());
   {QuestBindingsWidget w(nullptr);w.findChild<QComboBox*>("questBinding0")->setCurrentIndex(7);w.findChild<QComboBox*>("questBinding10")->setCurrentIndex(2);assert(w.Commit());}
   assert(LoadBindings().buttons[0]==7&&LoadBindings().left==2);
   {QuestBindingsWidget w(nullptr);w.findChild<QPushButton*>("questBindingsReset")->click();assert(w.Current().Pack()==Bindings{}.Pack());}
   assert(LoadBindings().buttons[0]==7&&Bindings::Unpack(liveBindings.load()).buttons[0]==7);
   assert(SaveBindings({}));liveBindings.store(Bindings{}.Pack());
   const auto oldRom=romOpen;const auto oldMD5=activeMD5;
   const std::string gameA="AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA",gameB="BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB";
   romOpen=true;activeMD5=gameA;ApplySavedBindings();
   assert(!HasGameBindings(gameA)&&EffectiveBindings(gameA).Pack()==Bindings{}.Pack());
   {QuestBindingsWidget w(nullptr);w.SetGameScope(gameA);auto*enabled=w.findChild<QCheckBox*>("questUseGameBindings");auto*button=w.findChild<QComboBox*>("questBinding0");
    assert(!enabled->isChecked()&&!button->isEnabled());enabled->setChecked(true);button->setCurrentIndex(7);assert(Bindings::Unpack(liveBindings.load()).buttons[0]==7);}
   assert(!HasGameBindings(gameA)&&liveBindings.load()==Bindings{}.Pack());
   {QuestBindingsWidget w(nullptr);w.SetGameScope(gameA);w.findChild<QCheckBox*>("questUseGameBindings")->setChecked(true);w.findChild<QComboBox*>("questBinding0")->setCurrentIndex(7);assert(w.Commit());}
   assert(HasGameBindings(gameA)&&EffectiveBindings(gameA).buttons[0]==7&&LoadBindings().buttons[0]==8);
   {QuestBindingsWidget w(nullptr);w.findChild<QComboBox*>("questBinding0")->setCurrentIndex(6);assert(Bindings::Unpack(liveBindings.load()).buttons[0]==7);assert(w.Commit());}
   assert(LoadBindings().buttons[0]==6&&EffectiveBindings(gameA).buttons[0]==7&&EffectiveBindings(gameB).buttons[0]==6);
   {QuestBindingsWidget w(nullptr);w.SetGameScope(gameA);auto*enabled=w.findChild<QCheckBox*>("questUseGameBindings");enabled->setChecked(false);assert(w.Current().buttons[0]==6&&Bindings::Unpack(liveBindings.load()).buttons[0]==6);assert(w.Commit());}
   assert(!HasGameBindings(gameA)&&LoadGameBindings(gameA).buttons[0]==7&&EffectiveBindings(gameA).buttons[0]==6);
   {QuestBindingsWidget w(nullptr);w.SetGameScope(gameA);w.findChild<QCheckBox*>("questUseGameBindings")->setChecked(true);assert(w.Current().buttons[0]==7);}
   assert(!HasGameBindings(gameA)&&Bindings::Unpack(liveBindings.load()).buttons[0]==6);
   {QuestBindingsWidget w(nullptr);w.SetGameScope(gameB);w.findChild<QCheckBox*>("questUseGameBindings")->setChecked(true);w.findChild<QComboBox*>("questBinding0")->setCurrentIndex(4);assert(Bindings::Unpack(liveBindings.load()).buttons[0]==6);assert(w.Commit());}
   assert(EffectiveBindings(gameB).buttons[0]==4&&EffectiveBindings(gameA).buttons[0]==6&&LoadBindings().buttons[0]==6);
   activeMD5=gameB;ApplySavedBindings();assert(Bindings::Unpack(liveBindings.load()).buttons[0]==4);
   {QuestBindingsWidget w(nullptr);w.findChild<QComboBox*>("questBinding0")->setCurrentIndex(8);assert(w.SaveForGame(gameA));w.findChild<QComboBox*>("questBinding0")->setCurrentIndex(9);}
   assert(EffectiveBindings(gameA).buttons[0]==8&&LoadBindings().buttons[0]==6&&Bindings::Unpack(liveBindings.load()).buttons[0]==4);
   // Actual production dialog entry/save hook owns the same profile as scene settings.
   {SettingsDialog profile;profile.gameSection=gameA;profile.ShowGameVRTab();auto*w=static_cast<QuestBindingsWidget*>(profile.findChild<QGroupBox*>("xrQuestBindings"));
    assert(w->findChild<QCheckBox*>("questUseGameBindings")->isChecked()&&w->Current().buttons[0]==8);w->findChild<QComboBox*>("questBinding0")->setCurrentIndex(5);assert(profile.saveCurrentVRToGame());}
   assert(EffectiveBindings(gameA).buttons[0]==5&&LoadBindings().buttons[0]==6&&EffectiveBindings(gameB).buttons[0]==4);
   romOpen=oldRom;activeMD5=oldMD5;{QSettings file(BindingFile(),QSettings::IniFormat);file.clear();file.sync();}ApplySavedBindings();
   values=priorValues;profiles=priorProfiles;
   std::cout<<"Quest game profiles Qt PASS: missing profiles inherit, live toggles/Cancel, independent A/B snapshots, global fallback updates, disabled override retained, inactive profile cannot change active controls, startup selection and production per-game Save hook.\n";
   std::cout<<"Quest binding Qt PASS: live button/stick edits, Cancel rollback, explicit save/reload, reset preview and Cancel; isolated temporary config.\n";
  }
  d.setupHunterFixture(tabs);
  tabs->setObjectName("xrSettingsTabs");
  VRSettingsPresentation::Arrange(&d,static_cast<Ui::SettingsDialog&>(d),tabs,d.stereoWindowGroup);
  assert(values==priorValues&&profiles==priorProfiles);assert(d.xrModeComboBox->count()==8&&d.xrModeComboBox->currentIndex()==2);assert(d.xrModeComboBox->itemText(2)=="Native VR (OpenXR)");assert(tabs->count()==5&&tabs->tabText(1)=="Controllers"&&tabs->widget(4)==fixes);
  assert(tabs->tabText(3)=="Shader Hunter");
  d.ShowShaderHunter();
  assert(tabs->currentIndex()==3&&d.xrHunterPanel&&!d.xrHunterPanel->isWindow()&&tabs->widget(3)->isAncestorOf(d.xrHunterPanel));
  assert(!d.findChild<QPushButton*>("xrOpenShaderHunter"));
  auto*scene=d.findChild<QTabWidget*>("xrSceneTabs");assert(scene&&scene->count()==3);assert(d.xrGroupBox->isAncestorOf(d.xrWorldGroupBox)&&d.xrGroupBox->isAncestorOf(d.xrHudGroupBox)&&d.xrGroupBox->isAncestorOf(d.xrBackgroundGroupBox));
  assert(!d.findChild<QCheckBox*>("xrShowAdvancedModes"));auto*list=qobject_cast<QListView*>(d.xrModeComboBox->view());assert(list);for(int i=3;i<=6;++i)assert(list->isRowHidden(i));assert(!list->isRowHidden(2)&&!list->isRowHidden(7));d.xrModeComboBox->setCurrentIndex(3);assert(d.xrModeComboBox->currentIndex()==3&&list->isRowHidden(3));d.xrModeComboBox->setCurrentIndex(2);
  for(int i=3;i<=6;++i)
   assert(!(d.xrModeComboBox->model()->flags(d.xrModeComboBox->model()->index(i,0))&Qt::ItemIsEnabled));
  QKeyEvent nextMode(QEvent::KeyPress,Qt::Key_Down,Qt::NoModifier);
  QApplication::sendEvent(d.xrModeComboBox,&nextMode);
  assert(d.xrModeComboBox->currentIndex()==7);
  QKeyEvent previousMode(QEvent::KeyPress,Qt::Key_Up,Qt::NoModifier);
  QApplication::sendEvent(d.xrModeComboBox,&previousMode);
  assert(d.xrModeComboBox->currentIndex()==2);
  d.xrGroupBox->setEnabled(false);assert(!d.xrWorldSizeValue->isEnabled());d.xrGroupBox->setEnabled(true);assert(d.xrWorldSizeValue->isEnabled());
  if (InterfacePreview::Enabled()) {
   const auto nav = [&](const QString& label) {
    for (auto* button : d.vrTab->findChildren<QPushButton*>())
     if (button->isCheckable() && button->text() == label) return button;
    return static_cast<QPushButton*>(nullptr);
   };
   assert(nav("World") && nav("Background") && nav("Display") && nav("Controllers"));
   assert(nav("Shader Hunter"));nav("Shader Hunter")->click();assert(tabs->currentIndex()==3);
   nav("Display")->click();
   auto* resolution=d.findChild<QWidget*>("xrResolutionScaleRow");
   assert(scene->isHidden() && !d.xrModeComboBox->isHidden());
   assert(resolution&&!resolution->isHidden());
   nav("World")->click();
   assert(tabs->currentIndex() == 0 && scene->currentIndex() == 0 && !scene->isHidden());
   assert(d.xrModeComboBox->isHidden()&&resolution->isHidden());
   nav("Background")->click();assert(scene->currentIndex() == 2);
   nav("Controllers")->click();assert(tabs->currentIndex() == 1);
   nav("Display")->click();assert(tabs->currentIndex() == 0 && scene->isHidden());
   assert(d.xrModeComboBox->currentIndex() == 2 && values == priorValues && profiles == priorProfiles);
   assert(!d.xrStereoStrengthSlider->isVisibleTo(d.xrGroupBox)&&d.xrSbsEyeShiftLabel->isHidden());
   assert(d.xrScreenDistanceLabel->isHidden()&&!d.stereoWindowGroup->isHidden());
   d.xrModeComboBox->setCurrentIndex(1);
   assert(!d.xrScreenDistanceLabel->isHidden()&&d.stereoWindowGroup->isHidden()&&resolution->isHidden());
   nav("World")->click();
   assert(d.xrScreenDistanceLabel->isHidden());
   nav("Display")->click();
   assert(!d.xrScreenDistanceLabel->isHidden()&&!d.xrStereoConvergenceSlider->isVisibleTo(d.xrGroupBox));
   d.xrModeComboBox->setCurrentIndex(2);
   std::cout << "Native preview navigation PASS: original controls and saved state retained\n";
  }
  d.ShowVRTab();d.resize(940,760);d.show();app.processEvents();assert(d.grab().save("Tests/XR/results/vr-settings-1.23H.png"));tabs->setCurrentIndex(1);app.processEvents();assert(d.grab().save("Tests/XR/results/vr-controllers-1.23H.png"));tabs->setCurrentIndex(0);scene->setCurrentIndex(2);app.processEvents();assert(d.grab().save("Tests/XR/results/vr-background-1.23H.png"));
  d.resize(680,560);app.processEvents();assert(d.grab().save("Tests/XR/results/vr-compact-1.23H.png"));assert(values==priorValues&&profiles==priorProfiles);
  d.gameSection="A722F8161FF489943191330BF8416496";
  d.currentGameHeader.CRC1=0x65eee53a;
  d.currentGameHeader.CRC2=0xed7d733c;
  d.currentGameSettings.GoodName="Paper Mario (U) [!]";
  d.ShowGameVRTab();
  d.xrUseGameProfile->setChecked(true);
  d.xrModeComboBox->setCurrentIndex(2);
  d.xrGameCameraLockComboBox->setCurrentIndex(d.xrGameCameraLockComboBox->findData(rmgxr::paper_tabletop::Hybrid));
  for(auto* button:d.vrTab->findChildren<QPushButton*>())
   if(button->isCheckable()&&button->text()=="World")button->click();
  tabs->setCurrentIndex(0);scene->setCurrentIndex(0);d.resize(940,760);app.processEvents();
  auto* cameraHelp=d.findChild<QLabel*>("xrTabletopCameraHelp");
  assert(cameraHelp->isVisible());
  for(auto* scroll:d.findChildren<QScrollArea*>())
   if(scroll->isAncestorOf(cameraHelp))scroll->ensureWidgetVisible(cameraHelp);
  app.processEvents();
  assert(d.grab().save("Tests/XR/results/vr-paper-tabletop.png"));
  std::cout<<"VR presentation Qt PASS: stable8mode IDs, experimental modes hidden without toggle, saved IDs retained, no settings writes, original profile/enable ownership,3scene tabs/controllers page, four screenshots\n";
 }
 std::cout<<"VR Qt fixture PASS: production UI/tab ownership, slider auto-connections and units, live XR calls without save, persistence/reload, defaults and destructor rollback; actual menu-open pause/resume behavior on both entry paths; screenshot saved.\n";
}
