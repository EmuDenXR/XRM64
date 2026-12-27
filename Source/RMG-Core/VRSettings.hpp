#pragma once
#include "Settings.hpp"
#include "Rom.hpp"
#include "RomSettings.hpp"
#include <algorithm>

// Runtime reads only. Dialogs explicitly choose global or game storage so that
// editing global values never overwrites an independent per-game snapshot.
namespace RMGVRSettings {
inline std::string ProfileSection(const std::string& md5){return "RMG-XR-Game-"+md5;}
inline std::string ActiveProfile() {
    CoreRomSettings rom;
    if(CoreHasRomOpen() && CoreGetCurrentRomSettings(rom) &&
       CoreSettingsGetBoolValue(SettingsID::GUI_XR_UseGameProfile,ProfileSection(rom.MD5))) return ProfileSection(rom.MD5);
    return {};
}
inline float Float(SettingsID id) {
    const auto profile=ActiveProfile();
    return profile.empty()?CoreSettingsGetFloatValue(id):CoreSettingsGetFloatValue(id,profile);
}
inline int Int(SettingsID id) {
    const auto profile=ActiveProfile();
    return profile.empty()?CoreSettingsGetIntValue(id):CoreSettingsGetIntValue(id,profile);
}
// Profiles created before headset saving inherited both options from global VR.
// A stored false/zero is an explicit choice, not a missing setting.
inline int MixedReality(const std::string& profile) {
    const auto id = SettingsID::GUI_XR_MixedReality;
    const int mode = !profile.empty() && CoreSettingsKeyExists(profile, "MixedReality")
        ? CoreSettingsGetIntValue(id, profile) : CoreSettingsGetIntValue(id);
    return std::clamp(mode, 0, 2);
}
inline bool HideBackdrop(const std::string& profile) {
    const auto id = SettingsID::GUI_XR_MRHideBackdrop;
    return !profile.empty() && CoreSettingsKeyExists(profile, "MRHideBackdrop")
        ? CoreSettingsGetBoolValue(id, profile) : CoreSettingsGetBoolValue(id);
}
inline constexpr char ResolutionScaleKey[] = "ResolutionScalePercent";
inline constexpr int DefaultResolutionScale = 100;
inline constexpr int MinResolutionScale = 50;
inline constexpr int MaxResolutionScale = 150;

inline int ResolutionScalePercent(const std::string& profile) {
    const auto id = SettingsID::GUI_XR_ResolutionScalePercent;
    const int percent = !profile.empty() && CoreSettingsKeyExists(profile, ResolutionScaleKey)
        ? CoreSettingsGetIntValue(id, profile)
        : CoreSettingsGetIntValue(id);
    return std::clamp(percent, MinResolutionScale, MaxResolutionScale);
}

// Standalone desktop output is a global backend choice. World/HUD tuning can
// still come from independent game profiles without reopening an XR session.
inline int Mode(){return CoreSettingsGetIntValue(SettingsID::GUI_XR_Mode)==7?7:Int(SettingsID::GUI_XR_Mode);}
// Resolve the same backend as VidExt before attaching plugins. Standalone
// SBS overrides a game's saved Native mode. A desktop mirror does not.
inline bool GameFixesAtLaunch(bool netplay){return !netplay && Mode()==2;}
}
