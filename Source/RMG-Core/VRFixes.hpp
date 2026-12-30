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
inline constexpr char DK64US[]="9EC41ABF2519FC386CADD0731F6E868C";
inline constexpr char KazooieUS[]="B29599651A13F681C9923D69354BF4A3";
inline constexpr char TooieUS[]="40E98FAA24AC3EBE1D25CB5E5DDF49E4";
inline constexpr std::array<Fix,9> Fixes{{
    {SettingsID::GUI_XR_FixWorldVisibility, "RMG_XR_SM64_CULL_PROFILE", "Reduce object culling",
     "Keeps supported objects visible when you look past the edges of Mario's original camera view.", true, true},
    {SettingsID::GUI_XR_FixWorldVisibility, "RMG_XR_CONKER_WORLD_CULL_TEST", "Reduce world geometry culling",
     "Shows more of the level when you turn your head. Distance limits still apply.", true, false},
    {SettingsID::GUI_XR_FixSkySectors, "RMG_XR_CONKER_SKY_SECTORS", "Reduce sky culling (experimental)",
     "Draws more sky sectors. Some angles may still have gaps.", false, false},
    {SettingsID::GUI_XR_FixSkyHorizontal, "RMG_XR_CONKER_SKY_HORIZONTAL", "Reduce side-to-side sky culling (experimental)",
     "Widens the sky to the left and right. Requires Reduce sky culling.", false, false},
    {SettingsID::GUI_XR_FixWorldVisibility, "RMG_XR_BANJO_WORLD_CULL", "Reduce terrain and water culling",
     "Keeps terrain and water visible beyond the camera edges.", true, false, true},
    {SettingsID::GUI_XR_FixGameCameraZoom,"RMG_XR_GAME_CAMERA_ZOOM","Preserve game camera zoom",
     "Preserves Army Men sniper magnification in native VR. Normal camera size and HUD stay unchanged. Restart the game after changing this option.",true,false,false,"B8085C2EDB1C6D23E52ED8C06D92B4F8"},
    {SettingsID::GUI_XR_FixDK64Visibility,"RMG_XR_DK64_WORLD_VISIBILITY","Disable culling",
     "Applies to loaded scenery and supported objects in Adventure mode.",false,false,false,DK64US},
    {SettingsID::GUI_XR_FixBanjoVisibility,"RMG_XR_KAZOOIE_CULL","Disable culling",
     "Applies to loaded objects, terrain and water. Safety limits still apply.",false,false,false,KazooieUS},
    {SettingsID::GUI_XR_FixBanjoVisibility,"RMG_XR_TOOIE_CULL","Disable culling",
     "Applies to loaded objects and scenery. Room and safety limits still apply.",false,false,false,TooieUS}
}};
inline bool Supported(const Fix& fix, std::string_view md5) {
    if(fix.rom)return md5==fix.rom;
    return fix.banjo ? md5==KazooieUS : fix.mario ? (md5=="20B854B239203BAF6C961B850A4A51A2" || md5=="45676429EF6B90E65B517129B700308E")
                     : md5=="00E2920665F2329B95797A7EAABC2390";
}
// Keep the original per-ROM switch authoritative. A missing second key
// reads as false so older enabled profiles retain the adaptive budget.
enum class DK64Mode { Disabled=0, Adaptive=1, Enabled=2 };
inline DK64Mode DK64Selection(bool enabled, bool noBudget) {
    if(!enabled) return DK64Mode::Disabled;
    return noBudget ? DK64Mode::Enabled : DK64Mode::Adaptive;
}
inline bool SupportsGameFPS(std::string_view md5) {
    return md5==KazooieUS || md5==TooieUS;
}
// Both control surfaces must use the same per-ROM switches. Kazooie's
// original terrain toggle remains in step with its object visibility mode.
inline bool SaveCulling(std::string_view md5, const std::string& section, int mode) {
    if(mode<0 || (!SupportsGameFPS(md5) && md5!=DK64US))return true;
    if(mode>2)return false;
    using Id=SettingsID;
    const bool dk=md5==DK64US;
    return CoreSettingsSetValue(dk ? Id::GUI_XR_FixDK64Visibility : Id::GUI_XR_FixBanjoVisibility,section,mode!=0) &&
           CoreSettingsSetValue(dk ? Id::GUI_XR_FixDK64NoBudget : Id::GUI_XR_FixBanjoNoBudget,section,mode==2) &&
           (md5!=KazooieUS || CoreSettingsSetValue(Id::GUI_XR_FixWorldVisibility,section,mode!=0));
}
// Game FPS and interpolation are independent. -1 means adaptive game
// timing here, whereas interpolation uses it for the headset's full rate.
inline constexpr int AdaptiveGameFPS=-1;
inline constexpr bool ValidGameFPS(int rate) {
    return rate==0 || rate==60 || rate==AdaptiveGameFPS;
}
inline constexpr char GameFPSEnv[]="RMG_XR_BANJO_FPS";
inline constexpr char BKScenesEnv[]="RMG_XR_BK_SCENES";
inline constexpr char BTScenesEnv[]="RMG_XR_BT_SCENES";
inline constexpr SettingsID SceneSetting(std::string_view md5) {
    return md5==TooieUS ? SettingsID::GUI_XR_BTScenes :
           md5==KazooieUS ? SettingsID::GUI_XR_BKScenes : SettingsID::Invalid;
}
inline constexpr char InterpolationEnv[]="RMG_XR_INTERPOLATION_FPS";
#if defined(XRM64_DEV_INTERPOLATION) && XRM64_DEV_INTERPOLATION
inline constexpr bool DeveloperInterpolation=true;
#else
inline constexpr bool DeveloperInterpolation=false;
#endif
inline bool SupportsInterpolation(std::string_view md5) {
    return DeveloperInterpolation && SupportsGameFPS(md5);
}
// Game timing applies across video modes. The presenter checks whether
// the current headset mode and frame are eligible for interpolation.
struct FrameRates {
    int game=0, interpolation=0, scenes=0;
    template<class ReadInt> static FrameRates AtLaunch(std::string_view md5,bool netplay,ReadInt read) {
        if(netplay || md5.empty())return {};
        FrameRates fps;
        if(SupportsGameFPS(md5)) {
            const int gameRate=read(SettingsID::GUI_XR_GameFPS);
            if(ValidGameFPS(gameRate))fps.game=gameRate;
            fps.scenes=read(SceneSetting(md5))==1;
        }
        if(SupportsInterpolation(md5)) {
            const int value=read(SettingsID::GUI_XR_InterpolationFPS);
            if(value==60 || value==120 || value==-1)fps.interpolation=value;
        }
        return fps;
    }
};
// Applied before plug-in attachment; restored after all emulation exits, including
// errors. No GUI-thread getenv writes while the CPU/render threads are running.
class Session {
    static constexpr const char* Common="RMG_XR_GAME_VISIBILITY_FIXES";
    struct Previous { std::string value; bool present=false; };
    static constexpr const char* BanjoPolicy="RMG_XR_BANJO_CULL_MODE";
    static constexpr std::array<const char*,6> extraNames{Common,BanjoPolicy,GameFPSEnv,InterpolationEnv,BKScenesEnv,BTScenesEnv};
    std::array<Previous,Fixes.size()+extraNames.size()> previous{};
    static void Set(const char* name, const char* value) {
#ifdef _WIN32
        _putenv_s(name,value?value:"");
#else
        if(value) setenv(name,value,1); else unsetenv(name);
#endif
    }
    static const char* Name(unsigned i) { return i<Fixes.size()?Fixes[i].environment:extraNames[i-Fixes.size()]; }
public:
    template<class Read> Session(std::string_view md5, bool disabled, Read read,FrameRates fps={}) {
        for(unsigned i=0;i<previous.size();++i) {
            if(const char* old=std::getenv(Name(i))) previous[i]={old,true};
        }
        Set(BanjoPolicy,"disabled");
        Set(GameFPSEnv,std::to_string(fps.game).c_str());
        Set(BKScenesEnv,md5==KazooieUS && fps.scenes==1 ? "1" : "0");
        Set(BTScenesEnv,md5==TooieUS && fps.scenes==1 ? "1" : "0");
        Set(InterpolationEnv,SupportsInterpolation(md5) ? std::to_string(fps.interpolation).c_str() : "0");
        bool sky=false;
        for(unsigned i=0;i<Fixes.size();++i) {
            const auto& fix=Fixes[i];
            bool enabled=!disabled && Supported(fix,md5) && read(fix.setting);
            if(fix.setting==SettingsID::GUI_XR_FixBanjoVisibility && enabled)
                Set(BanjoPolicy,read(SettingsID::GUI_XR_FixBanjoNoBudget)?"enabled":"adaptive");
            if(i==2) sky=enabled;
            if(i==3) enabled=enabled&&sky;
            if(fix.setting==SettingsID::GUI_XR_FixDK64Visibility) {
                const auto mode=DK64Selection(enabled,enabled && read(SettingsID::GUI_XR_FixDK64NoBudget));
                Set(fix.environment,mode==DK64Mode::Enabled?"2":mode==DK64Mode::Adaptive?"1":"0");
            } else {
                Set(fix.environment,enabled?"1":"0");
            }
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
