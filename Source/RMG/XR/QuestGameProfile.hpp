#pragma once
#include "QuestQuickSettings.hpp"
#include "PaperBattleProfile.hpp"
#include <RMG-Core/VRSettings.hpp>
#include <RMG-Core/VRFixes.hpp>

namespace XR::quest {
// Performance choices are per ROM, independent of the field/battle layout.
// Unavailable live controls must not overwrite a profile during netplay.
inline bool SavePerformance(const std::string& section,const PerformanceOptions& p){
    using Id=SettingsID;
    // Use the section captured at Save time, even if another ROM is now open.
    std::string_view game;
    for(const auto* rom:{RMGVRFixes::DK64US,RMGVRFixes::KazooieUS,RMGVRFixes::TooieUS})
        if(section==RMGVRSettings::ProfileSection(rom))game=rom;
    const bool banjo=RMGVRFixes::SupportsGameFPS(game);
    return CoreSettingsSetValue(Id::GUI_XR_PerformanceOverlay,section,p.overlay) &&
        (!banjo || p.game==-2 || CoreSettingsSetValue(Id::GUI_XR_GameFPS,section,p.game)) &&
        (!banjo || p.scenes<0 || CoreSettingsSetValue(RMGVRFixes::SceneSetting(game),section,p.scenes)) &&
        (!RMGVRFixes::SupportsInterpolation(game) || p.interpolation==-2 ||
         CoreSettingsSetValue(Id::GUI_XR_InterpolationFPS,section,p.interpolation)) &&
        RMGVRFixes::SaveCulling(game,section,p.culling);
}
// Battle saves never enable, seed or update the field profile.
inline bool SaveBattleProfile(const std::string& section,const QuickSettings& q,const ResizeSizes& sizes){
    if(section.empty() || section==RMGVRSettings::ProfileSection({}))return false;
    const auto pose=battle_profile::Encode(sizes),options=battle_profile::EncodeOptions(q);
    if(pose.empty() || options.empty())return false;
    const bool existed=CoreSettingsSectionExists(section);
    if(CoreSettingsSetValue(SettingsID::GUI_XR_PaperBattleOptions,section,options) &&
       CoreSettingsSetValue(SettingsID::GUI_XR_PaperBattleLayout,section,pose) &&
       SavePerformance(section,q.performance) && CoreSettingsSaveSection(section))return true;
    if(existed)CoreSettingsRevertSection(section);
    else CoreSettingsDeleteSection(section);
    return false;
}

// Called on the UI thread with a snapshot from the frame that accepted Save.
// Never read a new ROM's identity or the active battle transform here.
inline bool SaveGameProfile(const std::string& section, const QuickSettings& options,
                            const ResizeSizes& field) {
    using Id = SettingsID;
    if (section.empty() || section == RMGVRSettings::ProfileSection({})) return false;
    const bool existed = CoreSettingsSectionExists(section);
    const bool independent = existed && CoreSettingsGetBoolValue(Id::GUI_XR_UseGameProfile, section);
    bool ok = SavePerformance(section,options.performance);
    const auto set = [&](Id id, auto value) {
        if (ok) ok = CoreSettingsSetValue(id, section, value);
    };

    // Enabling a new profile changes how the desktop and renderer fetch every
    // VR setting. Seed the non-editable values from the same defaults in use.
    if (!independent) {
        for (auto id : {Id::GUI_XR_Mode, Id::GUI_XR_BackgroundLockAspect})
            set(id, CoreSettingsGetIntValue(id));
        for (auto id : {Id::GUI_XR_SbsImageSize, Id::GUI_XR_SbsDepth, Id::GUI_XR_SbsConvergence,
                        Id::GUI_XR_ScreenDistance, Id::GUI_XR_ScreenWidth, Id::GUI_XR_SBSEyeShift,
                        Id::GUI_XR_StereoStrength, Id::GUI_XR_StereoConvergence})
            set(id, CoreSettingsGetFloatValue(id));
        set(Id::GUI_XR_ResolutionScalePercent, RMGVRSettings::ResolutionScalePercent({}));
    }
    set(Id::GUI_XR_BackgroundCopies, options.copies);
    set(Id::GUI_XR_BackgroundParallax, options.parallax);
    set(Id::GUI_XR_HideSky, options.hideSky);
    set(Id::GUI_XR_MixedReality, options.mr);
    set(Id::GUI_XR_MRHideBackdrop, options.hideBackdrop);
    set(Id::GUI_XR_GameCameraLock, options.camera);
    set(Id::GUI_XR_StereoWindow, int(options.window));
    set(Id::GUI_XR_StereoWindowDepth, options.depth);
    set(Id::GUI_XR_HudPlacement, options.hudPlacement);
    set(Id::GUI_XR_BackgroundPlacement, options.backgroundPlacement);

    set(Id::GUI_XR_WorldScale, field.world);
    set(Id::GUI_XR_WorldOffsetX, field.worldX);
    set(Id::GUI_XR_WorldOffsetY, field.worldY);
    set(Id::GUI_XR_WorldDepth, field.worldDepth);
    set(Id::GUI_XR_WorldYaw, field.yaw);
    set(Id::GUI_XR_WorldPitch, field.pitch);
    set(Id::GUI_XR_WorldRoll, field.roll);
    set(Id::GUI_XR_HudWidth, field.hud);
    set(Id::GUI_XR_HudOffsetX, field.hudX);
    set(Id::GUI_XR_HudOffsetY, field.hudY);
    set(Id::GUI_XR_HudDistance, field.hudDistance);
    set(Id::GUI_XR_HudYaw, field.hudYaw);
    set(Id::GUI_XR_HudPitch, field.hudPitch);
    set(Id::GUI_XR_HudRoll, field.hudRoll);
    const auto& bg = field.backgroundControls;
    set(Id::GUI_XR_BackgroundScreen, int(bg.enabled));
    set(Id::GUI_XR_BackgroundWidth, field.background);
    set(Id::GUI_XR_BackgroundImageHeight, field.height);
    set(Id::GUI_XR_BackgroundOffsetX, bg.x);
    set(Id::GUI_XR_BackgroundOffsetY, bg.y);
    set(Id::GUI_XR_BackgroundDistance, bg.distance);
    set(Id::GUI_XR_BackgroundYaw, bg.yaw);
    set(Id::GUI_XR_BackgroundPitch, bg.pitch);
    set(Id::GUI_XR_BackgroundRoll, bg.roll);
    set(Id::GUI_XR_GameProfileSaved, true);
    set(Id::GUI_XR_UseGameProfile, true);
    if (ok && CoreSettingsSaveSection(section)) return true;
    if (existed) CoreSettingsRevertSection(section);
    else CoreSettingsDeleteSection(section);
    return false;
}
}
