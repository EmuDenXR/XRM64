#pragma once
#include "Settings.hpp"
#include <array>
#include <cstdlib>
#include <string>
#include <string_view>

// Explicit game adapters only. General HUD/background routing never depends
// on this registry. Visibility adapters additionally verify RAM fingerprints.
namespace RMGVRFixes {
struct Fix {
    SettingsID setting;
    const char* environment;
    const char* title;
    const char* description;
    bool enabledByDefault;
    bool mario;
    bool banjo=false;
    const char*rom=nullptr;
};
inline constexpr std::array<Fix,7> Fixes{{
    {SettingsID::GUI_XR_FixWorldVisibility, "RMG_XR_SM64_CULL_PROFILE", "Expand world visibility",
     "Keeps supported Mario 64 objects visible outside the original game camera.", true, true},
    {SettingsID::GUI_XR_FixWorldVisibility, "RMG_XR_CONKER_WORLD_CULL_TEST", "Expand world visibility",
     "Keeps supported Conker world geometry visible outside the original game camera.", true, false},
    {SettingsID::GUI_XR_FixSkySectors, "RMG_XR_CONKER_SKY_SECTORS", "Expand sky sectors (experimental)",
     "Expands Conker sky visibility and its allocation. Some angles may remain incomplete.", false, false},
    {SettingsID::GUI_XR_FixSkyHorizontal, "RMG_XR_CONKER_SKY_HORIZONTAL", "Expand horizontal sky visibility (experimental)",
     "Additional Conker sky adjustment. Requires Expand sky sectors.", false, false},
    {SettingsID::GUI_XR_FixWorldVisibility, "RMG_XR_BANJO_WORLD_CULL", "Expand terrain visibility",
     "Keeps supported Banjo-Kazooie terrain and water visible outside the original game camera. Objects keep their original visibility rules.", true, false, true},
    {SettingsID::GUI_XR_FixGameCameraZoom,"RMG_XR_GAME_CAMERA_ZOOM","Preserve game camera zoom",
     "Preserves Army Men sniper magnification in native VR. Normal camera size and HUD stay unchanged. Restart the game after changing this option.",true,false,false,"B8085C2EDB1C6D23E52ED8C06D92B4F8"},
    {SettingsID::GUI_XR_FixDK64Visibility,"RMG_XR_DK64_WORLD_VISIBILITY","Expand loaded map visibility (experimental)",
     "Expands visibility of already-loaded DK64 map chunks during normal Adventure gameplay only. Actor and cutscene visibility, map residency and camera fix remain original. USA retail only; may add rendering load. Restart game after changing.",false,false,false,"9EC41ABF2519FC386CADD0731F6E868C"}
}};
inline bool Supported(const Fix& fix, std::string_view md5) {
    if(fix.rom)return md5==fix.rom;
    return fix.banjo ? md5=="B29599651A13F681C9923D69354BF4A3" : fix.mario ? (md5=="20B854B239203BAF6C961B850A4A51A2" || md5=="45676429EF6B90E65B517129B700308E")
                     : md5=="00E2920665F2329B95797A7EAABC2390";
}
// Applied before plug-in attachment; restored after all emulation exits, including
// errors. No GUI-thread getenv writes while the CPU/render threads are running.
class Session {
    static constexpr const char* Common="RMG_XR_GAME_VISIBILITY_FIXES";
    struct Previous { std::string value; bool present=false; };
    std::array<Previous,Fixes.size()+1> previous{};
    static void Set(const char* name, const char* value) {
#ifdef _WIN32
        _putenv_s(name,value?value:"");
#else
        if(value) setenv(name,value,1); else unsetenv(name);
#endif
    }
    static const char* Name(unsigned i) { return i<Fixes.size()?Fixes[i].environment:Common; }
public:
    template<class Read> Session(std::string_view md5, bool disabled, Read read) {
        for(unsigned i=0;i<previous.size();++i) {
            if(const char* old=std::getenv(Name(i))) previous[i]={old,true};
        }
        bool sky=false;
        for(unsigned i=0;i<Fixes.size();++i) {
            const auto& fix=Fixes[i];
            bool enabled=!disabled && Supported(fix,md5) && read(fix.setting);
            if(i==2) sky=enabled;
            if(i==3) enabled=enabled&&sky;
            Set(fix.environment,enabled?"1":"0");
        }
        Set(Common,disabled?"0":"1");
    }
    ~Session() {
        for(unsigned i=0;i<previous.size();++i) Set(Name(i),previous[i].present?previous[i].value.c_str():nullptr);
    }
    Session(const Session&)=delete;
    Session& operator=(const Session&)=delete;
};
}
