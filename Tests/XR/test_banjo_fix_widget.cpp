#include "../../Source/RMG/UserInterface/Widget/VRFixesWidget.hpp"
#include <QApplication>
#include <cassert>
#include <map>
#include <iostream>
static std::map<std::pair<SettingsID,std::string>,bool> settings;
bool CoreSettingsGetBoolValue(SettingsID id,std::string section){auto i=settings.find({id,section});return i==settings.end()?id==SettingsID::GUI_XR_FixWorldVisibility:i->second;}
bool CoreSettingsSetValue(SettingsID id,std::string section,bool value){settings[{id,section}]=value;return true;}
int main(int argc,char**argv){
 QApplication app(argc,argv);
 const std::string md5="B29599651A13F681C9923D69354BF4A3";
 UserInterface::Widget::VRFixesWidget banjo(md5,"Banjo-Kazooie");
 auto boxes=banjo.findChildren<QCheckBox*>();assert(boxes.size()==1);
 auto*box=banjo.findChild<QCheckBox*>("RMG_XR_BANJO_WORLD_CULL");assert(box&&box->isChecked());
 assert(box->text()=="Reduce terrain and water culling");box->setChecked(false);banjo.Save();
 assert(settings.size()==1&&!settings.begin()->second&&settings.begin()->first.second==RMGVRSettings::ProfileSection(md5));
 banjo.Reload();assert(!box->isChecked());banjo.Reload(true);assert(box->isChecked());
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
 assert(banjo.findChildren<QComboBox*>().isEmpty()&&conker.findChildren<QComboBox*>().isEmpty()&&unsupported.findChildren<QComboBox*>().isEmpty());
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
 settings.erase(on);settings.erase(extra);assert(settings==original);
 std::cout<<"DK64 dropdown PASS: legacy migration, labels, toggle, save, reload, reset, per-ROM and launch routing\n";
 UserInterface::Widget::VRFixesWidget paper("A722F8161FF489943191330BF8416496","Paper Mario");
 assert(paper.findChildren<QCheckBox*>().isEmpty());
 bool automatic=false;
 for(auto* label:paper.findChildren<QLabel*>())automatic|=label->text().contains("Automatic world culling");
 assert(automatic);paper.Save();
 UserInterface::Widget::VRFixesWidget army("B8085C2EDB1C6D23E52ED8C06D92B4F8","Army Men");
 assert(army.findChildren<QCheckBox*>().size()==1 && !army.findChild<QCheckBox*>()->text().contains("culling"));
 assert(settings.size()==1);std::cout<<"Actual VR fixes widget PASS: one Banjo toggle, per-ROM storage/default reset, existing Conker controls and unsupported revisions preserved; no file writes\n";
}
