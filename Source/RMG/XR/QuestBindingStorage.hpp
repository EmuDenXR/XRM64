#pragma once
#include "QuestControllerMapping.hpp"
#include <RMG-Core/Directories.hpp>
#include <RMG-Core/Rom.hpp>
#include <RMG-Core/RomSettings.hpp>
#include <QSettings>
#include <QString>
namespace XR::quest {
inline QString BindingFile(){return QString::fromStdWString((CoreGetUserConfigDirectory()/"quest-controls.ini").wstring());}
inline QString GameBindingGroup(const std::string&game){return "Games/"+QString::fromStdString(game).toUpper().toUtf8().toHex();}
inline Bindings ReadBindings(QSettings&file,Bindings b={}){
    for(unsigned i=0;i<b.buttons.size();++i)b.buttons[i]=std::clamp(file.value(QString("Buttons/%1").arg(i),b.buttons[i]).toInt(),0,14);
    b.left=std::clamp(file.value("Sticks/Left",b.left).toInt(),0,3);b.right=std::clamp(file.value("Sticks/Right",b.right).toInt(),0,3);return b;
}
inline void WriteBindings(QSettings&file,const Bindings&b){
    for(unsigned i=0;i<b.buttons.size();++i)file.setValue(QString("Buttons/%1").arg(i),b.buttons[i]);
    file.setValue("Sticks/Left",b.left);file.setValue("Sticks/Right",b.right);
}
inline Bindings LoadBindings(){QSettings file(BindingFile(),QSettings::IniFormat);return ReadBindings(file);}
inline bool HasGameBindings(const std::string&game){if(game.empty())return false;QSettings file(BindingFile(),QSettings::IniFormat);file.beginGroup(GameBindingGroup(game));return file.value("Enabled",false).toBool();}
inline Bindings LoadGameBindings(const std::string&game){auto global=LoadBindings();if(game.empty())return global;QSettings file(BindingFile(),QSettings::IniFormat);file.beginGroup(GameBindingGroup(game));return ReadBindings(file,global);}
inline Bindings EffectiveBindings(const std::string&game){return HasGameBindings(game)?LoadGameBindings(game):LoadBindings();}
inline bool SaveBindings(const Bindings&b){QSettings file(BindingFile(),QSettings::IniFormat);WriteBindings(file,b);file.sync();return file.status()==QSettings::NoError;}
inline bool SaveGameBindings(const std::string&game,const Bindings&b,bool enabled){
    if(game.empty())return false;QSettings file(BindingFile(),QSettings::IniFormat);file.beginGroup(GameBindingGroup(game));WriteBindings(file,b);file.setValue("Enabled",enabled);file.endGroup();file.sync();return file.status()==QSettings::NoError;
}
inline std::string ActiveBindingGame(){CoreRomSettings game;return CoreHasRomOpen()&&CoreGetCurrentRomSettings(game)?game.MD5:std::string{};}
inline void ApplySavedBindings(){liveBindings.store(EffectiveBindings(ActiveBindingGame()).Pack());}
}
