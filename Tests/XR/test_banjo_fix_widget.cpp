#include "../../Source/RMG/UserInterface/Widget/VRFixesWidget.hpp"
#include <QApplication>
#include <cassert>
#include <map>
#include <iostream>
static std::map<std::pair<SettingsID,std::string>,bool> settings;
static std::map<std::pair<SettingsID,std::string>,int> rates;
int CoreSettingsGetDefaultIntValue(SettingsID id){return id==SettingsID::GUI_XR_GameFPS?60:id==SettingsID::GUI_XR_BTScenes?1:0;}
int CoreSettingsGetIntValue(SettingsID id,std::string section){auto i=rates.find({id,section});return i==rates.end()?CoreSettingsGetDefaultIntValue(id):i->second;}
bool CoreSettingsSetValue(SettingsID id,std::string section,int value){rates[{id,section}]=value;return true;}
bool CoreSettingsGetBoolValue(SettingsID id,std::string section){auto i=settings.find({id,section});return i==settings.end()?id==SettingsID::GUI_XR_FixWorldVisibility:i->second;}
bool CoreSettingsSetValue(SettingsID id,std::string section,bool value){settings[{id,section}]=value;return true;}
int main(int argc,char**argv){
 QApplication app(argc,argv);
 constexpr bool dev=RMGVRFixes::DeveloperInterpolation;
 const std::string md5="B29599651A13F681C9923D69354BF4A3";
 UserInterface::Widget::VRFixesWidget banjo(md5,"Banjo-Kazooie");
 auto checkBanjo=[&](UserInterface::Widget::VRFixesWidget& w,const std::string& rom,const char* name,bool bk) {
   auto* c=w.findChild<QComboBox*>(name);
   assert(c&&c->count()==3&&w.findChildren<QComboBox*>().size()==(dev?4:3)&&w.findChildren<QCheckBox*>().isEmpty());
   auto* scenes=w.findChild<QComboBox*>(bk?RMGVRFixes::BKScenesEnv:RMGVRFixes::BTScenesEnv);
   assert(scenes&&scenes->accessibleName()=="Cutscenes & conversations");
   assert(scenes->currentData().toInt()==(bk?0:1)&&scenes->isEnabled());
   assert(!w.findChild<QComboBox*>(bk?RMGVRFixes::BTScenesEnv:RMGVRFixes::BKScenesEnv));
   assert(c->accessibleName()=="Disable culling");
   assert(c->itemText(0)=="Enabled"&&c->itemText(1)=="Adaptive"&&c->itemText(2)=="Disabled");
   auto section=RMGVRSettings::ProfileSection(rom);
   const auto key=std::make_pair(SettingsID::GUI_XR_FixBanjoVisibility,section);
   const auto fixed=std::make_pair(SettingsID::GUI_XR_FixBanjoNoBudget,section);
   assert(c->currentIndex()==2);
   settings[key]=true;w.Reload();
   assert(c->currentIndex()==1&&!settings.count(fixed));
   for(int index:{0,1,2,1}){
      c->setCurrentIndex(index);
      assert(!c->toolTip().isEmpty()&&c->accessibleDescription()==c->toolTip());
      w.SaveForGame(rom);w.Reload();assert(c->currentIndex()==index);
      assert(settings.at(key)==(index!=2)&&settings.at(fixed)==(index==0));
      RMGVRFixes::Session s(rom,false,[&](SettingsID k){return CoreSettingsGetBoolValue(k,section);});
      assert(std::string(std::getenv("RMG_XR_BANJO_CULL_MODE"))==(index==0?"enabled":index==1?"adaptive":"disabled"));
      assert(std::string(std::getenv(name))==(index==2?"0":"1"));
      assert(std::string(std::getenv("RMG_XR_BANJO_WORLD_CULL"))==(bk&&index!=2?"1":"0"));
   }
   w.Reload(true);assert(c->currentIndex()==2); w.Reload();assert(c->currentIndex()==1);
 };
 checkBanjo(banjo,md5,"RMG_XR_KAZOOIE_CULL",true);
 const std::string tooieHash="40E98FAA24AC3EBE1D25CB5E5DDF49E4";
 UserInterface::Widget::VRFixesWidget tooie(tooieHash,"Tooie");
 checkBanjo(tooie,tooieHash,"RMG_XR_TOOIE_CULL",false);
 {
    UserInterface::Widget::VRFixesWidget live(md5,"Banjo-Kazooie");
    int pending=-1,undo=0;
    live.BindLive([&](int mode,int token){
        if(token){undo=token;pending=-1;return 1;}
        pending=mode;return 40+mode;
    });
    auto* combo=live.findChild<QComboBox*>();
    live.Reload();assert(pending==-1);
    for(int i:{0,1,2}){
        combo->setCurrentIndex(i);combo->activated(i);
        assert(pending==2-i);
    }
    live.RevertPreview();assert(pending==-1 && undo==42);
    combo->setCurrentIndex(1);combo->activated(1);
    live.SaveForGame(md5);live.RevertPreview();
    assert(pending==1);
 }
 {
    const auto saved=rates;
    // An existing profile explicitly set to Original keeps that choice.
    rates[{SettingsID::GUI_XR_GameFPS,RMGVRSettings::ProfileSection(md5)}]=0;
    const auto original=rates;
    UserInterface::Widget::VRFixesWidget live(md5,"Banjo-Kazooie");
    int game=0,frames=0,gameCalls=0,frameCalls=0;
    live.BindLiveRates([&](int value,int token){
        ++gameCalls;
        const int old=100+game;
        game=token?token-100:value;
        return old;
    },[&](int value,int token){
        ++frameCalls;
        const int old=200+frames;
        frames=token?token-200:value;
        return old;
    });
    auto select=[&](const char* name,int value){
        auto* field=live.findChild<QComboBox*>(name);
        assert(field&&field->findData(value)>=0);
        field->setCurrentIndex(field->findData(value));
        field->activated(field->currentIndex());
    };
    int scenes=0;
    live.BindLiveScenes([&](int value,int token){
        const int old=300+scenes;
        scenes=token?token-300:value;
        return old;
    },[&](){return scenes;});
    live.Reload();assert(!gameCalls&&!frameCalls);
    auto* scene=live.findChild<QComboBox*>(RMGVRFixes::BKScenesEnv);
    assert(scene&&!scene->isEnabled());
    select(RMGVRFixes::GameFPSEnv,60);
    assert(game==60&&!frameCalls&&scene->isEnabled());
    select(RMGVRFixes::BKScenesEnv,1);assert(scenes==1);
    if constexpr(dev)for(int target:{60,120,-1}) {
        select(RMGVRFixes::InterpolationEnv,target);
        assert(gameCalls==1&&frames==target);
    }
    live.SaveForGame(tooieHash);
    live.RevertPreview();live.RevertPreview();
    assert(!scenes&&game==0&&frames==0&&gameCalls==2&&frameCalls==(dev?4:0)&&rates==original);
    if constexpr(dev)select(RMGVRFixes::InterpolationEnv,-1);
    assert(gameCalls==2);
    select(RMGVRFixes::GameFPSEnv,60);
    live.SaveForGame(md5);live.RevertPreview();
    assert(game==60&&frames==(dev?-1:0));
    live.Reload(true);assert(game==60&&frames==0);
    live.RevertPreview();assert(game==60&&frames==(dev?-1:0));
    live.Reload(); // Reopen with the saved culling mode after cancelling Reset.
    select(RMGVRFixes::GameFPSEnv,-1);
    assert(game==-1&&frames==(dev?-1:0));
    live.RevertPreview();assert(game==60&&frames==(dev?-1:0));
    select(RMGVRFixes::GameFPSEnv,-1);
    live.SaveForGame(md5);live.Reload();live.RevertPreview();
    assert(game==-1&&frames==(dev?-1:0));
    select(RMGVRFixes::GameFPSEnv,0);
    live.RevertPreview();assert(game==-1&&frames==(dev?-1:0));
    select(RMGVRFixes::BKScenesEnv,1);
    live.SaveForGame(md5);live.Reload();live.RevertPreview();
    assert(scenes==1&&scene->currentData().toInt()==1);
    assert(rates.at({SettingsID::GUI_XR_BKScenes,RMGVRSettings::ProfileSection(md5)})==1);
    rates=saved;
 }
 {
    const auto section=RMGVRSettings::ProfileSection(tooieHash);
    UserInterface::Widget::VRFixesWidget live(tooieHash,"Tooie");
    int scenes=1;
    live.BindLiveScenes([&](int value,int token){
        const int old=100+scenes;
        scenes=token?token-100:value;
        return old;
    },[&](){return scenes;});
    auto* scene=live.findChild<QComboBox*>(RMGVRFixes::BTScenesEnv);
    auto* game=live.findChild<QComboBox*>(RMGVRFixes::GameFPSEnv);
    assert(scene&&scene->currentText()=="60 FPS");
    game->setCurrentIndex(game->findData(0));assert(!scene->isEnabled());
    game->setCurrentIndex(game->findData(-1));assert(scene->isEnabled());
    scene->setCurrentIndex(0);scene->activated(0);assert(!scenes);
    live.SaveForGame(md5);live.RevertPreview();assert(scenes==1);
    scene->activated(0);live.SaveForGame(tooieHash);live.RevertPreview();
    assert(!scenes&&!rates.at({SettingsID::GUI_XR_BTScenes,section}));
    assert(!rates.count({SettingsID::GUI_XR_BKScenes,section}));
    UserInterface::Widget::VRFixesWidget reopened(tooieHash,"Tooie");
    assert(reopened.findChild<QComboBox*>(RMGVRFixes::BTScenesEnv)->currentText()=="Original");
    live.Reload(true);assert(scenes==1&&scene->currentData().toInt()==1);
    live.RevertPreview();assert(!scenes);
 }
 tooie.findChild<QComboBox*>()->setCurrentIndex(0);tooie.Save();
 banjo.Reload();assert(banjo.findChild<QComboBox*>()->currentIndex()==1);
 UserInterface::Widget::VRFixesWidget conker("00E2920665F2329B95797A7EAABC2390","Conker");assert(conker.findChildren<QCheckBox*>().size()==3);
 UserInterface::Widget::VRFixesWidget unsupported("not-supported","Other revision");assert(unsupported.findChildren<QCheckBox*>().isEmpty());
 for(auto* c:conker.findChildren<QCheckBox*>())assert(c->text().contains("culling"));
 auto* sky=conker.findChild<QCheckBox*>("RMG_XR_CONKER_SKY_SECTORS");
 auto* side=conker.findChild<QCheckBox*>("RMG_XR_CONKER_SKY_HORIZONTAL");
 assert(sky&&side&&!side->isEnabled());sky->setChecked(true);assert(side->isEnabled());
 for(auto hash:{"20B854B239203BAF6C961B850A4A51A2","45676429EF6B90E65B517129B700308E"}){
    UserInterface::Widget::VRFixesWidget mario(hash,"Mario");
    auto* c=mario.findChild<QCheckBox*>("RMG_XR_SM64_CULL_PROFILE");
    assert(c && c->isChecked() && c->text()=="Reduce object culling");
 }
 UserInterface::Widget::VRFixesWidget dk("9EC41ABF2519FC386CADD0731F6E868C","DK64");
 const auto profile=RMGVRSettings::ProfileSection("9EC41ABF2519FC386CADD0731F6E868C");
 auto* d=dk.findChild<QComboBox*>("RMG_XR_DK64_WORLD_VISIBILITY");
 auto* description=dk.findChild<QLabel*>("dk64CullingDescription");
 assert(d&&description&&d->count()==3&&dk.findChildren<QCheckBox*>().isEmpty());
 assert(d->accessibleName()=="Disable culling");
 assert(d->itemText(0)=="Enabled"&&d->itemText(1)=="Adaptive (recommended)"&&d->itemText(2)=="Disabled");
 assert(d->currentData().toInt()==0&&d->currentIndex()==2&&!description->text().isEmpty());
 assert(conker.findChildren<QComboBox*>().isEmpty()&&unsupported.findChildren<QComboBox*>().isEmpty());
 const auto on=std::make_pair(SettingsID::GUI_XR_FixDK64Visibility,profile);
 const auto extra=std::make_pair(SettingsID::GUI_XR_FixDK64NoBudget,profile);
 auto launch=[&]{
   RMGVRFixes::Session s("9EC41ABF2519FC386CADD0731F6E868C",false,[&](SettingsID k){return CoreSettingsGetBoolValue(k,profile);});
   return std::string(std::getenv("RMG_XR_DK64_WORLD_VISIBILITY"));
 };
 const auto original=settings;
 settings[on]=true;dk.Reload(); // old on/off-only profile
 assert(d->currentIndex()==1&&!settings.count(extra)&&launch()=="1");
 for(int index:{0,1,2,0}) {
    const auto before=description->text();
    d->setCurrentIndex(index);
    assert(description->text()!=before&&description->text()==d->toolTip());
    assert(description->text()==d->accessibleDescription());
    dk.Save();
    assert(settings.at(on)==(index!=2)&&settings.at(extra)==(index==0));
    assert(launch()==std::to_string(2-index));
    dk.Reload(true);assert(d->currentIndex()==2);
    dk.Reload();assert(d->currentIndex()==index);
 }
 UserInterface::Widget::VRFixesWidget reopened("9EC41ABF2519FC386CADD0731F6E868C","DK64");
 assert(reopened.findChild<QComboBox*>()->currentIndex()==0);
 settings[on]=false;dk.Reload(); // stale secondary key cannot override the main switch
 assert(d->currentIndex()==2&&launch()=="0");
 dk.Reload(true);dk.Save();
 assert(!settings.at(on)&&!settings.at(extra));
 {
    using W=UserInterface::Widget::VRFixesWidget;
    W panel(RMGVRFixes::DK64US,"DK64");
    W::LiveChoices state{3,-2,2,-2};
    int sends=0;
    panel.BindOverlay([&](int v,int undo){
        const int token=state.overlay+1;
        state.overlay=undo?undo-1:v;
        ++sends;return token;
    },[&]{return state;});
    auto* overlay=panel.findChild<QComboBox*>("PerformanceOverlay");
    auto* visibility=panel.findChild<QComboBox*>("RMG_XR_DK64_WORLD_VISIBILITY");
    assert(overlay && overlay->currentData().toInt()==3);
    assert(visibility && visibility->currentData().toInt()==2 && !sends);
    state.culling=1;
    panel.SyncPerformance();
    assert(visibility->currentData().toInt()==1 && !sends);
    overlay->setCurrentIndex(1);overlay->activated(1);
    assert(sends==1 && state.overlay==1);
    panel.RevertPreview();assert(state.overlay==3 && sends==2);
    panel.SyncPerformance();
    overlay->setCurrentIndex(2);overlay->activated(2);
    state.overlay=0;
    panel.SyncPerformance(true);panel.RevertPreview();
    assert(state.overlay==0 && overlay->currentData().toInt()==0 && sends==3);
    panel.SaveForGame(RMGVRFixes::DK64US);
    assert(rates.at({SettingsID::GUI_XR_PerformanceOverlay,profile})==0 && launch()=="1");
 }
 settings.erase(on);settings.erase(extra);assert(settings==original);
 std::cout<<"DK64 dropdown PASS: legacy migration, labels, toggle, save, reload, reset, per-ROM and launch routing\n";
 UserInterface::Widget::VRFixesWidget paper("A722F8161FF489943191330BF8416496","Paper Mario");
 assert(paper.findChildren<QCheckBox*>().isEmpty());
 bool automatic=false;
 for(auto* label:paper.findChildren<QLabel*>())automatic|=label->text().contains("Automatic world culling");
 assert(automatic);paper.Save();
 {
   using namespace RMGVRFixes;
   UserInterface::Widget::VRFixesWidget global("","");
   assert(global.findChildren<QComboBox*>().isEmpty());
   for(auto* w:{&dk,&paper,&conker,&unsupported}) {
      assert(!w->findChild<QComboBox*>(GameFPSEnv));
      assert(!w->findChild<QComboBox*>(BKScenesEnv)&&!w->findChild<QComboBox*>(BTScenesEnv));
      assert(!w->findChild<QComboBox*>(InterpolationEnv));
   }
   auto rate=[&](const std::string& hash,bool network=false){
      return FrameRates::AtLaunch(hash,network,[&](SettingsID id){
         return CoreSettingsGetIntValue(id,RMGVRSettings::ProfileSection(hash));
      });
   };
   _putenv_s(BKScenesEnv,"original");
   _putenv_s(BTScenesEnv,"original-bt");
   _putenv_s(GameFPSEnv,"previous");
   _putenv_s(InterpolationEnv,"prior");
   for(const auto& hash:{md5,tooieHash}){
      const auto section=RMGVRSettings::ProfileSection(hash);
      rates.erase({SettingsID::GUI_XR_GameFPS,section});
      rates.erase({SceneSetting(hash),section});
      assert(rate(hash).scenes==(hash==tooieHash?1:0)&&rate(hash,true).scenes==0);
      rates.erase({SettingsID::GUI_XR_InterpolationFPS,section});
      assert(rate(hash).game==60 && rate(hash).interpolation==0);
      assert(rate(hash,true).game==0 && rate(hash,true).interpolation==0);
      UserInterface::Widget::VRFixesWidget w(hash,"Banjo");
      auto* game=w.findChild<QComboBox*>(GameFPSEnv);
      auto* interpolated=w.findChild<QComboBox*>(InterpolationEnv);
      assert(game&&game->count()==3&&game->currentData().toInt()==60);
      assert(game->itemText(game->findData(-1)).contains("Adaptive 60"));
      if(!dev){
         assert(!interpolated);
         for(auto* label:w.findChildren<QLabel*>())
            assert(!label->text().contains("interpolation",Qt::CaseInsensitive));
         rates[{SettingsID::GUI_XR_InterpolationFPS,section}]=120;
         w.Reload(true);
         assert(!w.findChild<QComboBox*>(InterpolationEnv));
         w.Reload(); // Save the live profile, not the reset culling defaults.
         w.SaveForGame(hash);
         assert(settings==original);
         assert(CoreSettingsGetIntValue(SettingsID::GUI_XR_InterpolationFPS,section)==120);
         assert(rate(hash).interpolation==0);
         FrameRates stale;stale.interpolation=120;
         Session launch(hash,false,[](SettingsID){return false;},stale);
         assert(std::string(std::getenv(InterpolationEnv))=="0");
         continue;
      }
      assert(interpolated&&interpolated->count()==4&&interpolated->currentData().toInt()==0);
      assert(interpolated->accessibleName().contains("highly experimental"));
      assert(interpolated->currentText().contains("recommended"));
      assert(interpolated->accessibleDescription()==interpolated->toolTip());
      assert(interpolated->toolTip().contains("shake or jump"));
      bool visibleWarning=false;
      for(auto* label:w.findChildren<QLabel*>())
         visibleWarning |= label->text()==interpolated->toolTip();
      assert(visibleWarning);
      game->setCurrentIndex(game->findData(AdaptiveGameFPS));
      w.SaveForGame(hash);
      w.Reload();
      assert(rate(hash).game==AdaptiveGameFPS && rate(hash).interpolation==0);
      game->setCurrentIndex(game->findData(0));
      w.SaveForGame(hash);
      game->setCurrentIndex(game->findData(60));
      w.SaveForGame(hash==md5?tooieHash:md5);
      assert(rate(hash).game==0);
      auto* scenes=w.findChild<QComboBox*>(hash==md5?BKScenesEnv:BTScenesEnv);
      scenes->setCurrentIndex(0);w.SaveForGame(hash);assert(rate(hash).scenes==0);
      scenes->setCurrentIndex(1);
      for(int timing:{-1,0,60})for(int target:{60,120,-1,0}){
         game->setCurrentIndex(game->findData(timing));
         interpolated->setCurrentIndex(interpolated->findData(target));
         w.SaveForGame(hash);w.Reload();
         assert(game->currentData().toInt()==timing&&interpolated->currentData().toInt()==target);
         for(bool network:{false,true}) {
            // The native culling guard may be off in flat mode. Guest timing is independent.
            Session launch(hash,true,[](SettingsID){return false;},rate(hash,network));
            assert(std::string(std::getenv(BKScenesEnv))==(!network&&hash==md5?"1":"0"));
            assert(std::string(std::getenv(BTScenesEnv))==(!network&&hash==tooieHash?"1":"0"));
            assert(std::string(std::getenv(GameFPSEnv))==std::to_string(network?0:timing));
            assert(std::string(std::getenv(InterpolationEnv))==std::to_string(network?0:target));
         }
         assert(std::string(std::getenv(BKScenesEnv))=="original");
         assert(std::string(std::getenv(BTScenesEnv))=="original-bt");
         assert(std::string(std::getenv(GameFPSEnv))=="previous"&&std::string(std::getenv(InterpolationEnv))=="prior");
      }
      w.Reload(true);
      assert(game->currentData().toInt()==60&&interpolated->currentIndex()==0&&rate(hash).game==60);
      rates[{SettingsID::GUI_XR_GameFPS,section}]=120;
      rates[{SettingsID::GUI_XR_InterpolationFPS,section}]=999;
      w.Reload();
      assert(game->currentIndex()==0&&interpolated->currentIndex()==0);
      assert(rate(hash).game==0&&rate(hash).interpolation==0);
   }
   const std::string paperHash="A722F8161FF489943191330BF8416496";
   rates[{SettingsID::GUI_XR_GameFPS,RMGVRSettings::ProfileSection(paperHash)}]=60;
   const auto paperSection=RMGVRSettings::ProfileSection(paperHash);
   rates[{SettingsID::GUI_XR_InterpolationFPS,paperSection}]=120;
   paper.Save();paper.Reload();
   assert(rate(paperHash).game==0 && rate(paperHash).interpolation==0);
   assert(CoreSettingsGetIntValue(SettingsID::GUI_XR_InterpolationFPS,paperSection)==120);
   assert(rate(md5).interpolation==0&&rate(tooieHash).interpolation==0);
   _putenv_s(BKScenesEnv,"");_putenv_s(BTScenesEnv,"");_putenv_s(GameFPSEnv,"");_putenv_s(InterpolationEnv,"");
 }
 UserInterface::Widget::VRFixesWidget army("B8085C2EDB1C6D23E52ED8C06D92B4F8","Army Men");
 assert(army.findChildren<QCheckBox*>().size()==1 && !army.findChild<QCheckBox*>()->text().contains("culling"));
 assert(settings==original && settings.size()==5);std::cout<<"Actual VR fixes widget PASS: independent Kazooie and Tooie toggles, per-ROM storage/default reset, existing Conker controls and unsupported revisions preserved; no file writes\n";
}
