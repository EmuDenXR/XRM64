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
}
