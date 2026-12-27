#include "../../Source/RMG-Core/VRFixes.hpp"
#include "../../Source/RMG-Core/VRSettings.hpp"
#include <cassert>
#include <iostream>
#include <map>
using namespace RMGVRFixes;
static std::string env(const char* name){const char* p=std::getenv(name);return p?p:"<absent>";}
static int backend=2, gameMode=2;
static bool independent=true;
static const char* const dk64="9EC41ABF2519FC386CADD0731F6E868C";
bool CoreHasRomOpen(){return true;}
bool CoreGetCurrentRomSettings(CoreRomSettings& rom){rom.MD5=dk64;return true;}
bool CoreSettingsGetBoolValue(SettingsID id,std::string profile){
    assert(id==SettingsID::GUI_XR_UseGameProfile && profile==RMGVRSettings::ProfileSection(dk64));
    return independent;
}
int CoreSettingsGetIntValue(SettingsID id){assert(id==SettingsID::GUI_XR_Mode);return backend;}
int CoreSettingsGetIntValue(SettingsID id,std::string profile){
    assert(id==SettingsID::GUI_XR_Mode && profile==RMGVRSettings::ProfileSection(dk64));
    return gameMode;
}
int main(){
    std::map<SettingsID,bool> values{{SettingsID::GUI_XR_FixWorldVisibility,true},
        {SettingsID::GUI_XR_FixGameCameraZoom,true},{SettingsID::GUI_XR_FixSkySectors,false},{SettingsID::GUI_XR_FixSkyHorizontal,true}};
    values[SettingsID::GUI_XR_FixBanjoVisibility]=false;
    values[SettingsID::GUI_XR_FixBanjoNoBudget]=false;
    _putenv_s("RMG_XR_BANJO_CULL_MODE","prior");
    auto read=[&](SettingsID id){return values.at(id);};
    _putenv_s("RMG_XR_SM64_CULL_PROFILE","parent");
    _putenv_s("RMG_XR_CONKER_WORLD_CULL_TEST","");
    _putenv_s("RMG_XR_CONKER_SKY_SECTORS","1");
    _putenv_s("RMG_XR_CONKER_SKY_HORIZONTAL","1");
    _putenv_s("RMG_XR_GAME_VISIBILITY_FIXES","0");
    _putenv_s("RMG_XR_BANJO_WORLD_CULL","inherited");
    _putenv_s("RMG_XR_DK64_WORLD_VISIBILITY","parent");
    std::array<std::string,Fixes.size()+1> original{};
    for(unsigned i=0;i<Fixes.size();++i)original[i]=env(Fixes[i].environment);
    original.back()=env("RMG_XR_GAME_VISIBILITY_FIXES");
    for(const char* md5:{"20B854B239203BAF6C961B850A4A51A2","45676429EF6B90E65B517129B700308E"}){
        Session game(md5,false,read);
        assert(env(Fixes[0].environment)=="1"&&env(Fixes[1].environment)=="0");
        assert(env(Fixes[2].environment)=="0"&&env(Fixes[3].environment)=="0");
    }
    {Session game("00E2920665F2329B95797A7EAABC2390",false,read);
        assert(env(Fixes[0].environment)=="0"&&env(Fixes[1].environment)=="1");
        assert(env(Fixes[3].environment)=="0");} // dependency blocks inherited horizontal sky
    {Session game("B29599651A13F681C9923D69354BF4A3",false,read);
        assert(env(Fixes[4].environment)=="1");
        for(unsigned i=0;i<4;++i)assert(env(Fixes[i].environment)=="0");}
    {Session game("B8085C2EDB1C6D23E52ED8C06D92B4F8",false,read);assert(env(Fixes[5].environment)=="1");}
    values[SettingsID::GUI_XR_FixBanjoVisibility]=true;
    for(bool disabled:{false,true}){
        for(bool bk:{false,true}){
            Session game(bk?"B29599651A13F681C9923D69354BF4A3":"40E98FAA24AC3EBE1D25CB5E5DDF49E4",disabled,read);
            assert(env("RMG_XR_BANJO_CULL_MODE")== (disabled?"disabled":"adaptive"));
            assert(env("RMG_XR_KAZOOIE_CULL")==(!disabled&&bk?"1":"0"));
            assert(env("RMG_XR_TOOIE_CULL")==(!disabled&&!bk?"1":"0"));
            assert(env("RMG_XR_BANJO_WORLD_CULL")==(!disabled&&bk?"1":"0"));
            assert(env("RMG_XR_DK64_WORLD_VISIBILITY")=="0");
        }
    }
    assert(env("RMG_XR_BANJO_CULL_MODE")=="prior");
    values[SettingsID::GUI_XR_FixBanjoNoBudget]=true;
    { Session s("40E98FAA24AC3EBE1D25CB5E5DDF49E4",false,read);
      assert(env("RMG_XR_BANJO_CULL_MODE")=="enabled"); }
    values[SettingsID::GUI_XR_FixBanjoVisibility]=false;
    { Session s("40E98FAA24AC3EBE1D25CB5E5DDF49E4",false,read);
      assert(env("RMG_XR_BANJO_CULL_MODE")=="disabled"); }
    // VR fixes are stored separately from an independent placement profile.
    const char* const dkFlag="RMG_XR_DK64_WORLD_VISIBILITY";
    values[SettingsID::GUI_XR_FixDK64Visibility]=false;
    auto check=[&](bool network,const char* expected){
        {
            Session game(dk64,!RMGVRSettings::GameFixesAtLaunch(network),read);
            assert(env(dkFlag)==expected);
        }
        assert(env(dkFlag)=="parent");
    };
    check(false,"0");
    values[SettingsID::GUI_XR_FixDK64Visibility]=true;
    values[SettingsID::GUI_XR_FixDK64NoBudget]=false;
    check(false,"1");check(true,"0");
    values[SettingsID::GUI_XR_FixDK64NoBudget]=true;
    check(false,"2");check(true,"0");
    backend=7;check(false,"0"); // standalone despite a saved Native profile
    backend=2;gameMode=0;check(false,"0");
    independent=false;check(false,"2");
    values[SettingsID::GUI_XR_FixDK64Visibility]=false;
    check(false,"0");
    values[SettingsID::GUI_XR_FixDK64Visibility]=true;
    values[SettingsID::GUI_XR_FixDK64NoBudget]=false;
    check(false,"1");
    backend=0;check(false,"0");
    backend=1;check(false,"0");
    backend=2;gameMode=2;independent=true;
    for(const char* md5:{"9EC41ABF2519FC386CADD0731F6E8680","D33E4254336383A17FF4728360562ADA","E03B088B6AC9E0080440EFED07C1E40F"}){
        Session game(md5,false,read);
        for(const auto& f:Fixes)assert(env(f.environment)=="0");
        assert(env("RMG_XR_GAME_VISIBILITY_FIXES")=="1");
    }
    values[SettingsID::GUI_XR_FixGameCameraZoom]=false;
    {Session game("B8085C2EDB1C6D23E52ED8C06D92B4F8",false,read);assert(env(Fixes[5].environment)=="0");}
    values[SettingsID::GUI_XR_FixGameCameraZoom]=true;
    {Session game("B8085C2EDB1C6D23E52ED8C06D92B4F8",true,read);assert(env(Fixes[5].environment)=="0");}
    values[SettingsID::GUI_XR_FixWorldVisibility]=false;
    {Session game("B29599651A13F681C9923D69354BF4A3",false,read);assert(env(Fixes[4].environment)=="0");}
    {Session game("00E2920665F2329B95797A7EAABC2390",false,read);assert(env(Fixes[1].environment)=="0");}
    values[SettingsID::GUI_XR_FixSkySectors]=true;
    {Session game("00E2920665F2329B95797A7EAABC2390",false,read);assert(env(Fixes[2].environment)=="1"&&env(Fixes[3].environment)=="1");}
    for(bool netplay:{false,true}){Session game(netplay?"00E2920665F2329B95797A7EAABC2390":"unknown",netplay,read);for(const auto& f:Fixes)assert(env(f.environment)=="0");}
    for(unsigned i=0;i<Fixes.size();++i)assert(env(Fixes[i].environment)==original[i]);
    assert(env("RMG_XR_GAME_VISIBILITY_FIXES")==original.back());
    std::cout<<"VR fix profiles PASS: supported revisions, checkbox overrides, sky dependency, unknown ROM and netplay disabled, inherited flags isolated and restored\n";
}
