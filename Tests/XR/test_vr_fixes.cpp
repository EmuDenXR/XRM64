#include "../../Source/RMG-Core/VRFixes.hpp"
#include <cassert>
#include <iostream>
#include <map>
using namespace RMGVRFixes;
static std::string env(const char* name){const char* p=std::getenv(name);return p?p:"<absent>";}
int main(){
    std::map<SettingsID,bool> values{{SettingsID::GUI_XR_FixWorldVisibility,true},
        {SettingsID::GUI_XR_FixGameCameraZoom,true},{SettingsID::GUI_XR_FixSkySectors,false},{SettingsID::GUI_XR_FixSkyHorizontal,true}};
    auto read=[&](SettingsID id){return values.at(id);};
    _putenv_s("RMG_XR_SM64_CULL_PROFILE","parent");
    _putenv_s("RMG_XR_CONKER_WORLD_CULL_TEST","");
    _putenv_s("RMG_XR_CONKER_SKY_SECTORS","1");
    _putenv_s("RMG_XR_CONKER_SKY_HORIZONTAL","1");
    _putenv_s("RMG_XR_GAME_VISIBILITY_FIXES","0");
    _putenv_s("RMG_XR_BANJO_WORLD_CULL","inherited");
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
