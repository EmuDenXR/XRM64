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
 assert(box->text()=="Expand terrain visibility");box->setChecked(false);banjo.Save();
 assert(settings.size()==1&&!settings.begin()->second&&settings.begin()->first.second==RMGVRSettings::ProfileSection(md5));
 banjo.Reload();assert(!box->isChecked());banjo.Reload(true);assert(box->isChecked());
 UserInterface::Widget::VRFixesWidget conker("00E2920665F2329B95797A7EAABC2390","Conker");assert(conker.findChildren<QCheckBox*>().size()==3);
 UserInterface::Widget::VRFixesWidget unsupported("not-supported","Other revision");assert(unsupported.findChildren<QCheckBox*>().isEmpty());
 assert(settings.size()==1);std::cout<<"Actual VR fixes widget PASS: one Banjo toggle, per-ROM storage/default reset, existing Conker controls and unsupported revisions preserved; no file writes\n";
}
