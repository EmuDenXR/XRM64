/*
 * RMG XR - experimental OpenXR support for Rosalie's Mupen GUI
 * Copyright (C) 2026 RMG XR contributors
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3.
 */
#include "OpenXRContext.hpp"
#include "LiveSessionSettings.hpp"
#include "3rdParty/mupen64plus-video-GLideN64/src/RMGXRPerfTiming.h"
#include "DirectEyeProjection.hpp"
#include "NativeCameraProjection.hpp"
#include "DesktopEyeMirror.hpp"
#include "DialogueHudPlacement.hpp"
#include "StartupCardBackdrop.hpp"
#include "StandaloneSbsMath.hpp"
#include "LiveModeRequest.hpp"
#include <mutex>
#include "OpenXRFrameWait.hpp"
#include "OpenXREyeTargetCache.hpp"
#include "OpenXRHudHistory.hpp"
#include "FrameCadence.hpp"
#include "IdleSubmission.hpp"
#include "3rdParty/mupen64plus-video-GLideN64/src/Graphics/OpenGLContext/RMGXRDirectEyeAPI.h"
#include "3rdParty/mupen64plus-video-GLideN64/src/RMGXRAngularBackground.h"
#include "3rdParty/mupen64plus-video-GLideN64/src/Graphics/OpenGLContext/RMGXRSourceSurround.h"
#include "3rdParty/mupen64plus-video-GLideN64/src/RMGXRHunterAPI.h"

#include <RMG-Core/Callback.hpp>
#include <RMG-Core/Emulation.hpp>
#include <RMG-Core/Netplay.hpp>
#include <RMG-Core/VRFixes.hpp>
#include <RMG-Core/Settings.hpp>


#include <QCoreApplication>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QSurfaceFormat>
#include <QWindow>
#include <QImage>
#include <QPainter>
#include <QFont>
#include <QDir>
#include <QDateTime>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <RMG-Core/VRSettings.hpp>
#include <RMG-Core/PaperMarioTabletop.hpp>
#include "3rdParty/mupen64plus-video-GLideN64/src/Graphics/OpenGLContext/RMGXRCameraModes.h"
#include <RMG-Core/RomHeader.hpp>
#include <unknwn.h> // IUnknown declarations used by OpenXR MSFT extension structs

#define XR_USE_PLATFORM_WIN32
#define XR_USE_GRAPHICS_API_OPENGL
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include "AsyncPresenter.hpp"
#define RMG_XR_ASYNC_PRESENTER 1
#include "QuestControllerActions.hpp"
#include "QuestBindingStorage.hpp"
#include "QuestResize.hpp"
#include "FrameMeter.hpp"
#include "QuestGameProfile.hpp"
#include <memory>
#include "PaperBattleLayout.hpp"
#include "PaperBattleProfile.hpp"
#include "QuestControlsResetGesture.hpp"
#include "QuestDpadToggleGesture.hpp"
#include "QuestLinkedGrab.hpp"
#include "FixedWorldInput.hpp"
#include "MixedRealityKeyEdges.hpp"
#include <mutex>

#include <algorithm>
#include <atomic>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

namespace
{
constexpr int64_t kPreferredSwapchainFormatSrgb = GL_SRGB8_ALPHA8;
constexpr int64_t kPreferredSwapchainFormatRgba = GL_RGBA8;
constexpr uint32_t kPreferredEyeImageWidth = 2048;
constexpr uint32_t kPreferredHudImageWidth = 3072;
constexpr int kMaxHunterHudMaskRects = 64;
constexpr const char* kPipelineElementFeedMarker = "XRM64 0.9D Pipeline Element Feed + HD HUD";
constexpr const char* kWorldEyeResolutionMarker = "XRM64 0.9E OpenXR Recommended World Eye Resolution";
constexpr const char* kStereo6DofAmplifierMarker = "XRM64 0.10A Stereo Baseline + Positional 6DoF Amplifier";
constexpr const char* kNativeGeometrySbsProbeMarker = "XRM64 0.10B Native Geometry SBS Probe";
constexpr const char* kNativeStereoProjectionMarker = "XRM64 0.45A Raster Units And Coverage";

using RMGXRNativeGetRasterEyeFrameFn = int (*)(
    std::uint32_t eye, std::uint32_t* framebuffer, std::uint32_t* colorTexture,
    std::uint32_t* depthTexture, std::uint32_t* width, std::uint32_t* height,
    std::uint64_t* frameSerial);
using RMGXRNativeMarkRasterFrameConsumedFn = void (*)(std::uint64_t frameSerial);
constexpr float kDefaultStereoBaselineScale = 1.35f;
constexpr float kDefaultHeadTranslationScale = 1.25f;

enum class XRMode : int
{
    Off = 0,
    VirtualScreen = 1,
    SBSEyeRoutingTest = 2,
    DepthStereoPrototype = 3,
    DepthBufferPreview = 4,
    PerEyeTargetValidation = 5,
    DepthMeshStereo = 6,
    StandaloneSbs = 7
};

std::atomic<std::uint64_t> g_recenterRequests{0};
std::atomic<std::uint64_t> g_controlsResetRequests{0};
std::atomic<bool> g_mrEdgeCaptureRequested{false};
std::mutex g_questSizingMutex;
XR::QuestSizing g_questSizing;
std::atomic<std::uint64_t> g_quickSettingsRevision{0},g_quickSavedRevision{0};
std::array<float,3> g_liveHudRotation{};
std::array<float,3> g_liveBackgroundRotation{};
bool g_liveHudRotationReady=false;
std::atomic<std::uint64_t> g_questSizingEpoch{0};
void InvalidateQuestSizingLocked(){g_questSizing={};g_questSizingEpoch.fetch_add(1);}
void InvalidateQuestSizing(){std::lock_guard<std::mutex>lock(g_questSizingMutex);InvalidateQuestSizingLocked();}
std::atomic<int> g_liveMrMode{0};std::atomic<bool>g_liveMrHideBackdrop{true},g_liveHideSky{false};
std::atomic<std::uint32_t> g_liveMrKeyRgb{rmgxr::mixed_reality::DefaultKeyRgb};
std::atomic<int> g_liveDesktopDisplay{0};
std::atomic<float> g_liveSbsSize{1},g_liveSbsDepth{1},g_liveSbsConvergence{2.5f};
std::atomic<int> g_liveStereoWindow{0};std::atomic<float> g_liveStereoWindowDepth{2};
std::atomic<int> g_liveBackgroundEnabled{0},g_liveBackgroundPlacement{1},g_liveBackgroundCopies{0};
std::atomic<float> g_liveBackgroundWidth{20.f},g_liveBackgroundHeight{15.f},g_liveBackgroundDistance{20.f},g_liveBackgroundX{0.f},g_liveBackgroundY{0.f},g_liveBackgroundParallax{1.f};
std::atomic<int> g_liveHudPlacement{1};
// The rendering thread only needs the level. Retain a session generation
// so cancelling an old desktop dialog cannot restore another game's overlay.
std::atomic<int> g_performanceOverlay{0};
std::atomic<int> g_liveGameCameraLock{0};
std::atomic<float> g_liveWorldScale{1},g_liveWorldX{0},g_liveWorldY{0},g_liveWorldDepth{0},g_liveWorldYaw{0},g_liveWorldPitch{0},g_liveWorldRoll{0};
std::atomic<float> g_liveHudWidth{2.0f},g_liveHudDistance{2.5f},g_liveHudOffsetX{0.f},g_liveHudOffsetY{.15f};
std::atomic<float> g_liveStereoStrengthPercent{1.5f};
std::atomic<float> g_liveStereoConvergence{0.10f};

std::string XrResultString(XrInstance instance, XrResult result)
{
    char resultString[XR_MAX_RESULT_STRING_SIZE] = {};
    if (instance != XR_NULL_HANDLE && XR_SUCCEEDED(xrResultToString(instance, result, resultString)))
    {
        return resultString;
    }
    return std::to_string(static_cast<int>(result));
}

void LogInfo(const std::string& message)
{
    CoreAddCallbackMessage(CoreDebugMessageType::Info, "XRM64: " + message);
}

void LogWarning(const std::string& message)
{
    CoreAddCallbackMessage(CoreDebugMessageType::Warning, "XRM64: " + message);
}

void LogError(const std::string& message)
{
    CoreAddCallbackMessage(CoreDebugMessageType::Error, "XRM64: " + message);
}

// Capture the ROM identity and the accepted pose now. Settings writes run
// on the UI thread, outside the render loop and its sizing mutex.
void QueuePaperBattleSave(const std::string& section,const XR::quest::ResizeSizes& sizes)
{
    auto* app=QCoreApplication::instance();
    if(section.empty() || !app || !QMetaObject::invokeMethod(app,[section,sizes]{
        using namespace XR::quest::battle_profile;
        const auto value=Encode(sizes);
        if(value.empty() || !CoreSettingsSetValue(SettingsID::GUI_XR_PaperBattleLayout,section,value) ||
           !CoreSettingsSaveSection(section)){
            LogError("Paper Mario Tabletop: could not save battle layout to game profile.");
            return;
        }
        LogInfo("Paper Mario Tabletop: battle layout saved to game profile.");
    },Qt::QueuedConnection)){
        LogError("Paper Mario Tabletop: could not queue battle layout save.");
    }
}

using Matrix4 = std::array<float, 16>;

Matrix4 MultiplyMatrix(const Matrix4& left, const Matrix4& right)
{
    Matrix4 result{};
    for (int column = 0; column < 4; ++column)
    {
        for (int row = 0; row < 4; ++row)
        {
            float value = 0.0f;
            for (int index = 0; index < 4; ++index)
            {
                value += left[index * 4 + row] * right[column * 4 + index];
            }
            result[column * 4 + row] = value;
        }
    }
    return result;
}

Matrix4 ProjectionFromFov(const XrFovf& fov, float nearZ, float farZ)
{
    const float tanLeft = std::tan(fov.angleLeft);
    const float tanRight = std::tan(fov.angleRight);
    const float tanDown = std::tan(fov.angleDown);
    const float tanUp = std::tan(fov.angleUp);
    const float tanWidth = tanRight - tanLeft;
    const float tanHeight = tanUp - tanDown;

    Matrix4 result{};
    result[0] = 2.0f / tanWidth;
    result[5] = 2.0f / tanHeight;
    result[8] = (tanRight + tanLeft) / tanWidth;
    result[9] = (tanUp + tanDown) / tanHeight;
    result[10] = -(farZ + nearZ) / (farZ - nearZ);
    result[11] = -1.0f;
    result[14] = -(2.0f * farZ * nearZ) / (farZ - nearZ);
    return result;
}

Matrix4 ViewFromPose(const XrPosef& pose)
{
    float x = pose.orientation.x;
    float y = pose.orientation.y;
    float z = pose.orientation.z;
    float w = pose.orientation.w;
    const float length = std::sqrt(x * x + y * y + z * z + w * w);
    if (length > 0.0f)
    {
        x /= length;
        y /= length;
        z /= length;
        w /= length;
    }

    const float xx = x * x;
    const float yy = y * y;
    const float zz = z * z;
    const float xy = x * y;
    const float xz = x * z;
    const float yz = y * z;
    const float wx = w * x;
    const float wy = w * y;
    const float wz = w * z;

    // Rotation from view space to local space. The view matrix uses its transpose.
    const float r00 = 1.0f - 2.0f * (yy + zz);
    const float r01 = 2.0f * (xy - wz);
    const float r02 = 2.0f * (xz + wy);
    const float r10 = 2.0f * (xy + wz);
    const float r11 = 1.0f - 2.0f * (xx + zz);
    const float r12 = 2.0f * (yz - wx);
    const float r20 = 2.0f * (xz - wy);
    const float r21 = 2.0f * (yz + wx);
    const float r22 = 1.0f - 2.0f * (xx + yy);

    const float px = pose.position.x;
    const float py = pose.position.y;
    const float pz = pose.position.z;

    Matrix4 result{};
    result[0] = r00;
    result[1] = r01;
    result[2] = r02;
    result[4] = r10;
    result[5] = r11;
    result[6] = r12;
    result[8] = r20;
    result[9] = r21;
    result[10] = r22;
    result[12] = -(r00 * px + r10 * py + r20 * pz);
    result[13] = -(r01 * px + r11 * py + r21 * pz);
    result[14] = -(r02 * px + r12 * py + r22 * pz);
    result[15] = 1.0f;
    return result;
}
} // namespace

namespace XR
{
bool GetQuestSizing(QuestSizing& out){std::lock_guard<std::mutex>lock(g_questSizingMutex);out=g_questSizing;return out.revision!=0;}
int GetLivePerformanceOverlay(){
    const int current=g_performanceOverlay.load();
    return current&4 ? current&3 : -1;
}
int SetLivePerformanceOverlay(int level,int undoToken){
    int current=g_performanceOverlay.load();
    if(!(current&4) || level<0 || level>3 ||
       (undoToken && ((undoToken^current)&~3)))return 0;
    const int next=undoToken ? undoToken : ((current&~3)|level);
    return g_performanceOverlay.compare_exchange_strong(current,next) ? current : 0;
}
bool GetLiveHudRotation(std::array<float,3>& out){
    std::lock_guard<std::mutex> lock(g_questSizingMutex);
    if(!g_liveHudRotationReady)return false;
    out=g_liveHudRotation;
    return true;
}
std::array<float, 3> GetLiveBackgroundRotation()
{
    std::lock_guard<std::mutex> lock(g_questSizingMutex);
    return g_liveBackgroundRotation;
}
void SetLiveLayerRotations(const std::array<float, 3>& hud, const std::array<float, 3>& background)
{
    std::lock_guard<std::mutex> lock(g_questSizingMutex);
    InvalidateQuestSizingLocked();
    g_liveHudRotation = hud;
    g_liveBackgroundRotation = background;
    g_liveHudRotationReady = true;
}
quest::QuickSettings quest::LiveQuickSettings(){
    return {g_liveMrMode.load(),g_liveMrHideBackdrop.load(),g_liveGameCameraLock.load(),
            g_liveStereoWindow.load()!=0,g_liveStereoWindowDepth.load(),g_liveHudPlacement.load(),
            g_liveBackgroundPlacement.load(),g_quickSettingsRevision.load(),g_quickSavedRevision.load(),
            g_liveBackgroundParallax.load(),g_liveBackgroundCopies.load(),g_liveHideSky.load()};
}
void SetLiveMixedReality(int mode,bool hideBackdrop,int keyRgb){
    g_liveMrKeyRgb.store(rmgxr::mixed_reality::KeyRgb(keyRgb));
    g_liveMrHideBackdrop.store(hideBackdrop);
    const int next=mode>=0&&mode<=2?mode:0;
    if(g_liveMrMode.exchange(next)!=next)CoreXRInputSetCameraBasis(false,1,0,0,1);
}
void RequestRecenter(){g_recenterRequests.fetch_add(1,std::memory_order_relaxed);}
void SetLiveStereoWindow(bool enabled,float depth){g_liveStereoWindow.store(enabled?1:0);g_liveStereoWindowDepth.store(std::isfinite(depth)?std::clamp(depth,0.f,3.f):2.f);}
void GetLiveStereoWindow(bool& enabled, float& depth)
{
    enabled = g_liveStereoWindow.load() != 0;
    depth = g_liveStereoWindowDepth.load();
}
void SetLiveMode(int mode){rmgxr::live_mode::Request(mode);}
void ToggleLiveVr(int configuredMode){rmgxr::live_mode::ToggleVr(configuredMode);}
int GetLiveMode(){const int pending=rmgxr::live_mode::pending.load(std::memory_order_acquire);return pending>=0?pending:rmgxr::live_mode::active.load(std::memory_order_acquire);}
int TakeLiveModeRequest(){return rmgxr::live_mode::Take();}
void SetLiveStandaloneSbs(float size,float depth,float convergence){g_liveSbsSize.store(std::clamp(size,.25f,2.f));g_liveSbsDepth.store(std::clamp(depth,0.f,2.f));g_liveSbsConvergence.store(std::clamp(convergence,.25f,20.f));}
void SetLiveDesktopDisplay(int mode){g_liveDesktopDisplay.store(mode==2?1:std::clamp(mode,0,3),std::memory_order_relaxed);}

void SetLiveGameCameraLock(int mode){g_liveGameCameraLock=std::clamp(mode,0,rmgxr::paper_tabletop::Hybrid);}
void RequestControlsReset(){CoreXRInputSetCameraBasis(false,1,0,0,1);CoreXRInputClear();g_controlsResetRequests.fetch_add(1);}
bool RequestMrEdgeCapture(){
    const char* path=std::getenv("XRM64_MR_EDGE_CAPTURE_DIR");
    if(!path||!*path||g_liveMrMode.load()!=1)return false;
    g_mrEdgeCaptureRequested.store(true);
    return true;
}
int GetLiveGameCameraLock(){return g_liveGameCameraLock.load();}
void SetLiveWorldRotation(float yaw,float pitch,float roll){
 std::lock_guard<std::mutex>lock(g_questSizingMutex);InvalidateQuestSizingLocked();
 const auto angle=[](float v){return std::isfinite(v)?std::clamp(v,-180.f,180.f):0.f;};
 g_liveWorldYaw=angle(yaw);g_liveWorldPitch=angle(pitch);g_liveWorldRoll=angle(roll);
}
void SetLiveWorld(float scale,float x,float y,float depth){
 std::lock_guard<std::mutex>lock(g_questSizingMutex);InvalidateQuestSizingLocked();
 const auto p=rmgxr::projection::ClampWorld({scale,x,y,depth});
 g_liveWorldScale.store(p.scale,std::memory_order_relaxed);g_liveWorldX.store(p.x,std::memory_order_relaxed);
 g_liveWorldY.store(p.y,std::memory_order_relaxed);g_liveWorldDepth.store(p.depth,std::memory_order_relaxed);
}
void SetLiveBackground(int enabled,int placement,float width,float height,float distance,float offsetX,float offsetY,int copies,float parallax){
 std::lock_guard<std::mutex>lock(g_questSizingMutex);InvalidateQuestSizingLocked();
 width=std::isfinite(width)?std::clamp(width,quest::PanelMinSize,200.f):20.f;
 g_liveBackgroundWidth.store(width,std::memory_order_relaxed);
 g_liveBackgroundHeight.store(std::isfinite(height)&&height>0?std::clamp(height,quest::PanelMinSize,150.f):std::max(quest::PanelMinSize,width*.75f),std::memory_order_relaxed);
 g_liveBackgroundCopies.store(std::clamp(copies,0,16),std::memory_order_relaxed);
 g_liveBackgroundParallax.store(std::isfinite(parallax)?std::clamp(parallax,0.f,3.f):1.f,std::memory_order_relaxed);
 g_liveBackgroundDistance.store(std::isfinite(distance)?std::clamp(distance,-quest::PanelDepthLimit,quest::PanelDepthLimit):20.f,std::memory_order_relaxed);
 g_liveBackgroundX.store(std::isfinite(offsetX)?std::clamp(offsetX,-quest::PanelOffsetLimit,quest::PanelOffsetLimit):0.f,std::memory_order_relaxed);
 g_liveBackgroundY.store(std::isfinite(offsetY)?std::clamp(offsetY,-quest::PanelOffsetLimit,quest::PanelOffsetLimit):0.f,std::memory_order_relaxed);
 g_liveBackgroundPlacement.store(placement==0?0:1,std::memory_order_relaxed);
 g_liveBackgroundEnabled.store(enabled?1:0,std::memory_order_relaxed);
}
void SetLiveHud(int placement,float width,float distance,float offsetX,float offsetY)
{
    std::lock_guard<std::mutex>lock(g_questSizingMutex);InvalidateQuestSizingLocked();
    g_liveHudWidth.store(std::isfinite(width)?std::clamp(width,quest::PanelMinSize,12.f):2.f,std::memory_order_relaxed);
    g_liveHudDistance.store(std::isfinite(distance)?std::clamp(distance,-quest::PanelDepthLimit,quest::PanelDepthLimit):2.5f,std::memory_order_relaxed);
    g_liveHudOffsetX.store(std::isfinite(offsetX)?std::clamp(offsetX,-quest::PanelOffsetLimit,quest::PanelOffsetLimit):0.f,std::memory_order_relaxed);
    g_liveHudOffsetY.store(std::isfinite(offsetY)?std::clamp(offsetY,-quest::PanelOffsetLimit,quest::PanelOffsetLimit):.15f,std::memory_order_relaxed);
    g_liveHudPlacement.store(placement==1?1:0,std::memory_order_relaxed);
}
void SetLiveStereoStrength(float percent)
{
    g_liveStereoStrengthPercent.store(std::clamp(percent, -5.0f, 5.0f),
                                      std::memory_order_relaxed);
}

void SetLiveStereoConvergence(float convergence)
{
    g_liveStereoConvergence.store(std::clamp(convergence, 0.0f, 1.0f),
                                  std::memory_order_relaxed);
}

struct OpenXRContext::Impl
{
    ::rmgxr::async_xr::Presenter xrPresenter;
#include "DirectEyeFrame.inl"
#include "DirectEyeDiagnostics.inl"
#include "DirectDesktopMirror.inl"
#include "DirectStandaloneSbs.inl"
    rmgxr::mixed_reality::KeyEdges directKeyEdges;
    using MrEdgeMode=rmgxr::mixed_reality::KeyEdges::Mode;
    const bool mrChromaBlocks=qEnvironmentVariableIntValue("XRM64_MR_CHROMA_BLOCKS")==1;
    bool directKeyEdgesSupported=false,directKeyEdgesLogged=false;
    void FilterDirectKeyEdges(){
        if(directOwnership[0]!=2||directOwnership[1]!=2)return;
        const bool capture=g_mrEdgeCaptureRequested.exchange(false);
        if(capture)CaptureDirectKeyEdge(false);
        bool applied=directKeyEdgesSupported;
        if(directKeyEdgesSupported&&directMrKeyRgb==rmgxr::mixed_reality::DefaultKeyRgb){
            for(unsigned eye=0;eye<2;++eye)
                applied=directKeyEdges.Apply(gl,directFbo[eye],directColorImages[eye],swapchainWidth,swapchainHeight,
                    GLenum(resizeFormat),mrChromaBlocks?MrEdgeMode::ChromaBlocks:MrEdgeMode::Silhouette)&&applied;
        }else applied=false;
        if(capture)CaptureDirectKeyEdge(true);
        if(applied&&!directKeyEdgesLogged){
            directKeyEdgesLogged=true;
            LogInfo(mrChromaBlocks?"MR 2x2 chroma boundary correction active":"MR silhouette key-edge correction active");
        }
    }
    void DestroyDirectKeyEdges(){
        directKeyEdges.Destroy(gl);
        g_mrEdgeCaptureRequested.store(false);
        directKeyEdgesSupported=false;directKeyEdgesLogged=false;
    }
    QOpenGLContext* glContext = nullptr;
    QOpenGLExtraFunctions* gl = nullptr;
    QWindow* window = nullptr;

    HWND hwnd = nullptr;
    HDC hdc = nullptr;
    HGLRC hglrc = nullptr;

    // 0.11A.1 fallback policy: XR owns a fixed desktop window size for the
    // duration of a native session. This deliberately trades desktop resize
    // freedom for stable GLideN64 viewport/VI assumptions until the renderer
    // is fully decoupled from Qt window dimensions.
    HWND xrFixedWindow = nullptr;
    RECT xrFixedWindowRect{};
    LONG_PTR xrFixedWindowStyle = 0;
    bool xrFixedWindowActive = false;
    bool xrFixedWindowLogged = false;

    XrInstance instance = XR_NULL_HANDLE;
    XrSystemId systemId = XR_NULL_SYSTEM_ID;
    XrSession session = XR_NULL_HANDLE;
    XrSpace localSpace = XR_NULL_HANDLE;
    XrSpace viewSpace = XR_NULL_HANDLE;
    std::array<XrSwapchain, 2> swapchains = {
        XR_NULL_HANDLE, XR_NULL_HANDLE
    };
    quest::Actions questActions;
    bool questInputActive=false;
    quest::DpadToggleGesture questDpadToggle;quest::ControlsResetGesture questControlsReset;quest::LinkedGrab questLinkedGrab;
    quest::WorldGrab questWorldGrab;quest::HudGrab questHudGrab,questBackgroundGrab;quest::Resize questResize;bool questHandsTracked=false;
    std::string gameProfileSection;
    std::uint64_t questSizingEpoch=0,questSizingRevision=0;
    XrSwapchain resizeSwapchain=XR_NULL_HANDLE;std::vector<XrSwapchainImageOpenGLKHR>resizeImages;
    int64_t resizeFormat=GL_RGBA8;bool resizePanelFailed=false;unsigned resizeMaxLayers=0;
#include "QuestQuickFrame.inl"
#include "QuestResizeFrame.inl"

    XrSessionState sessionState = XR_SESSION_STATE_UNKNOWN;
    XrEnvironmentBlendMode blendMode = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;

    std::array<std::vector<XrSwapchainImageOpenGLKHR>, 2> swapchainImages;
    XrSwapchain hudSwapchain = XR_NULL_HANDLE;
    std::vector<XrSwapchainImageOpenGLKHR> hudSwapchainImages;
    std::uint32_t hudSwapchainWidth = 0;
    std::uint32_t hudSwapchainHeight = 0;
    bool hudSwapchainSrgb = false;
    GLuint copyFramebuffer = 0;
    GLuint hudFramebuffer = 0;
    GLuint hudCopyProgram = 0;
    GLuint hudCopyVertexArray = 0;
    GLint hudCopySamplerLocation = -1;
    GLint hudCopyOpacityLocation = -1;
    GLint hudCopyRectCountLocation = -1;
    GLint hudCopyRectsLocation = -1;
    bool finalFrameHudLogged = false;
    RMGXRHunterGetOverlayFrameFn hunterGetOverlayFrameFn = nullptr;
    RMGXRHunterGetStateFn hunterGetStateFn = nullptr;
    RMGXRHunterGetCandidateFn hunterGetCandidateFn = nullptr;
    RMGXRHunterGetMaskElementCountFn hunterGetMaskElementCountFn = nullptr;
    RMGXRHunterGetMaskElementFn hunterGetMaskElementFn = nullptr;
    bool hunterOverlayApiLogged = false;
    bool hunterOverlayUnavailableLogged = false;
    std::array<float, kMaxHunterHudMaskRects * 4> hunterHudMaskRects{};
    int hunterHudMaskRectCount = 0;
    int hunterHudSeedCount = 0;
    int hunterHudGroupedMemberCount = 0;
    float hunterHudDistance = 1.35f;
    float hunterHudScale = 0.85f;
    float hunterHudOffsetX = 0.0f;
    float hunterHudOffsetY = 0.0f;
    float hunterHudOpacity = 1.0f;
    GLuint sourceFramebuffer = 0;
    GLuint sourceColorTexture = 0;
    GLuint sourceDepthTexture = 0;

    // 0.11A: these handles are owned by GLideN64, where each eligible draw is
    // rasterized directly into a dedicated left/right sidecar FBO before the
    // normal desktop draw. OpenXR never crops/copies the window framebuffer.
    std::array<GLuint, 2> nativeEyeFramebuffers{0, 0};
    std::array<GLuint, 2> nativeEyeColorTextures{0, 0};
    std::array<GLuint, 2> nativeEyeDepthTextures{0, 0};
    uint32_t nativeEyeSourceWidth = 1600;
    uint32_t nativeEyeSourceHeight = 1200;
    std::uint64_t nativeEyeFrameSerial = 0;
    bool nativeEyeCaptureReady = false;
    bool nativeEyeCaptureLogged = false;
    bool nativeEyeResourcesExternal = false;
    RMGXRNativeGetRasterEyeFrameFn nativeGetRasterEyeFrameFn = nullptr;
    RMGXRNativeMarkRasterFrameConsumedFn nativeMarkRasterFrameConsumedFn = nullptr;
    bool nativeRasterApiUnavailableLogged = false;
    GLuint stereoProgram = 0;
    GLuint stereoVertexArray = 0;
    GLint stereoColorSamplerLocation = -1;
    GLint stereoDepthSamplerLocation = -1;
    GLint stereoEyeSignLocation = -1;
    GLint stereoStrengthLocation = -1;
    GLint stereoConvergenceLocation = -1;
    GLint stereoDepthPreviewLocation = -1;
    GLuint projectionScreenProgram = 0;
    GLuint projectionScreenVertexArray = 0;
    GLint projectionScreenSamplerLocation = -1;
    GLint projectionScreenTextureScaleLocation = -1;
    GLint projectionScreenTextureOffsetLocation = -1;
    GLint projectionScreenViewProjectionLocation = -1;
    GLint projectionScreenSizeLocation = -1;
    GLint projectionScreenDistanceLocation = -1;
    GLint projectionScreenBorderColorLocation = -1;
    GLint projectionScreenBorderEnabledLocation = -1;
    GLuint depthMeshProgram = 0;
    GLuint depthMeshVertexArray = 0;
    GLuint depthMeshDepthRenderbuffer = 0;
    GLint depthMeshColorSamplerLocation = -1;
    GLint depthMeshDepthSamplerLocation = -1;
    GLint depthMeshTextureScaleLocation = -1;
    GLint depthMeshTextureOffsetLocation = -1;
    GLint depthMeshViewProjectionLocation = -1;
    GLint depthMeshScreenSizeLocation = -1;
    GLint depthMeshScreenDistanceLocation = -1;
    GLint depthMeshDepthScaleLocation = -1;
    GLint depthMeshConvergenceLocation = -1;
    GLint depthMeshGridSizeLocation = -1;
    GLint depthMeshEdgeThresholdLocation = -1;
    GLint depthMeshFarFlatThresholdLocation = -1;
    GLint depthMeshFeatherThresholdLocation = -1;
    GLint depthMeshMinimumAlphaLocation = -1;
    GLint depthMeshBorderColorLocation = -1;
    GLint depthMeshBorderEnabledLocation = -1;
    uint32_t sourceWidth = 0;
    uint32_t sourceHeight = 0;
    uint32_t depthValidationFrames = 0;
    bool depthValidationFinished = false;
    bool depthWarningLogged = false;
    uint32_t swapchainWidth = 0;
    uint32_t swapchainHeight = 0;
    uint32_t eyeImageWidth = 0;
    uint32_t activeSwapchainCount = 0;
    float hudSwapchainAspect = 4.0f / 3.0f;

    bool initialized = false;
    LiveSessionSettings liveSessionSettings;
    bool sessionRunning = false;
    bool exitRequested = false;

    XRMode mode = XRMode::VirtualScreen;
    float screenDistance = 2.5f;
    float screenWidth = 3.0f;
    float sbsEyeShiftPercent = 1.0f;
    float stereoStrengthPercent = 1.5f;
    float stereoConvergence = 0.10f;
    float stereoBaselineScale = kDefaultStereoBaselineScale;
    float headTranslationScale = kDefaultHeadTranslationScale;
    bool headReferenceValid = false;
    XrVector3f headReferenceCenter{0.0f, 0.0f, 0.0f};
    bool stereo6DofAmplifierLogged = false;
    bool nativeGeometrySbsProbeLogged = false;

    void RefreshLiveStereoSettings()
    {
        stereoStrengthPercent = g_liveStereoStrengthPercent.load(
            std::memory_order_relaxed);
        stereoConvergence = g_liveStereoConvergence.load(
            std::memory_order_relaxed);
    }


    static float ReadEnvironmentScale(const char* name, float fallback,
                                      float minimum, float maximum)
    {
        const char* configured = std::getenv(name);
        if (configured == nullptr || configured[0] == '\0')
            return fallback;

        char* parseEnd = nullptr;
        const float parsed = std::strtof(configured, &parseEnd);
        if (parseEnd == configured || !std::isfinite(parsed))
        {
            LogWarning(std::string(kStereo6DofAmplifierMarker) +
                       ": ignored invalid " + name + "=" + configured + ".");
            return fallback;
        }
        return std::clamp(parsed, minimum, maximum);
    }

    void RefreshPoseAmplifierSettings()
    {
        stereoBaselineScale = ReadEnvironmentScale(
            "RMG_XR_STEREO_BASELINE", kDefaultStereoBaselineScale,
            0.50f, 2.00f);
        headTranslationScale = ReadEnvironmentScale(
            "RMG_XR_HEAD_TRANSLATION", kDefaultHeadTranslationScale,
            0.50f, 2.00f);
    }

    void AmplifyDepthMeshStereoViews(std::array<XrView, 2>& views)
    {
        if ((!IsDepthMeshStereo() && !IsNativeStereoProjection()) ||
            activeSwapchainCount < 2U)
            return;

        const XrVector3f currentCenter{
            0.5f * (views[0].pose.position.x + views[1].pose.position.x),
            0.5f * (views[0].pose.position.y + views[1].pose.position.y),
            0.5f * (views[0].pose.position.z + views[1].pose.position.z)
        };

        if (!headReferenceValid)
        {
            headReferenceCenter = currentCenter;
            headReferenceValid = true;
        }

        const XrVector3f amplifiedCenter{
            headReferenceCenter.x +
                (currentCenter.x - headReferenceCenter.x) * headTranslationScale,
            headReferenceCenter.y +
                (currentCenter.y - headReferenceCenter.y) * headTranslationScale,
            headReferenceCenter.z +
                (currentCenter.z - headReferenceCenter.z) * headTranslationScale
        };

        const float physicalDx = views[1].pose.position.x - views[0].pose.position.x;
        const float physicalDy = views[1].pose.position.y - views[0].pose.position.y;
        const float physicalDz = views[1].pose.position.z - views[0].pose.position.z;
        const float physicalIpd = std::sqrt(
            physicalDx * physicalDx + physicalDy * physicalDy + physicalDz * physicalDz);

        for (uint32_t eye = 0; eye < 2U; ++eye)
        {
            const XrVector3f eyeOffset{
                views[eye].pose.position.x - currentCenter.x,
                views[eye].pose.position.y - currentCenter.y,
                views[eye].pose.position.z - currentCenter.z
            };
            views[eye].pose.position.x =
                amplifiedCenter.x + eyeOffset.x * stereoBaselineScale;
            views[eye].pose.position.y =
                amplifiedCenter.y + eyeOffset.y * stereoBaselineScale;
            views[eye].pose.position.z =
                amplifiedCenter.z + eyeOffset.z * stereoBaselineScale;
        }

        if (!stereo6DofAmplifierLogged)
        {
            stereo6DofAmplifierLogged = true;
            LogInfo(std::string(kStereo6DofAmplifierMarker) +
                " active: physical IPD=" + std::to_string(physicalIpd * 1000.0f) +
                " mm, virtual IPD=" +
                std::to_string(physicalIpd * stereoBaselineScale * 1000.0f) +
                " mm, stereo baseline=" + std::to_string(stereoBaselineScale) +
                "x, head translation=" + std::to_string(headTranslationScale) +
                "x. Orientation/FOV unchanged; depth-mesh projection path.");
        }
    }

    bool IsSBSTest() const
    {
        return mode == XRMode::SBSEyeRoutingTest;
    }
    bool NativeSBSProbeEnabled() const
    {
        const char* value = std::getenv("RMG_XR_NATIVE_SBS_PROBE");
        return value != nullptr && value[0] != '\0' && value[0] != '0';
    }

    bool IsNativeStereoProjection() const
    {
        return IsSBSTest() && NativeSBSProbeEnabled();
    }


    bool IsDepthStereo() const
    {
        return mode == XRMode::DepthStereoPrototype;
    }

    bool IsDepthPreview() const
    {
        return mode == XRMode::DepthBufferPreview;
    }

    bool IsPerEyeTargetValidation() const
    {
        return mode == XRMode::PerEyeTargetValidation;
    }

    bool IsDepthMeshStereo() const
    {
        return mode == XRMode::DepthMeshStereo;
    }

    bool UsesProjectionLayer() const
    {
        return IsPerEyeTargetValidation() || IsDepthMeshStereo() ||
               IsNativeStereoProjection();
    }

    bool UsesTwoEyeSwapchains() const
    {
        return IsSBSTest() || IsDepthStereo() || IsDepthPreview() ||
               UsesProjectionLayer();
    }

    const char* ModeName() const
    {
        switch (mode)
        {
        case XRMode::SBSEyeRoutingTest:
            return "SBS Eye Routing Test";
        case XRMode::DepthStereoPrototype:
            return "Depth Stereo Prototype";
        case XRMode::DepthBufferPreview:
            return "Depth Buffer Preview";
        case XRMode::PerEyeTargetValidation:
            return "World-Locked Projection Screen";
        case XRMode::DepthMeshStereo:
            return "Depth Mesh Stereo";
        default:
            return "Virtual Screen";
        }
    }

    bool Check(XrResult result, const char* operation)
    {
        if (XR_SUCCEEDED(result))
        {
            return true;
        }

        LogError(std::string(operation) + " failed: " + XrResultString(instance, result));
        return false;
    }

    bool HasExtension(const char* extensionName)
    {
        uint32_t extensionCount = 0;
        if (!Check(xrEnumerateInstanceExtensionProperties(nullptr, 0, &extensionCount, nullptr),
                   "xrEnumerateInstanceExtensionProperties"))
        {
            return false;
        }

        std::vector<XrExtensionProperties> extensions(extensionCount);
        for (auto& extension : extensions)
        {
            extension.type = XR_TYPE_EXTENSION_PROPERTIES;
        }
        if (!Check(xrEnumerateInstanceExtensionProperties(nullptr, extensionCount, &extensionCount,
                                                           extensions.data()),
                   "xrEnumerateInstanceExtensionProperties"))
        {
            return false;
        }

        return std::any_of(extensions.begin(), extensions.end(), [extensionName](const auto& extension)
        {
            return std::strcmp(extension.extensionName, extensionName) == 0;
        });
    }

    bool CreateInstance()
    {
        if (!HasExtension(XR_KHR_OPENGL_ENABLE_EXTENSION_NAME))
        {
            LogError("The active OpenXR runtime does not expose XR_KHR_opengl_enable.");
            return false;
        }

        const char* extensions[] = {XR_KHR_OPENGL_ENABLE_EXTENSION_NAME};

        XrInstanceCreateInfo createInfo{XR_TYPE_INSTANCE_CREATE_INFO};
        std::strncpy(createInfo.applicationInfo.applicationName, "XRM64",
                     XR_MAX_APPLICATION_NAME_SIZE - 1);
        createInfo.applicationInfo.applicationVersion = 1;
        std::strncpy(createInfo.applicationInfo.engineName, "RMG",
                     XR_MAX_ENGINE_NAME_SIZE - 1);
        createInfo.applicationInfo.engineVersion = 1;
        // Milestone 0.3 only uses OpenXR 1.0 functionality. Requesting 1.0
        // keeps compatibility with runtimes that have not exposed 1.1 yet.
        createInfo.applicationInfo.apiVersion = XR_MAKE_VERSION(1, 0, 0);
        createInfo.enabledExtensionCount = 1;
        createInfo.enabledExtensionNames = extensions;

        return Check(xrCreateInstance(&createInfo, &instance), "xrCreateInstance");
    }

    bool SelectSystem()
    {
        XrSystemGetInfo systemInfo{XR_TYPE_SYSTEM_GET_INFO};
        systemInfo.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;

        XrResult result = xrGetSystem(instance, &systemInfo, &systemId);
        if (result == XR_ERROR_FORM_FACTOR_UNAVAILABLE)
        {
            LogError("No OpenXR headset is currently available. Start the headset runtime first.");
            return false;
        }
        if (!Check(result, "xrGetSystem"))
        {
            return false;
        }

        XrSystemProperties properties{XR_TYPE_SYSTEM_PROPERTIES};
        if (!Check(xrGetSystemProperties(instance, systemId, &properties), "xrGetSystemProperties"))
        {
            return false;
        }

        LogInfo(std::string("OpenXR system: ") + properties.systemName);
        return true;
    }

    bool NativeFixedWindowEnabled() const
    {
        if (!IsNativeStereoProjection())
            return false;

        const char* value = std::getenv("RMG_XR_LOCK_WINDOW");
        if (value == nullptr)
            return false;
        return value[0] != '\0' && value[0] != '0';
    }

    void ApplyNativeFixedWindowPolicy()
    {
        if (!NativeFixedWindowEnabled() || hwnd == nullptr)
            return;

        HWND root = GetAncestor(hwnd, GA_ROOT);
        if (root == nullptr)
            root = hwnd;

        if (!xrFixedWindowActive)
        {
            xrFixedWindow = root;
            if (!GetWindowRect(xrFixedWindow, &xrFixedWindowRect))
                return;

            xrFixedWindowStyle = GetWindowLongPtrW(xrFixedWindow, GWL_STYLE);
            LONG_PTR lockedStyle =
                xrFixedWindowStyle & ~static_cast<LONG_PTR>(WS_THICKFRAME | WS_MAXIMIZEBOX);
            SetWindowLongPtrW(xrFixedWindow, GWL_STYLE, lockedStyle);

            const int width = xrFixedWindowRect.right - xrFixedWindowRect.left;
            const int height = xrFixedWindowRect.bottom - xrFixedWindowRect.top;
            SetWindowPos(
                xrFixedWindow, nullptr,
                xrFixedWindowRect.left, xrFixedWindowRect.top,
                width, height,
                SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);

            xrFixedWindowActive = true;
            if (!xrFixedWindowLogged)
            {
                xrFixedWindowLogged = true;
                LogInfo(
                    "0.11A.1 Fixed XR Window enabled: the current RMG window size is locked for the native session. Resize/maximize are disabled so GLideN64 viewport/VI scaling cannot change under OpenXR. A user-selectable XR render size can be exposed in Settings later.");
            }
            return;
        }

        if (!IsWindow(xrFixedWindow))
            return;

        RECT current{};
        if (!GetWindowRect(xrFixedWindow, &current))
            return;

        const int fixedWidth = xrFixedWindowRect.right - xrFixedWindowRect.left;
        const int fixedHeight = xrFixedWindowRect.bottom - xrFixedWindowRect.top;
        const int currentWidth = current.right - current.left;
        const int currentHeight = current.bottom - current.top;

        if (current.left != xrFixedWindowRect.left ||
            current.top != xrFixedWindowRect.top ||
            currentWidth != fixedWidth ||
            currentHeight != fixedHeight ||
            IsZoomed(xrFixedWindow))
        {
            if (IsZoomed(xrFixedWindow))
                ShowWindow(xrFixedWindow, SW_RESTORE);

            SetWindowPos(
                xrFixedWindow, nullptr,
                xrFixedWindowRect.left, xrFixedWindowRect.top,
                fixedWidth, fixedHeight,
                SWP_NOZORDER | SWP_NOACTIVATE);
        }
    }

    void RestoreNativeFixedWindowPolicy()
    {
        if (!xrFixedWindowActive || xrFixedWindow == nullptr)
            return;

        if (IsWindow(xrFixedWindow))
        {
            SetWindowLongPtrW(xrFixedWindow, GWL_STYLE, xrFixedWindowStyle);
            SetWindowPos(
                xrFixedWindow, nullptr,
                xrFixedWindowRect.left, xrFixedWindowRect.top,
                xrFixedWindowRect.right - xrFixedWindowRect.left,
                xrFixedWindowRect.bottom - xrFixedWindowRect.top,
                SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        }

        xrFixedWindow = nullptr;
        xrFixedWindowActive = false;
    }

    bool CheckGraphicsRequirements()
    {
        PFN_xrGetOpenGLGraphicsRequirementsKHR getRequirements = nullptr;
        if (!Check(xrGetInstanceProcAddr(instance, "xrGetOpenGLGraphicsRequirementsKHR",
                                         reinterpret_cast<PFN_xrVoidFunction*>(&getRequirements)),
                   "xrGetInstanceProcAddr(xrGetOpenGLGraphicsRequirementsKHR)"))
        {
            return false;
        }

        XrGraphicsRequirementsOpenGLKHR requirements{XR_TYPE_GRAPHICS_REQUIREMENTS_OPENGL_KHR};
        if (!Check(getRequirements(instance, systemId, &requirements),
                   "xrGetOpenGLGraphicsRequirementsKHR"))
        {
            return false;
        }

        const QSurfaceFormat format = glContext->format();
        const XrVersion contextVersion = XR_MAKE_VERSION(format.majorVersion(), format.minorVersion(), 0);
        if (contextVersion < requirements.minApiVersionSupported ||
            contextVersion > requirements.maxApiVersionSupported)
        {
            LogError("The active OpenGL context is " + std::to_string(format.majorVersion()) + "." +
                     std::to_string(format.minorVersion()) +
                     ", outside the OpenXR runtime's supported range.");
            return false;
        }

        return true;
    }

    bool CreateSession(bool allowAsync)
    {
        auto* nativeInterface = glContext->nativeInterface<QNativeInterface::QWGLContext>();
        if (nativeInterface == nullptr)
        {
            LogError("Qt did not provide a native WGL context.");
            return false;
        }

        hglrc = nativeInterface->nativeContext();
        hwnd = reinterpret_cast<HWND>(window->winId());
        hdc = GetDC(hwnd);
        if (hglrc == nullptr || hwnd == nullptr || hdc == nullptr)
        {
            LogError("Failed to retrieve the Win32 OpenGL handles required by OpenXR.");
            return false;
        }

        if (!CheckGraphicsRequirements())
        {
            return false;
        }

        XrGraphicsBindingOpenGLWin32KHR graphicsBinding{XR_TYPE_GRAPHICS_BINDING_OPENGL_WIN32_KHR};
        const bool requestAsync=allowAsync && DirectRequested() && NativeCameraRequested() &&
            qEnvironmentVariableIntValue("RMG_XR_ASYNC_CLOCK")==1;
        if(requestAsync&&!xrPresenter.Create(glContext,hdc,hglrc))
            LogWarning("XR clock: shared GL unavailable, using original timing");
        ::rmgxr::async_xr::Presenter::Binding binding(xrPresenter.context);
        if(!binding.Good())return false;
        graphicsBinding.hDC = xrPresenter.Enabled()?xrPresenter.context.Dc():hdc;
        graphicsBinding.hGLRC = xrPresenter.Enabled()?xrPresenter.context.Rc():hglrc;

        XrSessionCreateInfo sessionInfo{XR_TYPE_SESSION_CREATE_INFO};
        sessionInfo.next = &graphicsBinding;
        sessionInfo.systemId = systemId;

        auto created=xrCreateSession(instance, &sessionInfo, &session);
        if(!binding.Restore())return false;
        if(XR_FAILED(created)&&xrPresenter.Enabled()){
            LogWarning("XR clock: runtime rejected shared context, retrying with original timing");
            xrPresenter.context.Destroy();
            graphicsBinding.hDC=hdc;graphicsBinding.hGLRC=hglrc;session=XR_NULL_HANDLE;
            created=xrCreateSession(instance,&sessionInfo,&session);
        }
        if (!Check(created, "xrCreateSession"))
        {
            return false;
        }

        XrReferenceSpaceCreateInfo spaceInfo{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
        spaceInfo.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL;
        spaceInfo.poseInReferenceSpace.orientation.w = 1.0f;
        if (!Check(xrCreateReferenceSpace(session, &spaceInfo, &localSpace),
                   "xrCreateReferenceSpace(local)"))
        {
            return false;
        }

        XrReferenceSpaceCreateInfo viewSpaceInfo{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
        viewSpaceInfo.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_VIEW;
        viewSpaceInfo.poseInReferenceSpace.orientation.w = 1.0f;
        if (!Check(xrCreateReferenceSpace(session, &viewSpaceInfo, &viewSpace),
                   "xrCreateReferenceSpace(view)"))
        {
            return false;
        }

        uint32_t blendModeCount = 0;
        if (!Check(xrEnumerateEnvironmentBlendModes(instance, systemId,
                                                     XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,
                                                     0, &blendModeCount, nullptr),
                   "xrEnumerateEnvironmentBlendModes") || blendModeCount == 0)
        {
            LogError("The OpenXR runtime returned no environment blend modes.");
            return false;
        }

        std::vector<XrEnvironmentBlendMode> blendModes(blendModeCount);
        if (!Check(xrEnumerateEnvironmentBlendModes(instance, systemId,
                                                     XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,
                                                     blendModeCount, &blendModeCount,
                                                     blendModes.data()),
                   "xrEnumerateEnvironmentBlendModes"))
        {
            return false;
        }

        const auto opaque = std::find(blendModes.begin(), blendModes.end(),
                                      XR_ENVIRONMENT_BLEND_MODE_OPAQUE);
        blendMode = opaque != blendModes.end() ? *opaque : blendModes.front();
        return true;
    }

    GLuint CompileShader(GLenum type, const char* source, const char* label)
    {
        const GLuint shader = gl->glCreateShader(type);
        if (shader == 0)
        {
            LogError(std::string("Failed to create ") + label + " shader.");
            return 0;
        }

        gl->glShaderSource(shader, 1, &source, nullptr);
        gl->glCompileShader(shader);

        GLint compiled = GL_FALSE;
        gl->glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
        if (compiled == GL_TRUE)
        {
            return shader;
        }

        GLint logLength = 0;
        gl->glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
        std::string log(static_cast<size_t>(std::max(1, logLength)), '\0');
        gl->glGetShaderInfoLog(shader, logLength, nullptr, log.data());
        LogError(std::string(label) + " shader compilation failed: " + log);
        gl->glDeleteShader(shader);
        return 0;
    }

    bool ResolveNativeRasterApi()
    {
        if (nativeGetRasterEyeFrameFn != nullptr &&
            nativeMarkRasterFrameConsumedFn != nullptr)
        {
            return true;
        }

        HMODULE module = GetModuleHandleW(L"mupen64plus-video-GLideN64.dll");
        if (module == nullptr)
            return false;

        nativeGetRasterEyeFrameFn = reinterpret_cast<RMGXRNativeGetRasterEyeFrameFn>(
            GetProcAddress(module, "RMGXR_NativeStereo_GetRasterEyeFrame"));
        nativeMarkRasterFrameConsumedFn = reinterpret_cast<RMGXRNativeMarkRasterFrameConsumedFn>(
            GetProcAddress(module, "RMGXR_NativeStereo_MarkRasterFrameConsumed"));

        const bool resolved = nativeGetRasterEyeFrameFn != nullptr &&
                              nativeMarkRasterFrameConsumedFn != nullptr;
        if (resolved && !nativeEyeCaptureLogged)
        {
            nativeEyeCaptureLogged = true;
            LogInfo("0.11A.1 connected to GLideN64 stable published raster-eye API; OpenXR only receives completed frame-boundary eye pairs.");
        }
        return resolved;
    }

    bool ResolveHunterMaskApi()
    {
        if (hunterGetStateFn != nullptr &&
            hunterGetMaskElementCountFn != nullptr &&
            hunterGetMaskElementFn != nullptr)
        {
            return true;
        }

        HMODULE module = GetModuleHandleW(L"mupen64plus-video-GLideN64.dll");
        if (module == nullptr)
            return false;

        hunterGetStateFn = reinterpret_cast<RMGXRHunterGetStateFn>(
            GetProcAddress(module, "RMGXR_Hunter_GetState"));
        hunterGetCandidateFn = reinterpret_cast<RMGXRHunterGetCandidateFn>(
            GetProcAddress(module, "RMGXR_Hunter_GetCandidate"));
        hunterGetOverlayFrameFn = reinterpret_cast<RMGXRHunterGetOverlayFrameFn>(
            GetProcAddress(module, "RMGXR_Hunter_GetOverlayFrame"));
        hunterGetMaskElementCountFn = reinterpret_cast<RMGXRHunterGetMaskElementCountFn>(
            GetProcAddress(module, "RMGXR_Hunter_GetMaskElementCount"));
        hunterGetMaskElementFn = reinterpret_cast<RMGXRHunterGetMaskElementFn>(
            GetProcAddress(module, "RMGXR_Hunter_GetMaskElement"));

        const bool resolved = hunterGetStateFn != nullptr &&
                              hunterGetMaskElementCountFn != nullptr &&
                              hunterGetMaskElementFn != nullptr;
        if (resolved && !hunterOverlayApiLogged)
        {
            hunterOverlayApiLogged = true;
            LogInfo("Connected to GLideN64 0.9D real-element HUD mask feed.");
        }
        return resolved;
    }

    bool RefreshHunterHudMask()
    {
        hunterHudMaskRectCount = 0;
        hunterHudSeedCount = 0;
        hunterHudGroupedMemberCount = 0;

        if (!ResolveHunterMaskApi())
        {
            if (!hunterOverlayUnavailableLogged)
            {
                hunterOverlayUnavailableLogged = true;
                LogWarning("GLideN64 0.9D real-element mask feed is unavailable; the virtual HUD layer is disabled.");
            }
            return false;
        }

        RMGXRHunterState state{};
        state.structSize = sizeof(state);
        if (hunterGetStateFn(&state) == 0 ||
            state.apiVersion != RMGXR_HUNTER_API_VERSION ||
            state.sessionActive == 0)
        {
            return false;
        }

        std::uint32_t elementCount = 0;
        if (hunterGetMaskElementCountFn(&elementCount) == 0 || elementCount == 0)
            return false;

        elementCount = std::min<std::uint32_t>(elementCount, 512U);
        bool placementSet = false;
        std::uint32_t lastScope = std::numeric_limits<std::uint32_t>::max();
        std::uint64_t lastKey = 0;

        auto appendRect = [this](const RMGXRHunterMaskElement& element) {
            if (hunterHudMaskRectCount >= kMaxHunterHudMaskRects)
                return;

            const float rawMinX = std::clamp(std::min(element.minX, element.maxX), 0.0f, 1.0f);
            const float rawMaxX = std::clamp(std::max(element.minX, element.maxX), 0.0f, 1.0f);
            const float rawTopY = std::clamp(std::min(element.minY, element.maxY), 0.0f, 1.0f);
            const float rawBottomY = std::clamp(std::max(element.minY, element.maxY), 0.0f, 1.0f);
            if (rawMaxX - rawMinX < 0.0005f || rawBottomY - rawTopY < 0.0005f)
                return;

            // Real element bounds are already much tighter than a Pipeline
            // representative. Keep only a small safety pad for antialiased
            // edges and sub-pixel quantisation.
            constexpr float paddingX = 0.0035f;
            constexpr float paddingY = 0.0045f;
            const float minX = std::clamp(rawMinX - paddingX, 0.0f, 1.0f);
            const float maxX = std::clamp(rawMaxX + paddingX, 0.0f, 1.0f);
            const float minUvY = std::clamp(1.0f - rawBottomY - paddingY, 0.0f, 1.0f);
            const float maxUvY = std::clamp(1.0f - rawTopY + paddingY, 0.0f, 1.0f);

            for (int existing = 0; existing < hunterHudMaskRectCount; ++existing)
            {
                const int offset = existing * 4;
                const float difference =
                    std::fabs(hunterHudMaskRects[offset + 0] - minX) +
                    std::fabs(hunterHudMaskRects[offset + 1] - minUvY) +
                    std::fabs(hunterHudMaskRects[offset + 2] - maxX) +
                    std::fabs(hunterHudMaskRects[offset + 3] - maxUvY);
                if (difference < 0.006f)
                    return;
            }

            const int offset = hunterHudMaskRectCount * 4;
            hunterHudMaskRects[offset + 0] = minX;
            hunterHudMaskRects[offset + 1] = minUvY;
            hunterHudMaskRects[offset + 2] = maxX;
            hunterHudMaskRects[offset + 3] = maxUvY;
            ++hunterHudMaskRectCount;
        };

        for (std::uint32_t index = 0;
             index < elementCount && hunterHudMaskRectCount < kMaxHunterHudMaskRects;
             ++index)
        {
            RMGXRHunterMaskElement element{};
            element.structSize = sizeof(element);
            if (hunterGetMaskElementFn(index, &element) == 0 || element.ageFrames > 4U)
                continue;

            if (!placementSet)
            {
                hunterHudDistance = std::clamp(element.distance, 0.15f, 8.0f);
                hunterHudScale = std::clamp(element.scale, 0.10f, 4.0f);
                hunterHudOffsetX = std::clamp(element.offsetX, -4.0f, 4.0f);
                hunterHudOffsetY = std::clamp(element.offsetY, -4.0f, 4.0f);
                hunterHudOpacity = std::clamp(element.opacity, 0.0f, 1.0f);
                placementSet = true;
            }

            if (element.scope != lastScope || element.key != lastKey)
            {
                ++hunterHudSeedCount;
                lastScope = element.scope;
                lastKey = element.key;
            }
            else
            {
                ++hunterHudGroupedMemberCount;
            }

            appendRect(element);
        }

        // If the currently selected item is itself Headlocked, its live panel
        // sliders take precedence for this shared VIEW-space plane.
        if (state.selectedOverridePresent != 0 &&
            state.selectedRenderMode == RMGXR_HUNTER_RENDER_HEADLOCKED_HUD)
        {
            hunterHudDistance = std::clamp(state.distance, 0.15f, 8.0f);
            hunterHudScale = std::clamp(state.scale, 0.10f, 4.0f);
            hunterHudOffsetX = std::clamp(state.offsetX, -4.0f, 4.0f);
            hunterHudOffsetY = std::clamp(state.offsetY, -4.0f, 4.0f);
            hunterHudOpacity = std::clamp(state.opacity, 0.0f, 1.0f);
        }

        return hunterHudMaskRectCount > 0;
    }

    bool CreateHudCopyResources()
    {
        (void)kPipelineElementFeedMarker;
        if (hudCopyProgram != 0 && hudCopyVertexArray != 0 && hudFramebuffer != 0)
            return true;

        static constexpr const char* vertexShaderSource = R"GLSL(
#version 330 core
out vec2 vTexCoord;
void main()
{
    const vec2 positions[4] = vec2[4](
        vec2(-1.0, -1.0), vec2(1.0, -1.0),
        vec2(-1.0,  1.0), vec2(1.0,  1.0));
    const vec2 texCoords[4] = vec2[4](
        vec2(0.0, 0.0), vec2(1.0, 0.0),
        vec2(0.0, 1.0), vec2(1.0, 1.0));
    gl_Position = vec4(positions[gl_VertexID], 0.0, 1.0);
    vTexCoord = texCoords[gl_VertexID];
}
)GLSL";

        static constexpr const char* fragmentShaderSource = R"GLSL(
#version 330 core
in vec2 vTexCoord;
out vec4 fragColor;

uniform sampler2D uOverlayTexture;
uniform float uOpacity;
uniform int uHudRectCount;
uniform vec4 uHudRects[64];

float RectangleFeather(vec4 bounds, vec2 uv)
{
    vec2 edgeDistance = min(uv - bounds.xy, bounds.zw - uv);
    float inside = step(0.0, edgeDistance.x) *
                   step(0.0, edgeDistance.y);
    return inside * smoothstep(0.0, 0.0022,
                               min(edgeDistance.x, edgeDistance.y));
}

float RefinedHudAlpha(vec4 bounds, vec2 uv, vec3 color)
{
    vec2 textureSizeValue = vec2(textureSize(uOverlayTexture, 0));
    vec2 texel = 1.0 / max(textureSizeValue, vec2(1.0));
    vec2 extent = max(bounds.zw - bounds.xy, texel * 2.0);
    vec2 local = clamp((uv - bounds.xy) / extent, vec2(0.0), vec2(1.0));

    // Estimate the scene behind the HUD from four samples just outside the
    // candidate rectangle at the same local row/column. Using the minimum
    // color distance makes gradients and textured backgrounds less likely to
    // survive simply because one side of the rectangle differs.
    vec2 outside = max(texel * 3.0, vec2(0.0030, 0.0040));
    vec2 leftUv = vec2(max(bounds.x - outside.x, 0.0),
                       mix(bounds.y, bounds.w, local.y));
    vec2 rightUv = vec2(min(bounds.z + outside.x, 1.0),
                        mix(bounds.y, bounds.w, local.y));
    vec2 bottomUv = vec2(mix(bounds.x, bounds.z, local.x),
                         max(bounds.y - outside.y, 0.0));
    vec2 topUv = vec2(mix(bounds.x, bounds.z, local.x),
                      min(bounds.w + outside.y, 1.0));

    vec3 leftColor = texture(uOverlayTexture, leftUv).rgb;
    vec3 rightColor = texture(uOverlayTexture, rightUv).rgb;
    vec3 bottomColor = texture(uOverlayTexture, bottomUv).rgb;
    vec3 topColor = texture(uOverlayTexture, topUv).rgb;

    float backgroundDistance = min(
        min(length(color - leftColor), length(color - rightColor)),
        min(length(color - bottomColor), length(color - topColor)));

    // Preserve thin text strokes and icon outlines that differ locally even
    // when their absolute color happens to resemble the nearby background.
    vec3 localAverage =
        texture(uOverlayTexture, uv + vec2(texel.x * 2.0, 0.0)).rgb +
        texture(uOverlayTexture, uv - vec2(texel.x * 2.0, 0.0)).rgb +
        texture(uOverlayTexture, uv + vec2(0.0, texel.y * 2.0)).rgb +
        texture(uOverlayTexture, uv - vec2(0.0, texel.y * 2.0)).rgb;
    localAverage *= 0.25;
    float localContrast = length(color - localAverage);

    float backgroundReject = smoothstep(0.075, 0.235, backgroundDistance);
    float detailKeep = smoothstep(0.030, 0.115, localContrast) * 0.72;
    return max(backgroundReject, detailKeep);
}

void main()
{
    vec4 source = texture(uOverlayTexture, vTexCoord);
    float maskAlpha = 0.0;

    for (int index = 0; index < 64; ++index)
    {
        if (index >= uHudRectCount)
            break;

        vec4 bounds = uHudRects[index];
        float rectangleAlpha = RectangleFeather(bounds, vTexCoord);
        if (rectangleAlpha <= 0.0)
            continue;

        float refinedAlpha = RefinedHudAlpha(bounds, vTexCoord, source.rgb);
        maskAlpha = max(maskAlpha, rectangleAlpha * refinedAlpha);
    }

    if (maskAlpha <= 0.001)
    {
        fragColor = vec4(0.0);
        return;
    }

    source.a = clamp(uOpacity, 0.0, 1.0) * maskAlpha;
    fragColor = source;
}
)GLSL";

        const GLuint vertexShader = CompileShader(GL_VERTEX_SHADER,
                                                   vertexShaderSource,
                                                   "Hunter HUD copy vertex");
        if (vertexShader == 0)
            return false;
        const GLuint fragmentShader = CompileShader(GL_FRAGMENT_SHADER,
                                                     fragmentShaderSource,
                                                     "Hunter HUD copy fragment");
        if (fragmentShader == 0)
        {
            gl->glDeleteShader(vertexShader);
            return false;
        }

        hudCopyProgram = gl->glCreateProgram();
        gl->glAttachShader(hudCopyProgram, vertexShader);
        gl->glAttachShader(hudCopyProgram, fragmentShader);
        gl->glLinkProgram(hudCopyProgram);
        gl->glDeleteShader(vertexShader);
        gl->glDeleteShader(fragmentShader);

        GLint linked = GL_FALSE;
        gl->glGetProgramiv(hudCopyProgram, GL_LINK_STATUS, &linked);
        if (linked != GL_TRUE)
        {
            GLint logLength = 0;
            gl->glGetProgramiv(hudCopyProgram, GL_INFO_LOG_LENGTH, &logLength);
            std::string log(static_cast<size_t>(std::max(1, logLength)), '\0');
            gl->glGetProgramInfoLog(hudCopyProgram, logLength, nullptr, log.data());
            LogError("Hunter HUD copy program link failed: " + log);
            gl->glDeleteProgram(hudCopyProgram);
            hudCopyProgram = 0;
            return false;
        }

        hudCopySamplerLocation = gl->glGetUniformLocation(hudCopyProgram,
                                                           "uOverlayTexture");
        hudCopyOpacityLocation = gl->glGetUniformLocation(hudCopyProgram,
                                                           "uOpacity");
        hudCopyRectCountLocation = gl->glGetUniformLocation(hudCopyProgram,
                                                             "uHudRectCount");
        hudCopyRectsLocation = gl->glGetUniformLocation(hudCopyProgram,
                                                         "uHudRects");
        gl->glGenVertexArrays(1, &hudCopyVertexArray);
        gl->glGenFramebuffers(1, &hudFramebuffer);
        if (hudCopyVertexArray == 0 || hudFramebuffer == 0)
        {
            LogError("Failed to allocate Hunter HUD copy resources.");
            return false;
        }
        return true;
    }

    bool CreateHudSwapchain(int64_t selectedFormat,
                            const XrSystemGraphicsProperties& graphicsProperties)
    {
        const auto disableOptionalHud = [this](const char* reason) {
            if (hudSwapchain != XR_NULL_HANDLE)
            {
                xrDestroySwapchain(hudSwapchain);
                hudSwapchain = XR_NULL_HANDLE;
            }
            hudSwapchainImages.clear();
            hudSwapchainWidth = 0;
            hudSwapchainHeight = 0;
            hudSwapchainSrgb = false;
            LogWarning(reason);
            // Headlocked composition is optional. Never regress the working
            // projection/depth-mesh path merely because this extra layer failed.
            return true;
        };

        const std::uint32_t baseLayerCount = UsesProjectionLayer()
            ? 1U : activeSwapchainCount;
        if (graphicsProperties.maxLayerCount < baseLayerCount + 1U)
        {
            return disableOptionalHud(
                "The OpenXR runtime does not expose one spare composition layer; live Headlocked HUD is disabled.");
        }

        // 0.9E: keep the successful 0.9D HUD texture geometry independent
        // from the projection-eye swapchain aspect. Projection views are close
        // to square on modern HMDs, while the captured N64 framebuffer is not.
        const float hudAspect = std::max(0.10f, hudSwapchainAspect);
        hudSwapchainWidth = std::max(1U, std::min(
            kPreferredHudImageWidth, graphicsProperties.maxSwapchainImageWidth));
        hudSwapchainHeight = std::max(1U, static_cast<std::uint32_t>(
            std::lround(static_cast<float>(hudSwapchainWidth) / hudAspect)));
        if (hudSwapchainHeight > graphicsProperties.maxSwapchainImageHeight)
        {
            hudSwapchainHeight = graphicsProperties.maxSwapchainImageHeight;
            hudSwapchainWidth = std::max(1U, static_cast<std::uint32_t>(
                std::lround(static_cast<float>(hudSwapchainHeight) * hudAspect)));
        }
        hudSwapchainSrgb = selectedFormat == kPreferredSwapchainFormatSrgb;
        XrSwapchainCreateInfo info{XR_TYPE_SWAPCHAIN_CREATE_INFO};
        info.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT;
        info.format = selectedFormat;
        info.sampleCount = 1;
        info.width = hudSwapchainWidth;
        info.height = hudSwapchainHeight;
        info.faceCount = 1;
        info.arraySize = 1;
        info.mipCount = 1;
        const bool directHud=DirectRequested()&&NativeCameraRequested()&&
            (selectedFormat==kPreferredSwapchainFormatSrgb||selectedFormat==kPreferredSwapchainFormatRgba);
        XrResult result;
        if(directHud){
            info.usageFlags|=XR_SWAPCHAIN_USAGE_SAMPLED_BIT|XR_SWAPCHAIN_USAGE_TRANSFER_DST_BIT;
            result=xrCreateSwapchain(session,&info,&hudSwapchain);
            if(XR_FAILED(result)&&!xrPresenter.Enabled()){
                info.usageFlags=XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT;
                result=xrCreateSwapchain(session,&info,&hudSwapchain);
            }
        }else result=xrCreateSwapchain(session,&info,&hudSwapchain);
        if (!Check(result,
                   "xrCreateSwapchain(Hunter HUD)"))
        {
            return disableOptionalHud(
                "Live Headlocked HUD swapchain could not be created; other XR rendering remains active.");
        }

        uint32_t imageCount = 0;
        if (!Check(xrEnumerateSwapchainImages(hudSwapchain, 0, &imageCount, nullptr),
                   "xrEnumerateSwapchainImages(Hunter HUD count)"))
        {
            return disableOptionalHud(
                "Live Headlocked HUD image enumeration failed; other XR rendering remains active.");
        }
        hudSwapchainImages.resize(imageCount);
        for (auto& image : hudSwapchainImages)
            image.type = XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_KHR;
        if (!Check(xrEnumerateSwapchainImages(
                       hudSwapchain, imageCount, &imageCount,
                       reinterpret_cast<XrSwapchainImageBaseHeader*>(hudSwapchainImages.data())),
                   "xrEnumerateSwapchainImages(Hunter HUD)"))
        {
            return disableOptionalHud(
                "Live Headlocked HUD images could not be opened; other XR rendering remains active.");
        }

        if (!xrPresenter.Enabled() && !CreateHudCopyResources())
        {
            return disableOptionalHud(
                "Live Headlocked HUD copy resources failed; other XR rendering remains active.");
        }
        LogInfo("HD Virtual HUD Plane target created at " +
                std::to_string(hudSwapchainWidth) + "x" +
                std::to_string(hudSwapchainHeight) +
                " (VIEW space; 3072-wide target requested when supported).");
        return true;
    }

    bool RenderElementMaskedHudSwapchain()
    {
        if (hudSwapchain == XR_NULL_HANDLE || hudSwapchainImages.empty() ||
            sourceColorTexture == 0 || sourceWidth == 0 || sourceHeight == 0 ||
            !CreateHudCopyResources() || !RefreshHunterHudMask())
        {
            return false;
        }

        uint32_t imageIndex = 0;
        XrSwapchainImageAcquireInfo acquireInfo{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
        if (!Check(xrAcquireSwapchainImage(hudSwapchain, &acquireInfo, &imageIndex),
                   "xrAcquireSwapchainImage(final-frame HUD)"))
        {
            return false;
        }

        XrSwapchainImageWaitInfo waitInfo{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
        waitInfo.timeout = XR_INFINITE_DURATION;
        if (!Check(xrWaitSwapchainImage(hudSwapchain, &waitInfo),
                   "xrWaitSwapchainImage(final-frame HUD)"))
        {
            return false;
        }

        GLint previousDrawFramebuffer = 0;
        GLint previousViewport[4] = {0, 0, 0, 0};
        GLint previousProgram = 0;
        GLint previousVertexArray = 0;
        GLint previousActiveTexture = GL_TEXTURE0;
        GLint previousTexture = 0;
        GLfloat previousClearColor[4] = {0, 0, 0, 0};
        GLboolean previousColorMask[4] = {GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE};
        const GLboolean blendEnabled = gl->glIsEnabled(GL_BLEND);
        const GLboolean depthEnabled = gl->glIsEnabled(GL_DEPTH_TEST);
        const GLboolean cullEnabled = gl->glIsEnabled(GL_CULL_FACE);
        const GLboolean scissorEnabled = gl->glIsEnabled(GL_SCISSOR_TEST);
        const GLboolean framebufferSrgbEnabled = gl->glIsEnabled(GL_FRAMEBUFFER_SRGB);
        gl->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previousDrawFramebuffer);
        gl->glGetIntegerv(GL_VIEWPORT, previousViewport);
        gl->glGetIntegerv(GL_CURRENT_PROGRAM, &previousProgram);
        gl->glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &previousVertexArray);
        gl->glGetIntegerv(GL_ACTIVE_TEXTURE, &previousActiveTexture);
        gl->glActiveTexture(GL_TEXTURE0);
        gl->glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);
        gl->glGetFloatv(GL_COLOR_CLEAR_VALUE, previousClearColor);
        gl->glGetBooleanv(GL_COLOR_WRITEMASK, previousColorMask);

        gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER, hudFramebuffer);
        gl->glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                                   GL_TEXTURE_2D,
                                   hudSwapchainImages[imageIndex].image, 0);
        const GLenum status = gl->glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER);
        bool rendered = status == GL_FRAMEBUFFER_COMPLETE;
        if (rendered)
        {
            gl->glViewport(0, 0, static_cast<GLsizei>(hudSwapchainWidth),
                           static_cast<GLsizei>(hudSwapchainHeight));
            gl->glDisable(GL_BLEND);
            gl->glDisable(GL_DEPTH_TEST);
            gl->glDisable(GL_CULL_FACE);
            gl->glDisable(GL_SCISSOR_TEST);
            if (hudSwapchainSrgb)
                gl->glEnable(GL_FRAMEBUFFER_SRGB);
            else
                gl->glDisable(GL_FRAMEBUFFER_SRGB);
            gl->glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
            gl->glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
            gl->glClear(GL_COLOR_BUFFER_BIT);
            gl->glUseProgram(hudCopyProgram);
            gl->glBindVertexArray(hudCopyVertexArray);
            gl->glActiveTexture(GL_TEXTURE0);
            gl->glBindTexture(GL_TEXTURE_2D, sourceColorTexture);
            gl->glUniform1i(hudCopySamplerLocation, 0);
            gl->glUniform1f(hudCopyOpacityLocation, hunterHudOpacity);
            gl->glUniform1i(hudCopyRectCountLocation, hunterHudMaskRectCount);
            gl->glUniform4fv(hudCopyRectsLocation, hunterHudMaskRectCount,
                             hunterHudMaskRects.data());
            gl->glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
            gl->glFlush();

            if (!finalFrameHudLogged)
            {
                finalFrameHudLogged = true;
                LogInfo("Pipeline Element Feed + HD HUD 0.9D active: GLideN64 expands Headlocked Pipeline/Material overrides to real HUD Elements; 3072-wide HUD target requested; draw replay disabled.");
            }
        }
        else
        {
            LogWarning("Final-frame HUD OpenXR framebuffer is incomplete.");
        }

        gl->glBindVertexArray(previousVertexArray);
        gl->glUseProgram(previousProgram);
        gl->glBindTexture(GL_TEXTURE_2D, previousTexture);
        gl->glActiveTexture(previousActiveTexture);
        gl->glViewport(previousViewport[0], previousViewport[1],
                       previousViewport[2], previousViewport[3]);
        gl->glClearColor(previousClearColor[0], previousClearColor[1],
                         previousClearColor[2], previousClearColor[3]);
        gl->glColorMask(previousColorMask[0], previousColorMask[1],
                        previousColorMask[2], previousColorMask[3]);
        if (blendEnabled) gl->glEnable(GL_BLEND); else gl->glDisable(GL_BLEND);
        if (depthEnabled) gl->glEnable(GL_DEPTH_TEST); else gl->glDisable(GL_DEPTH_TEST);
        if (cullEnabled) gl->glEnable(GL_CULL_FACE); else gl->glDisable(GL_CULL_FACE);
        if (scissorEnabled) gl->glEnable(GL_SCISSOR_TEST); else gl->glDisable(GL_SCISSOR_TEST);
        if (framebufferSrgbEnabled) gl->glEnable(GL_FRAMEBUFFER_SRGB); else gl->glDisable(GL_FRAMEBUFFER_SRGB);
        gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER, previousDrawFramebuffer);

        XrSwapchainImageReleaseInfo releaseInfo{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
        if (!Check(xrReleaseSwapchainImage(hudSwapchain, &releaseInfo),
                   "xrReleaseSwapchainImage(final-frame HUD)"))
        {
            return false;
        }
        return rendered;
    }

    bool CreateProjectionScreenResources()
    {
        static constexpr const char* vertexShaderSource = R"GLSL(
#version 330 core
out vec2 vTexCoord;

uniform mat4 uViewProjection;
uniform vec2 uScreenSize;
uniform float uScreenDistance;

void main()
{
    const vec2 positions[4] = vec2[4](
        vec2(-1.0, -1.0),
        vec2( 1.0, -1.0),
        vec2(-1.0,  1.0),
        vec2( 1.0,  1.0)
    );
    const vec2 texCoords[4] = vec2[4](
        vec2(0.0, 0.0),
        vec2(1.0, 0.0),
        vec2(0.0, 1.0),
        vec2(1.0, 1.0)
    );

    vec2 position = positions[gl_VertexID];
    vec3 worldPosition = vec3(position * uScreenSize * 0.5, -uScreenDistance);
    gl_Position = uViewProjection * vec4(worldPosition, 1.0);
    vTexCoord = texCoords[gl_VertexID];
}
)GLSL";

        static constexpr const char* fragmentShaderSource = R"GLSL(
#version 330 core
in vec2 vTexCoord;
out vec4 fragColor;

uniform sampler2D uColorTexture;
uniform vec2 uTextureScale;
uniform vec2 uTextureOffset;
uniform vec4 uBorderColor;
uniform int uBorderEnabled;

void main()
{
    vec2 sampleUv = clamp(vTexCoord, vec2(0.0), vec2(1.0)) *
                    uTextureScale + uTextureOffset;
    vec4 color = texture(uColorTexture, sampleUv);
    float edgeDistance = min(min(vTexCoord.x, 1.0 - vTexCoord.x),
                             min(vTexCoord.y, 1.0 - vTexCoord.y));
    if (uBorderEnabled != 0 && edgeDistance < 0.006)
    {
        color = uBorderColor;
    }
    fragColor = color;
}
)GLSL";

        const GLuint vertexShader = CompileShader(GL_VERTEX_SHADER,
                                                   vertexShaderSource,
                                                   "projection-screen vertex");
        if (vertexShader == 0)
        {
            return false;
        }
        const GLuint fragmentShader = CompileShader(GL_FRAGMENT_SHADER,
                                                     fragmentShaderSource,
                                                     "projection-screen fragment");
        if (fragmentShader == 0)
        {
            gl->glDeleteShader(vertexShader);
            return false;
        }

        projectionScreenProgram = gl->glCreateProgram();
        gl->glAttachShader(projectionScreenProgram, vertexShader);
        gl->glAttachShader(projectionScreenProgram, fragmentShader);
        gl->glLinkProgram(projectionScreenProgram);
        gl->glDeleteShader(vertexShader);
        gl->glDeleteShader(fragmentShader);

        GLint linked = GL_FALSE;
        gl->glGetProgramiv(projectionScreenProgram, GL_LINK_STATUS, &linked);
        if (linked != GL_TRUE)
        {
            GLint logLength = 0;
            gl->glGetProgramiv(projectionScreenProgram, GL_INFO_LOG_LENGTH, &logLength);
            std::string log(static_cast<size_t>(std::max(1, logLength)), '\0');
            gl->glGetProgramInfoLog(projectionScreenProgram, logLength, nullptr, log.data());
            LogError("Projection-screen shader program link failed: " + log);
            gl->glDeleteProgram(projectionScreenProgram);
            projectionScreenProgram = 0;
            return false;
        }

        projectionScreenSamplerLocation = gl->glGetUniformLocation(
            projectionScreenProgram, "uColorTexture");
        projectionScreenTextureScaleLocation = gl->glGetUniformLocation(
            projectionScreenProgram, "uTextureScale");
        projectionScreenTextureOffsetLocation = gl->glGetUniformLocation(
            projectionScreenProgram, "uTextureOffset");
        projectionScreenViewProjectionLocation = gl->glGetUniformLocation(
            projectionScreenProgram, "uViewProjection");
        projectionScreenSizeLocation = gl->glGetUniformLocation(
            projectionScreenProgram, "uScreenSize");
        projectionScreenDistanceLocation = gl->glGetUniformLocation(
            projectionScreenProgram, "uScreenDistance");
        projectionScreenBorderColorLocation = gl->glGetUniformLocation(
            projectionScreenProgram, "uBorderColor");
        projectionScreenBorderEnabledLocation = gl->glGetUniformLocation(
            projectionScreenProgram, "uBorderEnabled");

        gl->glGenVertexArrays(1, &projectionScreenVertexArray);
        gl->glGenFramebuffers(1, &sourceFramebuffer);
        gl->glGenTextures(1, &sourceColorTexture);
        gl->glGenTextures(1, &sourceDepthTexture);
        if (projectionScreenVertexArray == 0 || sourceFramebuffer == 0 ||
            sourceColorTexture == 0 || sourceDepthTexture == 0)
        {
            LogError("Failed to allocate world-locked projection-screen resources.");
            return false;
        }

        LogInfo("World-locked projection-screen renderer created (OpenXR per-eye FOV and pose enabled).");
        return true;
    }

    bool CreateDepthMeshResources()
    {
        // Reuse the projection-screen renderer as a flat backfill layer.
        // It hides disocclusion holes without touching GLideN64's render path.
        if (!CreateProjectionScreenResources())
        {
            return false;
        }

        static constexpr const char* vertexShaderSource = R"GLSL(
#version 330 core

out VS_OUT
{
    vec2 texCoord;
    float proximity;
} vertexOut;

uniform sampler2D uDepthTexture;
uniform vec2 uTextureScale;
uniform vec2 uTextureOffset;
uniform mat4 uViewProjection;
uniform vec2 uScreenSize;
uniform float uScreenDistance;
uniform float uDepthScale;
uniform float uConvergence;
uniform ivec2 uGridSize;

float ExpandedProximity(float rawDepth)
{
    float rawProximity = max(1.0 - clamp(rawDepth, 0.0, 1.0), 0.0);
    return clamp(log2(1.0 + rawProximity * 16384.0) / log2(16385.0),
                 0.0, 1.0);
}

vec2 MapEyeUv(vec2 logicalUv)
{
    return clamp(logicalUv, vec2(0.0), vec2(1.0)) *
           uTextureScale + uTextureOffset;
}

void main()
{
    const ivec2 offsets[6] = ivec2[6](
        ivec2(0, 0), ivec2(1, 0), ivec2(0, 1),
        ivec2(0, 1), ivec2(1, 0), ivec2(1, 1)
    );

    int cellsX = max(uGridSize.x - 1, 1);
    int cell = gl_VertexID / 6;
    int corner = gl_VertexID - cell * 6;
    ivec2 cellCoord = ivec2(cell % cellsX, cell / cellsX);
    ivec2 sampleCoord = cellCoord + offsets[corner];
    vec2 denominator = vec2(max(uGridSize.x - 1, 1), max(uGridSize.y - 1, 1));
    vec2 uv = vec2(sampleCoord) / denominator;

    // Bilateral smoothing reduces stair steps on surfaces while preserving
    // strong foreground/background discontinuities.
    vec2 safeScale = max(uTextureScale, vec2(0.0001));
    vec2 logicalTexel =
        (1.0 / vec2(textureSize(uDepthTexture, 0))) / safeScale;
    float center = ExpandedProximity(
        texture(uDepthTexture, MapEyeUv(uv)).r);
    float weighted = center * 4.0;
    float totalWeight = 4.0;
    for (int y = -1; y <= 1; ++y)
    {
        for (int x = -1; x <= 1; ++x)
        {
            if (x == 0 && y == 0)
            {
                continue;
            }
            float sampleValue = ExpandedProximity(
                texture(uDepthTexture,
                        MapEyeUv(uv + vec2(x, y) * logicalTexel)).r);
            float difference = abs(sampleValue - center);
            float sampleWeight = 1.0 - smoothstep(0.025, 0.10, difference);
            weighted += sampleValue * sampleWeight;
            totalWeight += sampleWeight;
        }
    }
    float proximity = clamp(weighted / max(totalWeight, 0.0001), 0.0, 1.0);

    vec2 plane = uv * 2.0 - 1.0;
    float depthOffset = (proximity - uConvergence) * uDepthScale;
    vec3 worldPosition = vec3(plane * uScreenSize * 0.5,
                              -uScreenDistance + depthOffset);

    gl_Position = uViewProjection * vec4(worldPosition, 1.0);
    vertexOut.texCoord = uv;
    vertexOut.proximity = proximity;
}
)GLSL";

        static constexpr const char* geometryShaderSource = R"GLSL(
#version 330 core
layout(triangles) in;
layout(triangle_strip, max_vertices = 3) out;

in VS_OUT
{
    vec2 texCoord;
    float proximity;
} geometryIn[];

out vec2 vTexCoord;
out float vProximity;
uniform float uEdgeThreshold;
uniform float uFarFlatThreshold;

void main()
{
    float minimumDepth = min(geometryIn[0].proximity,
                             min(geometryIn[1].proximity, geometryIn[2].proximity));
    float maximumDepth = max(geometryIn[0].proximity,
                             max(geometryIn[1].proximity, geometryIn[2].proximity));

    // Keep invalid or very distant pixels on the flat backfill layer.
    if (maximumDepth < uFarFlatThreshold)
    {
        return;
    }

    // Do not bridge foreground silhouettes to distant background geometry.
    if (maximumDepth - minimumDepth > uEdgeThreshold)
    {
        return;
    }

    for (int index = 0; index < 3; ++index)
    {
        gl_Position = gl_in[index].gl_Position;
        vTexCoord = geometryIn[index].texCoord;
        vProximity = geometryIn[index].proximity;
        EmitVertex();
    }
    EndPrimitive();
}
)GLSL";

        static constexpr const char* fragmentShaderSource = R"GLSL(
#version 330 core
in vec2 vTexCoord;
in float vProximity;
out vec4 fragColor;

uniform sampler2D uColorTexture;
uniform sampler2D uDepthTexture;
uniform vec2 uTextureScale;
uniform vec2 uTextureOffset;
uniform float uFeatherThreshold;
uniform float uMinimumAlpha;
uniform vec4 uBorderColor;
uniform int uBorderEnabled;

float ExpandedProximity(float rawDepth)
{
    float rawProximity = max(1.0 - clamp(rawDepth, 0.0, 1.0), 0.0);
    return clamp(log2(1.0 + rawProximity * 16384.0) / log2(16385.0),
                 0.0, 1.0);
}

vec2 MapEyeUv(vec2 logicalUv)
{
    return clamp(logicalUv, vec2(0.0), vec2(1.0)) *
           uTextureScale + uTextureOffset;
}

void main()
{
    vec4 color = texture(uColorTexture, MapEyeUv(vTexCoord));

    vec2 safeScale = max(uTextureScale, vec2(0.0001));
    vec2 logicalTexel =
        (1.0 / vec2(textureSize(uDepthTexture, 0))) / safeScale;
    float minimumDepth = vProximity;
    float maximumDepth = vProximity;
    const vec2 taps[4] = vec2[4](
        vec2(-1.0, 0.0), vec2(1.0, 0.0),
        vec2(0.0, -1.0), vec2(0.0, 1.0)
    );
    for (int index = 0; index < 4; ++index)
    {
        float sampleDepth = ExpandedProximity(
            texture(uDepthTexture,
                    MapEyeUv(vTexCoord + taps[index] * logicalTexel)).r);
        minimumDepth = min(minimumDepth, sampleDepth);
        maximumDepth = max(maximumDepth, sampleDepth);
    }

    // Feather only hard depth transitions into the flat backfill layer.
    float localRange = maximumDepth - minimumDepth;
    float alpha = 1.0 - smoothstep(uFeatherThreshold,
                                   uFeatherThreshold * 1.8,
                                   localRange);

    float edgeDistance = min(min(vTexCoord.x, 1.0 - vTexCoord.x),
                             min(vTexCoord.y, 1.0 - vTexCoord.y));
    if (uBorderEnabled != 0 && edgeDistance < 0.006)
    {
        color = uBorderColor;
        alpha = 1.0;
    }
    // A large hard alpha floor leaves ghost copies on strong depth edges.
    // Native dual-eye mode uses a very small floor so rejected/discontinuous
    // regions fall back cleanly to the flat backfill instead.
    fragColor = vec4(color.rgb, color.a * max(alpha, uMinimumAlpha));
}
)GLSL";

        const GLuint vertexShader = CompileShader(GL_VERTEX_SHADER,
                                                   vertexShaderSource,
                                                   "depth-mesh vertex");
        if (vertexShader == 0)
        {
            return false;
        }
        const GLuint geometryShader = CompileShader(GL_GEOMETRY_SHADER,
                                                     geometryShaderSource,
                                                     "depth-mesh geometry");
        if (geometryShader == 0)
        {
            gl->glDeleteShader(vertexShader);
            return false;
        }
        const GLuint fragmentShader = CompileShader(GL_FRAGMENT_SHADER,
                                                     fragmentShaderSource,
                                                     "depth-mesh fragment");
        if (fragmentShader == 0)
        {
            gl->glDeleteShader(vertexShader);
            gl->glDeleteShader(geometryShader);
            return false;
        }

        depthMeshProgram = gl->glCreateProgram();
        gl->glAttachShader(depthMeshProgram, vertexShader);
        gl->glAttachShader(depthMeshProgram, geometryShader);
        gl->glAttachShader(depthMeshProgram, fragmentShader);
        gl->glLinkProgram(depthMeshProgram);
        gl->glDeleteShader(vertexShader);
        gl->glDeleteShader(geometryShader);
        gl->glDeleteShader(fragmentShader);

        GLint linked = GL_FALSE;
        gl->glGetProgramiv(depthMeshProgram, GL_LINK_STATUS, &linked);
        if (linked != GL_TRUE)
        {
            GLint logLength = 0;
            gl->glGetProgramiv(depthMeshProgram, GL_INFO_LOG_LENGTH, &logLength);
            std::string log(static_cast<size_t>(std::max(1, logLength)), '\0');
            gl->glGetProgramInfoLog(depthMeshProgram, logLength, nullptr, log.data());
            LogError("Depth-mesh shader program link failed: " + log);
            gl->glDeleteProgram(depthMeshProgram);
            depthMeshProgram = 0;
            return false;
        }

        depthMeshColorSamplerLocation = gl->glGetUniformLocation(depthMeshProgram, "uColorTexture");
        depthMeshDepthSamplerLocation = gl->glGetUniformLocation(depthMeshProgram, "uDepthTexture");
        depthMeshTextureScaleLocation = gl->glGetUniformLocation(depthMeshProgram, "uTextureScale");
        depthMeshTextureOffsetLocation = gl->glGetUniformLocation(depthMeshProgram, "uTextureOffset");
        depthMeshViewProjectionLocation = gl->glGetUniformLocation(depthMeshProgram, "uViewProjection");
        depthMeshScreenSizeLocation = gl->glGetUniformLocation(depthMeshProgram, "uScreenSize");
        depthMeshScreenDistanceLocation = gl->glGetUniformLocation(depthMeshProgram, "uScreenDistance");
        depthMeshDepthScaleLocation = gl->glGetUniformLocation(depthMeshProgram, "uDepthScale");
        depthMeshConvergenceLocation = gl->glGetUniformLocation(depthMeshProgram, "uConvergence");
        depthMeshGridSizeLocation = gl->glGetUniformLocation(depthMeshProgram, "uGridSize");
        depthMeshEdgeThresholdLocation = gl->glGetUniformLocation(depthMeshProgram, "uEdgeThreshold");
        depthMeshFarFlatThresholdLocation = gl->glGetUniformLocation(depthMeshProgram, "uFarFlatThreshold");
        depthMeshFeatherThresholdLocation = gl->glGetUniformLocation(depthMeshProgram, "uFeatherThreshold");
        depthMeshMinimumAlphaLocation = gl->glGetUniformLocation(depthMeshProgram, "uMinimumAlpha");
        depthMeshBorderColorLocation = gl->glGetUniformLocation(depthMeshProgram, "uBorderColor");
        depthMeshBorderEnabledLocation = gl->glGetUniformLocation(depthMeshProgram, "uBorderEnabled");

        gl->glGenVertexArrays(1, &depthMeshVertexArray);
        gl->glGenRenderbuffers(1, &depthMeshDepthRenderbuffer);
        if (depthMeshVertexArray == 0 || depthMeshDepthRenderbuffer == 0 ||
            sourceFramebuffer == 0 || sourceColorTexture == 0 || sourceDepthTexture == 0)
        {
            LogError("Failed to allocate depth-mesh stereo resources.");
            return false;
        }

        gl->glBindRenderbuffer(GL_RENDERBUFFER, depthMeshDepthRenderbuffer);
        gl->glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24,
                                  static_cast<GLsizei>(swapchainWidth),
                                  static_cast<GLsizei>(swapchainHeight));
        gl->glBindRenderbuffer(GL_RENDERBUFFER, 0);

        LogInfo("Depth-mesh stereo renderer created (320x240 bilateral grid, flat backfill, edge feathering and disocclusion masking).");
        return true;
    }

    bool CreateStereoResources()
    {
        if (IsDepthMeshStereo() || IsNativeStereoProjection())
        {
            return CreateDepthMeshResources();
        }
        if (IsPerEyeTargetValidation())
        {
            return CreateProjectionScreenResources();
        }
        if (!IsDepthStereo() && !IsDepthPreview())
        {
            return true;
        }

        static constexpr const char* vertexShaderSource = R"GLSL(
#version 330 core
out vec2 vTexCoord;

void main()
{
    const vec2 positions[3] = vec2[3](
        vec2(-1.0, -1.0),
        vec2( 3.0, -1.0),
        vec2(-1.0,  3.0)
    );
    const vec2 texCoords[3] = vec2[3](
        vec2(0.0, 0.0),
        vec2(2.0, 0.0),
        vec2(0.0, 2.0)
    );

    gl_Position = vec4(positions[gl_VertexID], 0.0, 1.0);
    vTexCoord = texCoords[gl_VertexID];
}
)GLSL";

        static constexpr const char* fragmentShaderSource = R"GLSL(
#version 330 core
in vec2 vTexCoord;
out vec4 fragColor;

uniform sampler2D uColorTexture;
uniform sampler2D uDepthTexture;
uniform float uEyeSign;
uniform float uStereoStrength;
uniform float uConvergence;
uniform int uDepthPreview;

void main()
{
    vec2 uv = clamp(vTexCoord, vec2(0.0), vec2(1.0));
    float rawDepth = clamp(texture(uDepthTexture, uv).r, 0.0, 1.0);
    float rawProximity = max(1.0 - rawDepth, 0.0);

    // Perspective depth is heavily compressed near 1.0, so displaying or
    // using 1-depth directly produces an almost-black silhouette. A
    // logarithmic tone map expands the useful orders of magnitude without
    // needing game-specific near/far plane values.
    float proximity = log2(1.0 + rawProximity * 16384.0) / log2(16385.0);
    proximity = clamp(proximity, 0.0, 1.0);

    if (uDepthPreview != 0)
    {
        // Lift the mid-tones slightly so depth layers are easy to inspect in
        // the headset while keeping untouched far/background pixels black.
        float preview = pow(proximity, 0.75);
        fragColor = vec4(vec3(preview), 1.0);
        return;
    }

    // This is inverse screen-space reprojection. Nearby geometry receives
    // larger disparity than distant geometry. Negative strength is useful
    // for runtimes/games whose depth convention appears inverted.
    float parallax = (proximity - uConvergence) *
                           uStereoStrength * uEyeSign;
    vec2 sampleUv = vec2(clamp(uv.x - parallax, 0.0, 1.0), uv.y);
    fragColor = texture(uColorTexture, sampleUv);
}
)GLSL";

        const GLuint vertexShader = CompileShader(GL_VERTEX_SHADER,
                                                   vertexShaderSource,
                                                   "depth-stereo vertex");
        if (vertexShader == 0)
        {
            return false;
        }

        const GLuint fragmentShader = CompileShader(GL_FRAGMENT_SHADER,
                                                     fragmentShaderSource,
                                                     "depth-stereo fragment");
        if (fragmentShader == 0)
        {
            gl->glDeleteShader(vertexShader);
            return false;
        }

        stereoProgram = gl->glCreateProgram();
        gl->glAttachShader(stereoProgram, vertexShader);
        gl->glAttachShader(stereoProgram, fragmentShader);
        gl->glLinkProgram(stereoProgram);
        gl->glDeleteShader(vertexShader);
        gl->glDeleteShader(fragmentShader);

        GLint linked = GL_FALSE;
        gl->glGetProgramiv(stereoProgram, GL_LINK_STATUS, &linked);
        if (linked != GL_TRUE)
        {
            GLint logLength = 0;
            gl->glGetProgramiv(stereoProgram, GL_INFO_LOG_LENGTH, &logLength);
            std::string log(static_cast<size_t>(std::max(1, logLength)), '\0');
            gl->glGetProgramInfoLog(stereoProgram, logLength, nullptr, log.data());
            LogError("Depth-stereo shader program link failed: " + log);
            gl->glDeleteProgram(stereoProgram);
            stereoProgram = 0;
            return false;
        }

        stereoColorSamplerLocation = gl->glGetUniformLocation(stereoProgram, "uColorTexture");
        stereoDepthSamplerLocation = gl->glGetUniformLocation(stereoProgram, "uDepthTexture");
        stereoEyeSignLocation = gl->glGetUniformLocation(stereoProgram, "uEyeSign");
        stereoStrengthLocation = gl->glGetUniformLocation(stereoProgram, "uStereoStrength");
        stereoConvergenceLocation = gl->glGetUniformLocation(stereoProgram, "uConvergence");
        stereoDepthPreviewLocation = gl->glGetUniformLocation(stereoProgram, "uDepthPreview");

        gl->glGenVertexArrays(1, &stereoVertexArray);
        if (stereoVertexArray == 0)
        {
            LogError("Failed to create the depth-stereo full-screen vertex array.");
            return false;
        }

        gl->glGenFramebuffers(1, &sourceFramebuffer);
        gl->glGenTextures(1, &sourceColorTexture);
        gl->glGenTextures(1, &sourceDepthTexture);
        if (sourceFramebuffer == 0 || sourceColorTexture == 0 || sourceDepthTexture == 0)
        {
            LogError("Failed to allocate depth-stereo capture resources.");
            return false;
        }

        LogInfo("Depth-stereo shader and framebuffer resources created (logarithmic depth expansion enabled).");
        return true;
    }

    bool EnsureSourceFramebuffer(uint32_t width, uint32_t height)
    {
        if (width == sourceWidth && height == sourceHeight &&
            sourceWidth != 0 && sourceHeight != 0)
        {
            return true;
        }

        sourceWidth = width;
        sourceHeight = height;

        GLint previousTexture = 0;
        GLint previousDrawFramebuffer = 0;
        gl->glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);
        gl->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previousDrawFramebuffer);

        gl->glBindTexture(GL_TEXTURE_2D, sourceColorTexture);
        gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        gl->glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8,
                         static_cast<GLsizei>(width), static_cast<GLsizei>(height),
                         0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

        gl->glBindTexture(GL_TEXTURE_2D, sourceDepthTexture);
        gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        gl->glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24,
                         static_cast<GLsizei>(width), static_cast<GLsizei>(height),
                         0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);

        gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER, sourceFramebuffer);
        gl->glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                                   GL_TEXTURE_2D, sourceColorTexture, 0);
        gl->glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                                   GL_TEXTURE_2D, sourceDepthTexture, 0);

        const GLenum status = gl->glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER);
        gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER, previousDrawFramebuffer);
        gl->glBindTexture(GL_TEXTURE_2D, previousTexture);

        if (status != GL_FRAMEBUFFER_COMPLETE)
        {
            LogError("OpenXR source capture framebuffer is incomplete (status " +
                     std::to_string(static_cast<unsigned int>(status)) + ").");
            sourceWidth = 0;
            sourceHeight = 0;
            return false;
        }

        LogInfo("OpenXR source capture resized to " + std::to_string(width) + "x" +
                std::to_string(height) + ".");
        return true;
    }

    bool EnsureNativeEyeCaptureResources()
    {
        if (!IsNativeStereoProjection())
            return true;

        if (!ResolveNativeRasterApi())
        {
            if (!nativeRasterApiUnavailableLogged)
            {
                nativeRasterApiUnavailableLogged = true;
                LogError("0.11A.1 GLideN64 stable raster-eye API is unavailable. Rebuild the 0.11A.1 GLideN64 plugin before testing.");
            }
            return false;
        }

        std::array<GLuint, 2> framebuffers{0, 0};
        std::array<GLuint, 2> colorTextures{0, 0};
        std::array<GLuint, 2> depthTextures{0, 0};
        std::array<std::uint32_t, 2> widths{0, 0};
        std::array<std::uint32_t, 2> heights{0, 0};
        std::array<std::uint64_t, 2> serials{0, 0};

        for (std::uint32_t eye = 0; eye < 2; ++eye)
        {
            if (nativeGetRasterEyeFrameFn(
                    eye, &framebuffers[eye], &colorTextures[eye],
                    &depthTextures[eye], &widths[eye], &heights[eye],
                    &serials[eye]) == 0)
            {
                return false;
            }
        }

        if (framebuffers[0] == 0 || framebuffers[1] == 0 ||
            colorTextures[0] == 0 || colorTextures[1] == 0 ||
            depthTextures[0] == 0 || depthTextures[1] == 0 ||
            widths[0] == 0 || heights[0] == 0 ||
            widths[0] != widths[1] || heights[0] != heights[1] ||
            serials[0] == 0 || serials[0] != serials[1])
        {
            LogError("0.11A.1 GLideN64 raster-eye API returned incomplete eyes or a mismatched frame serial; OpenXR will keep the last stable published pair.");
            return false;
        }

        nativeEyeFramebuffers = framebuffers;
        nativeEyeColorTextures = colorTextures;
        nativeEyeDepthTextures = depthTextures;
        nativeEyeSourceWidth = widths[0];
        nativeEyeSourceHeight = heights[0];
        nativeEyeFrameSerial = serials[0];
        nativeEyeResourcesExternal = true;
        nativeEyeCaptureReady = true;

        static bool dimensionsLogged = false;
        if (!dimensionsLogged)
        {
            dimensionsLogged = true;
            LogInfo(
                "0.11A.1 stable published raster source ready: LEFT " +
                std::to_string(nativeEyeSourceWidth) + "x" +
                std::to_string(nativeEyeSourceHeight) +
                " color+depth, RIGHT " +
                std::to_string(nativeEyeSourceWidth) + "x" +
                std::to_string(nativeEyeSourceHeight) +
                ". These are plugin-owned sidecar targets, not window captures.");
        }
        return true;
    }

    void ValidateCapturedDepth()
    {
        if ((!IsDepthMeshStereo() && !IsNativeStereoProjection()) ||
            depthValidationFinished || sourceWidth == 0 || sourceHeight == 0)
        {
            return;
        }

        ++depthValidationFrames;
        if (depthValidationFrames < 60 || (depthValidationFrames % 60) != 0)
        {
            return;
        }

        GLint previousReadFramebuffer = 0;
        gl->glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &previousReadFramebuffer);
        const bool nativeSource = IsNativeStereoProjection();
        const GLuint validationFramebuffer =
            nativeSource ? nativeEyeFramebuffers[0] : sourceFramebuffer;
        const uint32_t validationWidth =
            nativeSource ? nativeEyeSourceWidth : sourceWidth;
        const uint32_t validationHeight =
            nativeSource ? nativeEyeSourceHeight : sourceHeight;

        if (validationFramebuffer == 0 ||
            validationWidth == 0 || validationHeight == 0)
        {
            return;
        }

        gl->glBindFramebuffer(GL_READ_FRAMEBUFFER, validationFramebuffer);

        constexpr std::array<float, 3> positions{0.25f, 0.50f, 0.75f};
        float minimumDepth = 1.0f;
        float maximumDepth = 0.0f;
        for (float y : positions)
        {
            for (float x : positions)
            {
                const GLint sampleX = static_cast<GLint>(
                    x * static_cast<float>(validationWidth - 1));
                const GLint sampleY = static_cast<GLint>(
                    y * static_cast<float>(validationHeight - 1));
                float depth = 1.0f;
                gl->glReadPixels(sampleX, sampleY, 1, 1,
                                 GL_DEPTH_COMPONENT, GL_FLOAT, &depth);
                minimumDepth = std::min(minimumDepth, depth);
                maximumDepth = std::max(maximumDepth, depth);
            }
        }

        gl->glBindFramebuffer(GL_READ_FRAMEBUFFER, previousReadFramebuffer);

        const float depthRange = maximumDepth - minimumDepth;
        if (depthRange > 0.00001f)
        {
            depthValidationFinished = true;
            LogInfo("Captured GLideN64 depth buffer validated (sample range " +
                    std::to_string(depthRange) + ").");
        }
        else if (depthValidationFrames >= 180 && !depthWarningLogged)
        {
            depthWarningLogged = true;
            LogWarning("Captured depth appears flat. Enable GLideN64 Frame buffer > "
                       "Copy depth to main depth buffer, then restart the ROM.");
        }
    }

    bool CaptureSourceFramebuffer(float& aspect)
    {
        GLint viewport[4] = {0, 0, 640, 480};
        GLint previousReadFramebuffer = 0;
        GLint previousDrawFramebuffer = 0;
        GLint previousScissorBox[4] = {0, 0, 0, 0};
        gl->glGetIntegerv(GL_VIEWPORT, viewport);
        gl->glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &previousReadFramebuffer);
        gl->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previousDrawFramebuffer);
        gl->glGetIntegerv(GL_SCISSOR_BOX, previousScissorBox);
        const GLboolean scissorEnabled = gl->glIsEnabled(GL_SCISSOR_TEST);

        const uint32_t width = static_cast<uint32_t>(std::max(1, viewport[2]));
        const uint32_t height = static_cast<uint32_t>(std::max(1, viewport[3]));

        if (IsNativeStereoProjection())
        {
            // 0.11A: do not inspect, crop, blit or resize the desktop/window
            // framebuffer. The GLideN64 draw path already owns independent
            // per-eye color+depth FBOs. Resolve those handles directly.
            if (!EnsureNativeEyeCaptureResources())
                return false;

            sourceWidth = nativeEyeSourceWidth;
            sourceHeight = nativeEyeSourceHeight;
            aspect = static_cast<float>(nativeEyeSourceWidth) /
                     static_cast<float>(nativeEyeSourceHeight);
            ValidateCapturedDepth();
            return true;
        }

        aspect = static_cast<float>(width) / static_cast<float>(height);

        if (!EnsureSourceFramebuffer(width, height))
        {
            return false;
        }

        gl->glBindFramebuffer(GL_READ_FRAMEBUFFER, glContext->defaultFramebufferObject());
        gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER, sourceFramebuffer);
        gl->glDisable(GL_SCISSOR_TEST);
        gl->glBlitFramebuffer(viewport[0], viewport[1], viewport[0] + viewport[2],
                              viewport[1] + viewport[3],
                              0, 0, static_cast<GLint>(width), static_cast<GLint>(height),
                              GL_COLOR_BUFFER_BIT, GL_LINEAR);
        gl->glBlitFramebuffer(viewport[0], viewport[1], viewport[0] + viewport[2],
                              viewport[1] + viewport[3],
                              0, 0, static_cast<GLint>(width), static_cast<GLint>(height),
                              GL_DEPTH_BUFFER_BIT, GL_NEAREST);

        gl->glScissor(previousScissorBox[0], previousScissorBox[1],
                      previousScissorBox[2], previousScissorBox[3]);
        if (scissorEnabled)
            gl->glEnable(GL_SCISSOR_TEST);
        else
            gl->glDisable(GL_SCISSOR_TEST);

        gl->glBindFramebuffer(GL_READ_FRAMEBUFFER, previousReadFramebuffer);
        gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER, previousDrawFramebuffer);
        ValidateCapturedDepth();
        return true;
    }

    bool RenderDepthEye(uint32_t eye, uint32_t imageIndex)
    {
        GLint previousDrawFramebuffer = 0;
        GLint previousProgram = 0;
        GLint previousVertexArray = 0;
        GLint previousActiveTexture = 0;
        GLint previousTexture0 = 0;
        GLint previousTexture1 = 0;
        GLint previousViewport[4] = {0, 0, 0, 0};
        gl->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previousDrawFramebuffer);
        gl->glGetIntegerv(GL_CURRENT_PROGRAM, &previousProgram);
        gl->glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &previousVertexArray);
        gl->glGetIntegerv(GL_ACTIVE_TEXTURE, &previousActiveTexture);
        gl->glGetIntegerv(GL_VIEWPORT, previousViewport);
        gl->glActiveTexture(GL_TEXTURE0);
        gl->glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture0);
        gl->glActiveTexture(GL_TEXTURE1);
        gl->glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture1);
        gl->glActiveTexture(previousActiveTexture);

        gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER, copyFramebuffer);
        gl->glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                                   GL_TEXTURE_2D,
                                   swapchainImages[eye][imageIndex].image, 0);
        if (gl->glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        {
            LogError("OpenXR depth-stereo framebuffer is incomplete for eye " +
                     std::to_string(eye) + ".");
            gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER, previousDrawFramebuffer);
            return false;
        }

        const GLboolean blendEnabled = gl->glIsEnabled(GL_BLEND);
        const GLboolean depthEnabled = gl->glIsEnabled(GL_DEPTH_TEST);
        const GLboolean cullEnabled = gl->glIsEnabled(GL_CULL_FACE);
        const GLboolean scissorEnabled = gl->glIsEnabled(GL_SCISSOR_TEST);

        gl->glDisable(GL_BLEND);
        gl->glDisable(GL_DEPTH_TEST);
        gl->glDisable(GL_CULL_FACE);
        gl->glDisable(GL_SCISSOR_TEST);
        gl->glViewport(0, 0, static_cast<GLsizei>(swapchainWidth),
                       static_cast<GLsizei>(swapchainHeight));
        gl->glUseProgram(stereoProgram);
        gl->glBindVertexArray(stereoVertexArray);

        gl->glActiveTexture(GL_TEXTURE0);
        gl->glBindTexture(GL_TEXTURE_2D, sourceColorTexture);
        gl->glUniform1i(stereoColorSamplerLocation, 0);
        gl->glActiveTexture(GL_TEXTURE1);
        gl->glBindTexture(GL_TEXTURE_2D, sourceDepthTexture);
        gl->glUniform1i(stereoDepthSamplerLocation, 1);

        gl->glUniform1f(stereoEyeSignLocation, eye == 0 ? -1.0f : 1.0f);
        gl->glUniform1f(stereoStrengthLocation, stereoStrengthPercent / 100.0f);
        gl->glUniform1f(stereoConvergenceLocation, stereoConvergence);
        gl->glUniform1i(stereoDepthPreviewLocation, IsDepthPreview() ? 1 : 0);
        gl->glDrawArrays(GL_TRIANGLES, 0, 3);
        gl->glFlush();

        gl->glBindVertexArray(previousVertexArray);
        gl->glUseProgram(previousProgram);
        gl->glActiveTexture(GL_TEXTURE0);
        gl->glBindTexture(GL_TEXTURE_2D, previousTexture0);
        gl->glActiveTexture(GL_TEXTURE1);
        gl->glBindTexture(GL_TEXTURE_2D, previousTexture1);
        gl->glActiveTexture(previousActiveTexture);
        gl->glViewport(previousViewport[0], previousViewport[1],
                       previousViewport[2], previousViewport[3]);
        if (blendEnabled) gl->glEnable(GL_BLEND); else gl->glDisable(GL_BLEND);
        if (depthEnabled) gl->glEnable(GL_DEPTH_TEST); else gl->glDisable(GL_DEPTH_TEST);
        if (cullEnabled) gl->glEnable(GL_CULL_FACE); else gl->glDisable(GL_CULL_FACE);
        if (scissorEnabled) gl->glEnable(GL_SCISSOR_TEST); else gl->glDisable(GL_SCISSOR_TEST);
        gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER, previousDrawFramebuffer);
        return true;
    }

    bool RenderProjectionScreenEye(uint32_t eye, uint32_t imageIndex,
                                   const XrView& view, float aspect)
    {
        GLint previousDrawFramebuffer = 0;
        GLint previousProgram = 0;
        GLint previousVertexArray = 0;
        GLint previousActiveTexture = 0;
        GLint previousTexture = 0;
        GLint previousViewport[4] = {0, 0, 0, 0};
        GLfloat previousClearColor[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        gl->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previousDrawFramebuffer);
        gl->glGetIntegerv(GL_CURRENT_PROGRAM, &previousProgram);
        gl->glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &previousVertexArray);
        gl->glGetIntegerv(GL_ACTIVE_TEXTURE, &previousActiveTexture);
        gl->glGetIntegerv(GL_VIEWPORT, previousViewport);
        gl->glGetFloatv(GL_COLOR_CLEAR_VALUE, previousClearColor);
        gl->glActiveTexture(GL_TEXTURE0);
        gl->glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);
        gl->glActiveTexture(previousActiveTexture);

        gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER, copyFramebuffer);
        gl->glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                                   GL_TEXTURE_2D,
                                   swapchainImages[eye][imageIndex].image, 0);
        if (gl->glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER) !=
            GL_FRAMEBUFFER_COMPLETE)
        {
            LogError("OpenXR projection-screen framebuffer is incomplete for eye " +
                     std::to_string(eye) + ".");
            gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER, previousDrawFramebuffer);
            return false;
        }

        const GLboolean blendEnabled = gl->glIsEnabled(GL_BLEND);
        const GLboolean depthEnabled = gl->glIsEnabled(GL_DEPTH_TEST);
        const GLboolean cullEnabled = gl->glIsEnabled(GL_CULL_FACE);
        const GLboolean scissorEnabled = gl->glIsEnabled(GL_SCISSOR_TEST);
        const GLboolean framebufferSrgbEnabled = gl->glIsEnabled(GL_FRAMEBUFFER_SRGB);

        gl->glDisable(GL_BLEND);
        gl->glDisable(GL_DEPTH_TEST);
        gl->glDisable(GL_CULL_FACE);
        gl->glDisable(GL_SCISSOR_TEST);
        gl->glDisable(GL_FRAMEBUFFER_SRGB);
        gl->glViewport(0, 0, static_cast<GLsizei>(swapchainWidth),
                       static_cast<GLsizei>(swapchainHeight));
        gl->glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        gl->glClear(GL_COLOR_BUFFER_BIT);

        const Matrix4 projection = ProjectionFromFov(view.fov, 0.05f, 100.0f);
        const Matrix4 viewMatrix = ViewFromPose(view.pose);
        const Matrix4 viewProjection = MultiplyMatrix(projection, viewMatrix);

        gl->glUseProgram(projectionScreenProgram);
        gl->glBindVertexArray(projectionScreenVertexArray);
        gl->glActiveTexture(GL_TEXTURE0);
        gl->glBindTexture(GL_TEXTURE_2D, sourceColorTexture);
        gl->glUniform1i(projectionScreenSamplerLocation, 0);
        gl->glUniform2f(projectionScreenTextureScaleLocation, 1.0f, 1.0f);
        gl->glUniform2f(projectionScreenTextureOffsetLocation, 0.0f, 0.0f);
        gl->glUniformMatrix4fv(projectionScreenViewProjectionLocation, 1, GL_FALSE,
                              viewProjection.data());
        gl->glUniform2f(projectionScreenSizeLocation, screenWidth,
                        screenWidth / std::max(aspect, 0.01f));
        gl->glUniform1f(projectionScreenDistanceLocation, screenDistance);
        gl->glUniform1i(projectionScreenBorderEnabledLocation, 1);
        if (eye == 0)
        {
            gl->glUniform4f(projectionScreenBorderColorLocation,
                            1.0f, 0.0f, 0.0f, 1.0f);
        }
        else
        {
            gl->glUniform4f(projectionScreenBorderColorLocation,
                            0.0f, 0.25f, 1.0f, 1.0f);
        }
        gl->glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        gl->glFlush();

        gl->glBindVertexArray(previousVertexArray);
        gl->glUseProgram(previousProgram);
        gl->glActiveTexture(GL_TEXTURE0);
        gl->glBindTexture(GL_TEXTURE_2D, previousTexture);
        gl->glActiveTexture(previousActiveTexture);
        gl->glViewport(previousViewport[0], previousViewport[1],
                       previousViewport[2], previousViewport[3]);
        gl->glClearColor(previousClearColor[0], previousClearColor[1],
                         previousClearColor[2], previousClearColor[3]);
        if (blendEnabled) gl->glEnable(GL_BLEND); else gl->glDisable(GL_BLEND);
        if (depthEnabled) gl->glEnable(GL_DEPTH_TEST); else gl->glDisable(GL_DEPTH_TEST);
        if (cullEnabled) gl->glEnable(GL_CULL_FACE); else gl->glDisable(GL_CULL_FACE);
        if (scissorEnabled) gl->glEnable(GL_SCISSOR_TEST); else gl->glDisable(GL_SCISSOR_TEST);
        if (framebufferSrgbEnabled) gl->glEnable(GL_FRAMEBUFFER_SRGB);
        gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER, previousDrawFramebuffer);
        return true;
    }

    bool RenderDepthMeshEye(uint32_t eye, uint32_t imageIndex,
                            const XrView& view, float aspect)
    {
        GLint previousDrawFramebuffer = 0;
        GLint previousProgram = 0;
        GLint previousVertexArray = 0;
        GLint previousActiveTexture = 0;
        GLint previousTexture0 = 0;
        GLint previousTexture1 = 0;
        GLint previousRenderbuffer = 0;
        GLint previousViewport[4] = {0, 0, 0, 0};
        GLint previousDepthFunction = GL_LESS;
        GLint previousBlendSrcRgb = GL_ONE;
        GLint previousBlendDstRgb = GL_ZERO;
        GLint previousBlendSrcAlpha = GL_ONE;
        GLint previousBlendDstAlpha = GL_ZERO;
        GLint previousBlendEquationRgb = GL_FUNC_ADD;
        GLint previousBlendEquationAlpha = GL_FUNC_ADD;
        GLfloat previousClearColor[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        GLboolean previousDepthMask = GL_TRUE;
        gl->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previousDrawFramebuffer);
        gl->glGetIntegerv(GL_CURRENT_PROGRAM, &previousProgram);
        gl->glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &previousVertexArray);
        gl->glGetIntegerv(GL_ACTIVE_TEXTURE, &previousActiveTexture);
        gl->glGetIntegerv(GL_RENDERBUFFER_BINDING, &previousRenderbuffer);
        gl->glGetIntegerv(GL_VIEWPORT, previousViewport);
        gl->glGetIntegerv(GL_DEPTH_FUNC, &previousDepthFunction);
        gl->glGetIntegerv(GL_BLEND_SRC_RGB, &previousBlendSrcRgb);
        gl->glGetIntegerv(GL_BLEND_DST_RGB, &previousBlendDstRgb);
        gl->glGetIntegerv(GL_BLEND_SRC_ALPHA, &previousBlendSrcAlpha);
        gl->glGetIntegerv(GL_BLEND_DST_ALPHA, &previousBlendDstAlpha);
        gl->glGetIntegerv(GL_BLEND_EQUATION_RGB, &previousBlendEquationRgb);
        gl->glGetIntegerv(GL_BLEND_EQUATION_ALPHA, &previousBlendEquationAlpha);
        gl->glGetFloatv(GL_COLOR_CLEAR_VALUE, previousClearColor);
        gl->glGetBooleanv(GL_DEPTH_WRITEMASK, &previousDepthMask);
        gl->glActiveTexture(GL_TEXTURE0);
        gl->glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture0);
        gl->glActiveTexture(GL_TEXTURE1);
        gl->glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture1);
        gl->glActiveTexture(previousActiveTexture);

        gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER, copyFramebuffer);
        gl->glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                                   GL_TEXTURE_2D,
                                   swapchainImages[eye][imageIndex].image, 0);
        gl->glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                                      GL_RENDERBUFFER, depthMeshDepthRenderbuffer);
        if (gl->glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        {
            LogError("OpenXR depth-mesh framebuffer is incomplete for eye " +
                     std::to_string(eye) + ".");
            gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER, previousDrawFramebuffer);
            return false;
        }

        const GLboolean blendEnabled = gl->glIsEnabled(GL_BLEND);
        const GLboolean depthEnabled = gl->glIsEnabled(GL_DEPTH_TEST);
        const GLboolean cullEnabled = gl->glIsEnabled(GL_CULL_FACE);
        const GLboolean scissorEnabled = gl->glIsEnabled(GL_SCISSOR_TEST);
        const GLboolean framebufferSrgbEnabled = gl->glIsEnabled(GL_FRAMEBUFFER_SRGB);

        gl->glDisable(GL_BLEND);
        gl->glEnable(GL_DEPTH_TEST);
        gl->glDepthMask(GL_TRUE);
        gl->glDepthFunc(GL_LEQUAL);
        gl->glDisable(GL_CULL_FACE);
        gl->glDisable(GL_SCISSOR_TEST);
        gl->glDisable(GL_FRAMEBUFFER_SRGB);
        gl->glViewport(0, 0, static_cast<GLsizei>(swapchainWidth),
                       static_cast<GLsizei>(swapchainHeight));
        gl->glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        gl->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const Matrix4 projection = ProjectionFromFov(view.fov, 0.05f, 100.0f);
        const Matrix4 viewMatrix = ViewFromPose(view.pose);
        const Matrix4 viewProjection = MultiplyMatrix(projection, viewMatrix);
        const bool nativeDualEyeSource = IsNativeStereoProjection();

        // 0.10D.1: the native bridge already starts from two eye-specific
        // GLideN64 images. Applying the full legacy depth-mesh displacement on
        // top of that effectively exaggerates stereo twice and amplifies
        // silhouette/disocclusion artifacts. Keep the stable value for normal
        // Depth Mesh Stereo, but use a conservative displacement for the
        // dual-eye bridge.
        const float depthScale =
            stereoStrengthPercent * (nativeDualEyeSource ? 0.30f : 0.5f);

        const float meshHeight = screenWidth / std::max(aspect, 0.01f);
        const GLuint eyeColorTexture =
            nativeDualEyeSource ? nativeEyeColorTextures[eye] : sourceColorTexture;
        const GLuint eyeDepthTexture =
            nativeDualEyeSource ? nativeEyeDepthTextures[eye] : sourceDepthTexture;

        // 0.11A: native eyes are plugin-owned independent 4:3 raster textures. There is
        // no SBS half-domain in the OpenXR renderer anymore.
        const float textureScaleX = 1.0f;
        const float textureOffsetX = 0.0f;

        // First render the unwarped frame slightly behind every possible mesh
        // vertex. Rejected triangles and newly revealed areas now expose a
        // plausible background instead of pure black.
        gl->glUseProgram(projectionScreenProgram);
        gl->glBindVertexArray(projectionScreenVertexArray);
        gl->glActiveTexture(GL_TEXTURE0);
        gl->glBindTexture(GL_TEXTURE_2D, eyeColorTexture);
        gl->glUniform1i(projectionScreenSamplerLocation, 0);
        gl->glUniform2f(projectionScreenTextureScaleLocation,
                        textureScaleX, 1.0f);
        gl->glUniform2f(projectionScreenTextureOffsetLocation,
                        textureOffsetX, 0.0f);
        gl->glUniformMatrix4fv(projectionScreenViewProjectionLocation, 1, GL_FALSE,
                              viewProjection.data());
        gl->glUniform2f(projectionScreenSizeLocation, screenWidth, meshHeight);
        gl->glUniform1f(projectionScreenDistanceLocation,
                        screenDistance + std::abs(depthScale) + 0.08f);
        gl->glUniform4f(projectionScreenBorderColorLocation,
                        0.0f, 0.0f, 0.0f, 1.0f);
        gl->glUniform1i(projectionScreenBorderEnabledLocation, 0);
        gl->glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

        // Render the depth-reconstructed foreground over the backfill. The
        // alpha feather only affects hard depth transitions.
        gl->glEnable(GL_BLEND);
        gl->glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA,
                                GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        gl->glBlendEquationSeparate(GL_FUNC_ADD, GL_FUNC_ADD);
        gl->glUseProgram(depthMeshProgram);
        gl->glBindVertexArray(depthMeshVertexArray);
        gl->glActiveTexture(GL_TEXTURE0);
        gl->glBindTexture(GL_TEXTURE_2D, eyeColorTexture);
        gl->glUniform1i(depthMeshColorSamplerLocation, 0);
        gl->glActiveTexture(GL_TEXTURE1);
        gl->glBindTexture(GL_TEXTURE_2D, eyeDepthTexture);
        gl->glUniform1i(depthMeshDepthSamplerLocation, 1);
        gl->glUniform2f(depthMeshTextureScaleLocation,
                        textureScaleX, 1.0f);
        gl->glUniform2f(depthMeshTextureOffsetLocation,
                        textureOffsetX, 0.0f);
        gl->glUniformMatrix4fv(depthMeshViewProjectionLocation, 1, GL_FALSE,
                              viewProjection.data());
        gl->glUniform2f(depthMeshScreenSizeLocation, screenWidth, meshHeight);
        gl->glUniform1f(depthMeshScreenDistanceLocation, screenDistance);
        gl->glUniform1f(depthMeshDepthScaleLocation, depthScale);
        gl->glUniform1f(depthMeshConvergenceLocation, stereoConvergence);
        gl->glUniform2i(depthMeshGridSizeLocation, 320, 240);

        // 0.10D.1 conservative native bridge:
        // - lower edge threshold: do not stretch triangles across silhouettes
        // - higher far-flat threshold: leave noisy far pixels on backfill
        // - lower feather threshold: fade discontinuities sooner
        // - tiny alpha floor: avoid visible ghost copies at rejected edges
        const float edgeThreshold = nativeDualEyeSource ? 0.085f : 0.13f;
        const float farFlatThreshold = nativeDualEyeSource ? 0.020f : 0.012f;
        const float featherThreshold = nativeDualEyeSource ? 0.028f : 0.045f;
        const float minimumAlpha = nativeDualEyeSource ? 0.02f : 0.12f;
        gl->glUniform1f(depthMeshEdgeThresholdLocation, edgeThreshold);
        gl->glUniform1f(depthMeshFarFlatThresholdLocation, farFlatThreshold);
        gl->glUniform1f(depthMeshFeatherThresholdLocation, featherThreshold);
        gl->glUniform1f(depthMeshMinimumAlphaLocation, minimumAlpha);
        gl->glUniform4f(depthMeshBorderColorLocation,
                        eye == 0 ? 1.0f : 0.0f,
                        eye == 0 ? 0.0f : 0.25f,
                        eye == 0 ? 0.0f : 1.0f,
                        1.0f);
        gl->glUniform1i(depthMeshBorderEnabledLocation, 0);

        static bool nativeDualEyeDepthMeshLogged = false;
        if (nativeDualEyeSource && !nativeDualEyeDepthMeshLogged)
        {
            nativeDualEyeDepthMeshLogged = true;
            LogInfo(std::string(kNativeStereoProjectionMarker) +
                    " active: OpenXR consumes independent LEFT/RIGHT 1600x1200 "
                    "color+depth textures; packed SBS is no longer sampled by "
                    "the world-space depth-mesh renderer.");
        }

        constexpr GLsizei gridVertexCount = (320 - 1) * (240 - 1) * 6;
        gl->glDrawArrays(GL_TRIANGLES, 0, gridVertexCount);
        gl->glFlush();

        gl->glBindVertexArray(previousVertexArray);
        gl->glUseProgram(previousProgram);
        gl->glActiveTexture(GL_TEXTURE0);
        gl->glBindTexture(GL_TEXTURE_2D, previousTexture0);
        gl->glActiveTexture(GL_TEXTURE1);
        gl->glBindTexture(GL_TEXTURE_2D, previousTexture1);
        gl->glActiveTexture(previousActiveTexture);
        gl->glBindRenderbuffer(GL_RENDERBUFFER, previousRenderbuffer);
        gl->glViewport(previousViewport[0], previousViewport[1],
                       previousViewport[2], previousViewport[3]);
        gl->glClearColor(previousClearColor[0], previousClearColor[1],
                         previousClearColor[2], previousClearColor[3]);
        gl->glDepthMask(previousDepthMask);
        gl->glDepthFunc(previousDepthFunction);
        gl->glBlendFuncSeparate(previousBlendSrcRgb, previousBlendDstRgb,
                                previousBlendSrcAlpha, previousBlendDstAlpha);
        gl->glBlendEquationSeparate(previousBlendEquationRgb,
                                    previousBlendEquationAlpha);
        if (blendEnabled) gl->glEnable(GL_BLEND); else gl->glDisable(GL_BLEND);
        if (depthEnabled) gl->glEnable(GL_DEPTH_TEST); else gl->glDisable(GL_DEPTH_TEST);
        if (cullEnabled) gl->glEnable(GL_CULL_FACE); else gl->glDisable(GL_CULL_FACE);
        if (scissorEnabled) gl->glEnable(GL_SCISSOR_TEST); else gl->glDisable(GL_SCISSOR_TEST);
        if (framebufferSrgbEnabled) gl->glEnable(GL_FRAMEBUFFER_SRGB);
        gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER, previousDrawFramebuffer);
        return true;
    }

    bool CreateSwapchain()
    {
        uint32_t formatCount = 0;
        if (!Check(xrEnumerateSwapchainFormats(session, 0, &formatCount, nullptr),
                   "xrEnumerateSwapchainFormats"))
        {
            return false;
        }

        std::vector<int64_t> formats(formatCount);
        if (!Check(xrEnumerateSwapchainFormats(session, formatCount, &formatCount,
                                                formats.data()),
                   "xrEnumerateSwapchainFormats"))
        {
            return false;
        }

        int64_t selectedFormat = 0;
        if (std::find(formats.begin(), formats.end(), kPreferredSwapchainFormatSrgb) != formats.end())
        {
            selectedFormat = kPreferredSwapchainFormatSrgb;
        }
        else if (std::find(formats.begin(), formats.end(), kPreferredSwapchainFormatRgba) != formats.end())
        {
            selectedFormat = kPreferredSwapchainFormatRgba;
        }
        else if (!formats.empty())
        {
            selectedFormat = formats.front();
            LogWarning("Using the OpenXR runtime's first available OpenGL swapchain format.");
        }
        else
        {
            LogError("The OpenXR runtime returned no swapchain formats.");
            return false;
        }

        GLint viewport[4] = {0, 0, 640, 480};
        gl->glGetIntegerv(GL_VIEWPORT, viewport);
        const float aspect = viewport[3] > 0
            ? static_cast<float>(viewport[2]) / static_cast<float>(viewport[3])
            : 4.0f / 3.0f;
        hudSwapchainAspect = DirectRequested() ? 4.f/3.f : std::max(0.10f, aspect);

        XrSystemProperties properties{XR_TYPE_SYSTEM_PROPERTIES};
        if (!Check(xrGetSystemProperties(instance, systemId, &properties), "xrGetSystemProperties"))
        {
            return false;
        }

        activeSwapchainCount = UsesTwoEyeSwapchains() ? 2u : 1u;
        if (activeSwapchainCount > properties.graphicsProperties.maxLayerCount)
        {
            LogError("The OpenXR runtime supports only " +
                     std::to_string(properties.graphicsProperties.maxLayerCount) +
                     " composition layer(s), but the selected stereo mode needs two.");
            return false;
        }

        if (UsesProjectionLayer())
        {
            uint32_t viewConfigurationViewCount = 0;
            if (!Check(xrEnumerateViewConfigurationViews(
                           instance, systemId,
                           XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,
                           0, &viewConfigurationViewCount, nullptr),
                       "xrEnumerateViewConfigurationViews(PRIMARY_STEREO count)"))
            {
                return false;
            }
            if (viewConfigurationViewCount < activeSwapchainCount)
            {
                LogError("The OpenXR PRIMARY_STEREO configuration exposes fewer views than the selected projection mode requires.");
                return false;
            }

            std::vector<XrViewConfigurationView> configurationViews(
                viewConfigurationViewCount);
            for (auto& view : configurationViews)
                view.type = XR_TYPE_VIEW_CONFIGURATION_VIEW;

            if (!Check(xrEnumerateViewConfigurationViews(
                           instance, systemId,
                           XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,
                           viewConfigurationViewCount,
                           &viewConfigurationViewCount,
                           configurationViews.data()),
                       "xrEnumerateViewConfigurationViews(PRIMARY_STEREO views)"))
            {
                return false;
            }

            uint32_t recommendedWidth = 1U;
            uint32_t recommendedHeight = 1U;
            uint32_t maximumWidth = std::max(
                1U, properties.graphicsProperties.maxSwapchainImageWidth);
            uint32_t maximumHeight = std::max(
                1U, properties.graphicsProperties.maxSwapchainImageHeight);
            for (uint32_t eye = 0; eye < activeSwapchainCount; ++eye)
            {
                const XrViewConfigurationView& view = configurationViews[eye];
                recommendedWidth = std::max(
                    recommendedWidth, view.recommendedImageRectWidth);
                recommendedHeight = std::max(
                    recommendedHeight, view.recommendedImageRectHeight);
                maximumWidth = std::min(
                    maximumWidth, std::max(1U, view.maxImageRectWidth));
                maximumHeight = std::min(
                    maximumHeight, std::max(1U, view.maxImageRectHeight));
            }

            const char* halfEyeFlag = std::getenv("RMG_XR_DIAGNOSTIC_HALF_EYES");
            const bool diagnosticHalfEyes = halfEyeFlag && halfEyeFlag[0] == '1' && halfEyeFlag[1] == '\0';
            const int resolutionPercent = IsNativeStereoProjection()
                ? RMGVRSettings::ResolutionScalePercent(RMGVRSettings::ActiveProfile())
                : RMGVRSettings::DefaultResolutionScale;
            const float projectionEyeResolutionScale = diagnosticHalfEyes
                ? 0.5f : resolutionPercent / 100.0f;
            if (diagnosticHalfEyes)
                LogInfo("Diagnostic override: 50% world-eye resolution.");

            const uint32_t requestedWidth = std::max(
                1U, static_cast<uint32_t>(std::lround(
                    static_cast<float>(recommendedWidth) *
                    projectionEyeResolutionScale)));
            const uint32_t requestedHeight = std::max(
                1U, static_cast<uint32_t>(std::lround(
                    static_cast<float>(recommendedHeight) *
                    projectionEyeResolutionScale)));
            eyeImageWidth = std::min(requestedWidth, maximumWidth);
            swapchainHeight = std::min(requestedHeight, maximumHeight);

            if (eyeImageWidth == 0 || swapchainHeight == 0)
            {
                LogError("The OpenXR runtime returned an invalid PRIMARY_STEREO recommended image size.");
                return false;
            }

            LogInfo(std::string(kWorldEyeResolutionMarker) +
                    " active: runtime recommended " +
                    std::to_string(recommendedWidth) + "x" +
                    std::to_string(recommendedHeight) +
                    " per eye; using " +
                    std::to_string(eyeImageWidth) + "x" +
                    std::to_string(swapchainHeight) +
                    " (scale " +
                    std::to_string(projectionEyeResolutionScale) +
                    ", requested " + std::to_string(requestedWidth) + "x" +
                    std::to_string(requestedHeight) +
                    (eyeImageWidth != requestedWidth ||
                     swapchainHeight != requestedHeight
                        ? ", runtime-clamped" : ", unclamped") + ").");
        }
        else
        {
            // Preserve the existing quad-layer sizing for legacy/SBS/depth-test
            // modes. 0.9E intentionally changes projection/world eyes only.
            eyeImageWidth = std::max(1u, std::min(
                kPreferredEyeImageWidth,
                properties.graphicsProperties.maxSwapchainImageWidth));
            swapchainHeight = std::max(1u, static_cast<uint32_t>(
                std::lround(static_cast<float>(eyeImageWidth) / aspect)));

            if (swapchainHeight > properties.graphicsProperties.maxSwapchainImageHeight)
            {
                swapchainHeight = properties.graphicsProperties.maxSwapchainImageHeight;
                eyeImageWidth = std::max(1u, static_cast<uint32_t>(
                    std::lround(static_cast<float>(swapchainHeight) * aspect)));
            }
        }

        // Keep each eye in a separate swapchain. Some runtimes do not reliably
        // compose eye-selective quad layers that reference different subrects
        // of the same wide swapchain image.
        swapchainWidth = eyeImageWidth;

        directKeyEdgesSupported=NativeCameraRequested()&&activeSwapchainCount==2&&
            (selectedFormat==kPreferredSwapchainFormatSrgb||selectedFormat==kPreferredSwapchainFormatRgba);
        ::rmgxr::async_xr::Presenter::Binding binding(xrPresenter.context);
        if(!binding.Good()||(xrPresenter.Enabled()&&!directKeyEdgesSupported))return false;
        for (uint32_t eye = 0; eye < activeSwapchainCount; ++eye)
        {
            XrSwapchainCreateInfo swapchainInfo{XR_TYPE_SWAPCHAIN_CREATE_INFO};
            swapchainInfo.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT;
            swapchainInfo.format = selectedFormat;
            swapchainInfo.sampleCount = 1;
            swapchainInfo.width = swapchainWidth;
            swapchainInfo.height = swapchainHeight;
            swapchainInfo.faceCount = 1;
            swapchainInfo.arraySize = 1;
            swapchainInfo.mipCount = 1;

            XrResult result;
            if(directKeyEdgesSupported){
                swapchainInfo.usageFlags|=XR_SWAPCHAIN_USAGE_SAMPLED_BIT|XR_SWAPCHAIN_USAGE_TRANSFER_DST_BIT;
                result=xrCreateSwapchain(session,&swapchainInfo,&swapchains[eye]);
                if(XR_FAILED(result)&&!xrPresenter.Enabled()){
                    directKeyEdgesSupported=false;
                    swapchainInfo.usageFlags=XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT;
                    result=xrCreateSwapchain(session,&swapchainInfo,&swapchains[eye]);
                    LogWarning("MR key-edge pass unavailable with this runtime's swapchain usage.");
                }
            }else{
                result=xrCreateSwapchain(session,&swapchainInfo,&swapchains[eye]);
            }
            if (!Check(result,
                       eye == 0 ? "xrCreateSwapchain(left/mono)" :
                                  "xrCreateSwapchain(right)"))
            {
                return false;
            }

            uint32_t imageCount = 0;
            if (!Check(xrEnumerateSwapchainImages(swapchains[eye], 0, &imageCount, nullptr),
                       "xrEnumerateSwapchainImages"))
            {
                return false;
            }

            swapchainImages[eye].resize(imageCount);
            for (auto& image : swapchainImages[eye])
            {
                image.type = XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_KHR;
            }
            if (!Check(xrEnumerateSwapchainImages(
                           swapchains[eye], imageCount, &imageCount,
                           reinterpret_cast<XrSwapchainImageBaseHeader*>(
                               swapchainImages[eye].data())),
                       "xrEnumerateSwapchainImages"))
            {
                return false;
            }
        }

        resizeFormat=selectedFormat;resizeMaxLayers=properties.graphicsProperties.maxLayerCount;
        if (!CreateHudSwapchain(selectedFormat, properties.graphicsProperties))
        {
            return false;
        }
        if(xrPresenter.Enabled()){
            using Presenter=::rmgxr::async_xr::Presenter;
            for(unsigned eye=0;eye<2;++eye)
                xrPresenter.SetDestination(Presenter::World,eye,swapchains[eye],swapchainImages[eye],swapchainWidth,swapchainHeight);
            xrPresenter.SetDestination(Presenter::Hud,0,hudSwapchain,hudSwapchainImages,hudSwapchainWidth,hudSwapchainHeight);
            // Do not create a new runtime chain on the producer once the
            // session context has moved to the presentation thread.
            if(CreateResizeChain())
                xrPresenter.SetDestination(Presenter::Panel,0,resizeSwapchain,resizeImages,768,192);
            else resizePanelFailed=true;
        }
        if(!binding.Restore())return false;

        gl->glGenFramebuffers(1, &copyFramebuffer);
        if (copyFramebuffer == 0)
        {
            LogError("Failed to create the OpenGL framebuffer used for OpenXR copies.");
            return false;
        }

        std::string swapchainMessage = "OpenXR swapchain";
        if (IsNativeStereoProjection())
        {
            swapchainMessage += "s: two independent " +
                std::to_string(swapchainWidth) + "x" +
                std::to_string(swapchainHeight) +
                " native-geometry eye images submitted through OpenXR Projection "
                "(full per-eye FOV; GLideN64 SBS halves routed directly).";
        }
        else if (IsSBSTest())
        {
            swapchainMessage += "s: two independent " +
                std::to_string(swapchainWidth) + "x" +
                std::to_string(swapchainHeight) +
                " eye images (synthetic disparity " +
                std::to_string(sbsEyeShiftPercent) + "%, runtime max layers " +
                std::to_string(properties.graphicsProperties.maxLayerCount) + ").";
        }
        else if (IsDepthStereo())
        {
            swapchainMessage += "s: two independent " +
                std::to_string(swapchainWidth) + "x" +
                std::to_string(swapchainHeight) +
                " eye images (depth-derived strength " +
                std::to_string(stereoStrengthPercent) +
                "%, convergence " + std::to_string(stereoConvergence) + ").";
        }
        else if (IsDepthPreview())
        {
            swapchainMessage += "s: two independent " +
                std::to_string(swapchainWidth) + "x" +
                std::to_string(swapchainHeight) +
                " eye images (depth preview).";
        }
        else if (IsPerEyeTargetValidation())
        {
            swapchainMessage += "s: two independent " +
                std::to_string(swapchainWidth) + "x" +
                std::to_string(swapchainHeight) +
                " world-locked projection eye targets (per-eye FOV/pose; left red border, right blue border).";
        }
        else if (IsDepthMeshStereo())
        {
            swapchainMessage += "s: two independent " +
                std::to_string(swapchainWidth) + "x" +
                std::to_string(swapchainHeight) +
                " depth-mesh stereo eye targets (OpenXR per-eye projection, live depth scale/convergence).";
        }
        else
        {
            swapchainMessage += ": " + std::to_string(swapchainWidth) +
                "x" + std::to_string(swapchainHeight) + ".";
        }
        LogInfo(swapchainMessage);
        if (DirectRequested()) {
            LogInfo(std::string(kNativeStereoProjectionMarker) + " active: runtime textures, draw-time stereo, aligned projection; unchanged presentations retain the last complete released pair.");
        }
        else if (IsNativeStereoProjection())
        {
            LogInfo(std::string(kNativeStereoProjectionMarker) +
                " active: GLideN64 packed left/right color+depth halves are "
                "unsqueezed independently through the stable depth-mesh world "
                "renderer using runtime per-eye FOV/pose; direct framebuffer "
                "projection is disabled.");
        }
        else if (IsPerEyeTargetValidation())
        {
            LogInfo("World-Locked Projection Screen uses one OpenXR projection layer with two explicit stereo views.");
        }
        else if (IsDepthMeshStereo())
        {
            LogInfo("Depth Mesh Stereo uses one OpenXR projection layer and reconstructs a world-space mesh from the captured GLideN64 depth buffer.");
        }
        return CreateStereoResources();
    }

    bool PollEvents()
    {
        while (true)
        {
            XrEventDataBuffer event{XR_TYPE_EVENT_DATA_BUFFER};
            const XrResult pollResult = xrPollEvent(instance, &event);
            if (pollResult == XR_EVENT_UNAVAILABLE)
            {
                break;
            }
            if (!Check(pollResult, "xrPollEvent"))
            {
                return false;
            }

            switch (event.type)
            {
            case XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED:
            {
                const auto* changed = reinterpret_cast<const XrEventDataSessionStateChanged*>(&event);
                if(!::rmgxr::frame_wait::OwnsSessionEvent(session,changed->session))break;
                sessionState = changed->state;
                UpdateControlsFocus(sessionState==XR_SESSION_STATE_FOCUSED);
                if (DirectRequested() && (sessionState == XR_SESSION_STATE_READY ||
                    sessionState == XR_SESSION_STATE_STOPPING || sessionState == XR_SESSION_STATE_LOSS_PENDING ||
                    sessionState == XR_SESSION_STATE_EXITING))
                    ::rmgxr::hud_history::InvalidateSession(directLastPairValid,directHudLastValid,
                        directHudLastOnly,directHudLastMenu,directDesktopMirror);
                LogInfo("0.12A session-state=" + std::to_string(static_cast<int>(sessionState)));

                if (sessionState == XR_SESSION_STATE_READY && !sessionRunning)
                {
                    XrSessionBeginInfo beginInfo{XR_TYPE_SESSION_BEGIN_INFO};
                    beginInfo.primaryViewConfigurationType =
                        XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
                    if (!Check(xrBeginSession(session, &beginInfo), "xrBeginSession"))
                    {
                        return false;
                    }
                    sessionRunning = true;directWaitStopping=false;
                    frameMeter={};uploadedLevel=0;
                    if(xrPresenter.Enabled()&&!xrPresenter.Start(session,blendMode,GLenum(resizeFormat)))
                        return false;
                    LogInfo(std::string("OpenXR session started (") + ModeName() + " mode).");
                }
                else if (sessionState == XR_SESSION_STATE_STOPPING && sessionRunning)
                {
                    if(DirectRequested()&&!StopDirectWait())return false;
                    if (!Check(xrEndSession(session), "xrEndSession"))
                    {
                        return false;
                    }
                    sessionRunning = false;
                }
                else if (sessionState == XR_SESSION_STATE_EXITING ||
                         sessionState == XR_SESSION_STATE_LOSS_PENDING)
                {
                    xrPresenter.Stop();
                    exitRequested = true;
                    sessionRunning = false;
                }
                break;
            }
            case XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING:
            {
                const auto* changed=reinterpret_cast<const XrEventDataReferenceSpaceChangePending*>(&event);
                if(::rmgxr::frame_wait::OwnsSessionEvent(session,changed->session)&&DirectRequested()&&NativeCameraRequested())
                    QueueDirectOriginChange(*changed);
                break;
            }
            case XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING:
                xrPresenter.Stop();
                if(DirectRequested())
                    ::rmgxr::hud_history::InvalidateSession(directLastPairValid,directHudLastValid,
                        directHudLastOnly,directHudLastMenu,directDesktopMirror);
                exitRequested = true;
                sessionRunning = false;
                break;
            default:
                break;
            }

        }

        const bool active=questActions.Poll(!exitRequested&&sessionRunning&&sessionState==XR_SESSION_STATE_FOCUSED);
        if(active!=questInputActive){questInputActive=active;LogInfo(active?"QUEST-INPUT tracking active":"QUEST-INPUT released / focus or controller inactive");}
        PollQuestSave();
        if(quickMenu.Active() && directBattleScene!=quickMenu.Battle() &&
           quickMenu.Status()!=SaveState::Pending){
            ApplyQuickSettings(quickMenu.Cancel(true));
        }
        if((questResize.Target() || quickMenu.Active()) && directBattleScene==paperBattle.active){
            const auto live=MenuOptions();
            quickMenu.SyncPerformance(live.performance);
            ApplyQuickSettings(quickMenu.Step(questActions.Raw(),active && questResize.Target()!=0,
                                              live,directSizing,directBattleScene));
        }
        if(!active){questResize.Reset();questActions.SetEditing(false);std::lock_guard<std::mutex>lock(g_questSizingMutex);
            if(g_questSizing.revision&&g_questSizing.target){g_questSizing.target=0;g_questSizing.dragging=false;g_questSizing.revision=++questSizingRevision;}}
        return !exitRequested;
    }

    bool CopyCurrentFramebuffer(uint32_t eye, uint32_t imageIndex, float& aspect)
    {
        GLint viewport[4] = {0, 0, 640, 480};
        GLint previousReadFramebuffer = 0;
        GLint previousDrawFramebuffer = 0;
        GLint previousScissorBox[4] = {0, 0, 0, 0};
        gl->glGetIntegerv(GL_VIEWPORT, viewport);
        gl->glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &previousReadFramebuffer);
        gl->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previousDrawFramebuffer);
        gl->glGetIntegerv(GL_SCISSOR_BOX, previousScissorBox);
        const GLboolean scissorEnabled = gl->glIsEnabled(GL_SCISSOR_TEST);

        const int sourceWidth = std::max(1, viewport[2]);
        const int sourceHeight = std::max(1, viewport[3]);
        aspect = static_cast<float>(sourceWidth) / static_cast<float>(sourceHeight);

        gl->glBindFramebuffer(GL_READ_FRAMEBUFFER, glContext->defaultFramebufferObject());
        gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER, copyFramebuffer);
        gl->glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                                   GL_TEXTURE_2D,
                                   swapchainImages[eye][imageIndex].image, 0);

        if (gl->glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        {
            LogError("OpenXR swapchain framebuffer is incomplete for eye " +
                     std::to_string(eye) + ".");
            gl->glBindFramebuffer(GL_READ_FRAMEBUFFER, previousReadFramebuffer);
            gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER, previousDrawFramebuffer);
            return false;
        }

        int sourceLeft = viewport[0];
        int sourceRight = viewport[0] + sourceWidth;
        const int sourceBottom = viewport[1];
        const int sourceTop = viewport[1] + sourceHeight;
        if (IsSBSTest())
        {
            if (NativeSBSProbeEnabled())
            {
                // 0.10B: GLideN64 has already packed two independent geometry
                // passes into the left/right halves of the desktop framebuffer.
                // Route those real halves to the corresponding OpenXR eyes.
                const int middle = sourceLeft + sourceWidth / 2;
                if (eye == 0)
                    sourceRight = std::max(sourceLeft + 1, middle);
                else
                    sourceLeft = std::min(sourceRight - 1, middle);

                if (!nativeGeometrySbsProbeLogged)
                {
                    nativeGeometrySbsProbeLogged = true;
                    LogInfo(std::string(kNativeGeometrySbsProbeMarker) +
                        " active: routing GLideN64 left/right framebuffer halves directly to OpenXR eyes; synthetic crop shift disabled.");
                }
            }
            else
            {
                // Legacy synthetic SBS routing test.
                const int requestedShift = static_cast<int>(std::lround(
                    static_cast<float>(sourceWidth) * sbsEyeShiftPercent / 100.0f));
                const int shift = std::clamp(
                    requestedShift, 0, std::max(0, sourceWidth / 8));

                if (eye == 0)
                    sourceRight = std::max(sourceLeft + 1, sourceRight - shift);
                else
                    sourceLeft = std::min(sourceRight - 1, sourceLeft + shift);
            }
        }

        // 0.10C.1: GLideN64 can leave a game scissor rectangle enabled.
        // glBlitFramebuffer obeys GL_SCISSOR_TEST, so carrying that state into
        // a much larger OpenXR projection swapchain clips the eye image to a
        // small lower-left rectangle. Disable it only for the transfer, then
        // restore the exact incoming state below.
        gl->glDisable(GL_SCISSOR_TEST);

        static bool nativeProjectionBlitStateLogged = false;
        if (IsNativeStereoProjection() && !nativeProjectionBlitStateLogged)
        {
            nativeProjectionBlitStateLogged = true;
            LogInfo(std::string("XRM64 0.10C.1 Projection Blit State Fix: source viewport ") +
                    std::to_string(viewport[0]) + "," +
                    std::to_string(viewport[1]) + " " +
                    std::to_string(viewport[2]) + "x" +
                    std::to_string(viewport[3]) +
                    "; inherited scissor " +
                    (scissorEnabled ? "ON " : "OFF ") +
                    std::to_string(previousScissorBox[0]) + "," +
                    std::to_string(previousScissorBox[1]) + " " +
                    std::to_string(previousScissorBox[2]) + "x" +
                    std::to_string(previousScissorBox[3]) +
                    "; OpenXR eye target " +
                    std::to_string(swapchainWidth) + "x" +
                    std::to_string(swapchainHeight) + ".");
        }

        gl->glBlitFramebuffer(sourceLeft, sourceBottom, sourceRight, sourceTop,
                              0, 0, static_cast<GLint>(swapchainWidth),
                              static_cast<GLint>(swapchainHeight),
                              GL_COLOR_BUFFER_BIT, GL_LINEAR);

        gl->glScissor(previousScissorBox[0], previousScissorBox[1],
                      previousScissorBox[2], previousScissorBox[3]);
        if (scissorEnabled)
            gl->glEnable(GL_SCISSOR_TEST);
        else
            gl->glDisable(GL_SCISSOR_TEST);

        if (IsPerEyeTargetValidation())
        {
            // Draw an unmistakable border directly into each independent
            // OpenXR target. This validates eye routing without modifying
            // GLideN64, the desktop framebuffer, or scene geometry.
            GLint previousScissorBox[4] = {0, 0, 0, 0};
            GLfloat previousClearColor[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            GLboolean previousColorMask[4] = {GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE};
            const GLboolean scissorEnabled = gl->glIsEnabled(GL_SCISSOR_TEST);
            const GLboolean framebufferSrgbEnabled = gl->glIsEnabled(GL_FRAMEBUFFER_SRGB);
            gl->glGetIntegerv(GL_SCISSOR_BOX, previousScissorBox);
            gl->glGetFloatv(GL_COLOR_CLEAR_VALUE, previousClearColor);
            gl->glGetBooleanv(GL_COLOR_WRITEMASK, previousColorMask);

            gl->glEnable(GL_SCISSOR_TEST);
            gl->glDisable(GL_FRAMEBUFFER_SRGB);
            gl->glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
            if (eye == 0)
            {
                gl->glClearColor(1.0f, 0.0f, 0.0f, 1.0f);
            }
            else
            {
                gl->glClearColor(0.0f, 0.25f, 1.0f, 1.0f);
            }

            const GLint border = std::max<GLint>(4, static_cast<GLint>(
                std::min(swapchainWidth, swapchainHeight) / 160u));
            const GLint targetWidth = static_cast<GLint>(swapchainWidth);
            const GLint targetHeight = static_cast<GLint>(swapchainHeight);
            const std::array<std::array<GLint, 4>, 4> borderRects = {{
                {0, 0, targetWidth, border},
                {0, targetHeight - border, targetWidth, border},
                {0, 0, border, targetHeight},
                {targetWidth - border, 0, border, targetHeight}
            }};
            for (const auto& rect : borderRects)
            {
                gl->glScissor(rect[0], rect[1], rect[2], rect[3]);
                gl->glClear(GL_COLOR_BUFFER_BIT);
            }

            gl->glColorMask(previousColorMask[0], previousColorMask[1],
                            previousColorMask[2], previousColorMask[3]);
            gl->glClearColor(previousClearColor[0], previousClearColor[1],
                             previousClearColor[2], previousClearColor[3]);
            gl->glScissor(previousScissorBox[0], previousScissorBox[1],
                          previousScissorBox[2], previousScissorBox[3]);
            if (!scissorEnabled)
            {
                gl->glDisable(GL_SCISSOR_TEST);
            }
            if (framebufferSrgbEnabled)
            {
                gl->glEnable(GL_FRAMEBUFFER_SRGB);
            }
        }
        gl->glFlush();

        gl->glBindFramebuffer(GL_READ_FRAMEBUFFER, previousReadFramebuffer);
        gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER, previousDrawFramebuffer);
        return true;
    }

    bool Render()
    {
        if(standaloneSbs)return RenderStandalone();
        if (DirectRequested()) return RenderDirectFrame();
        if (!initialized)
        {
            return false;
        }
        if (!PollEvents())
        {
            return false;
        }

        ApplyNativeFixedWindowPolicy();

        if (!sessionRunning)
        {
            return true;
        }

        // Strength and convergence are intentionally refreshed every frame so
        // they can be tuned from the settings dialog without restarting the ROM.
        if (IsDepthStereo() || IsDepthMeshStereo() ||
            IsNativeStereoProjection())
        {
            RefreshLiveStereoSettings();
        }

        XrFrameWaitInfo waitInfo{XR_TYPE_FRAME_WAIT_INFO};
        XrFrameState frameState{XR_TYPE_FRAME_STATE};
        if (!Check(xrWaitFrame(session, &waitInfo, &frameState), "xrWaitFrame"))
        {
            return false;
        }

        XrFrameBeginInfo beginInfo{XR_TYPE_FRAME_BEGIN_INFO};
        if (!Check(xrBeginFrame(session, &beginInfo), "xrBeginFrame"))
        {
            return false;
        }

        UpdateQuestSizing(frameState.predictedDisplayTime);
        std::array<XrCompositionLayerQuad, 2> quads = {
            XrCompositionLayerQuad{XR_TYPE_COMPOSITION_LAYER_QUAD},
            XrCompositionLayerQuad{XR_TYPE_COMPOSITION_LAYER_QUAD}
        };
        XrCompositionLayerQuad hunterHudQuad{XR_TYPE_COMPOSITION_LAYER_QUAD};
        std::array<XrCompositionLayerProjectionView, 2> projectionViews = {
            XrCompositionLayerProjectionView{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW},
            XrCompositionLayerProjectionView{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}
        };
        XrCompositionLayerProjection projectionLayer{
            XR_TYPE_COMPOSITION_LAYER_PROJECTION
        };
        std::array<XrView, 2> locatedViews = {
            XrView{XR_TYPE_VIEW},
            XrView{XR_TYPE_VIEW}
        };
        std::array<const XrCompositionLayerBaseHeader*, 4> layers{};
        uint32_t layerCount = 0;

        if (frameState.shouldRender)
        {
            float aspect = 4.0f / 3.0f;
            bool copiedAllEyes = true;

            if (UsesProjectionLayer())
            {
                XrViewLocateInfo locateInfo{XR_TYPE_VIEW_LOCATE_INFO};
                locateInfo.viewConfigurationType =
                    XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
                locateInfo.displayTime = frameState.predictedDisplayTime;
                locateInfo.space = localSpace;

                XrViewState viewState{XR_TYPE_VIEW_STATE};
                uint32_t locatedViewCount = 0;
                if (!Check(xrLocateViews(session, &locateInfo, &viewState,
                                         static_cast<uint32_t>(locatedViews.size()),
                                         &locatedViewCount, locatedViews.data()),
                           IsDepthMeshStereo() ? "xrLocateViews(depth-mesh stereo)" :
                           IsNativeStereoProjection() ? "xrLocateViews(native stereo projection)" :
                                                 "xrLocateViews(world-locked projection screen)"))
                {
                    return false;
                }
                if (locatedViewCount < activeSwapchainCount)
                {
                    LogError("OpenXR returned fewer than two stereo views for the selected projection-layer mode.");
                    return false;
                }
                if (IsDepthMeshStereo() || IsNativeStereoProjection())
                {
                    AmplifyDepthMeshStereoViews(locatedViews);
                }
            }

            if (IsDepthStereo() || IsDepthPreview() ||
                UsesProjectionLayer())
            {
                copiedAllEyes = CaptureSourceFramebuffer(aspect);
            }

            for (uint32_t eye = 0; eye < activeSwapchainCount; ++eye)
            {
                uint32_t imageIndex = 0;
                XrSwapchainImageAcquireInfo acquireInfo{
                    XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO
                };
                if (!Check(xrAcquireSwapchainImage(
                               swapchains[eye], &acquireInfo, &imageIndex),
                           eye == 0 ? "xrAcquireSwapchainImage(left/mono)" :
                                      "xrAcquireSwapchainImage(right)"))
                {
                    return false;
                }

                XrSwapchainImageWaitInfo imageWaitInfo{
                    XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO
                };
                imageWaitInfo.timeout = XR_INFINITE_DURATION;
                if (!Check(xrWaitSwapchainImage(
                               swapchains[eye], &imageWaitInfo),
                           eye == 0 ? "xrWaitSwapchainImage(left/mono)" :
                                      "xrWaitSwapchainImage(right)"))
                {
                    return false;
                }

                if (copiedAllEyes)
                {
                    bool eyeRendered = false;
                    if (IsDepthStereo() || IsDepthPreview())
                    {
                        eyeRendered = RenderDepthEye(eye, imageIndex);
                    }
                    else if (IsPerEyeTargetValidation())
                    {
                        eyeRendered = RenderProjectionScreenEye(
                            eye, imageIndex, locatedViews[eye], aspect);
                    }
                    else if (IsDepthMeshStereo() || IsNativeStereoProjection())
                    {
                        eyeRendered = RenderDepthMeshEye(
                            eye, imageIndex, locatedViews[eye], aspect);
                    }
                    else
                    {
                        eyeRendered = CopyCurrentFramebuffer(eye, imageIndex, aspect);
                    }
                    copiedAllEyes = eyeRendered && copiedAllEyes;
                }

                XrSwapchainImageReleaseInfo releaseInfo{
                    XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO
                };
                if (!Check(xrReleaseSwapchainImage(
                               swapchains[eye], &releaseInfo),
                           eye == 0 ? "xrReleaseSwapchainImage(left/mono)" :
                                      "xrReleaseSwapchainImage(right)"))
                {
                    return false;
                }
            }

            if (copiedAllEyes && IsNativeStereoProjection() &&
                nativeMarkRasterFrameConsumedFn != nullptr)
            {
                // Release only the exact published serial sampled by this XR
                // frame. The plugin's triple-buffer allocator will not reuse a
                // previously published bank until this acknowledgement arrives.
                nativeMarkRasterFrameConsumedFn(nativeEyeFrameSerial);
            }

            if (!copiedAllEyes)
            {
                XrFrameEndInfo empty{XR_TYPE_FRAME_END_INFO};
                empty.displayTime = frameState.predictedDisplayTime;
                empty.environmentBlendMode = blendMode;
                return Check(xrEndFrame(session, &empty), "xrEndFrame(empty warmup)");
            }

            if (UsesProjectionLayer())
            {
                // The eye target has already been rendered in world space using the
                // exact same per-eye pose and FOV. Submit those values again so the
                // runtime can perform correct late reprojection.
                for (uint32_t eye = 0; eye < activeSwapchainCount; ++eye)
                {
                    XrCompositionLayerProjectionView& projectionView =
                        projectionViews[eye];
                    projectionView.pose = locatedViews[eye].pose;
                    projectionView.fov = locatedViews[eye].fov;
                    projectionView.subImage.swapchain = swapchains[eye];
                    projectionView.subImage.imageRect.offset = {0, 0};
                    projectionView.subImage.imageRect.extent = {
                        static_cast<int32_t>(swapchainWidth),
                        static_cast<int32_t>(swapchainHeight)
                    };
                    projectionView.subImage.imageArrayIndex = 0;
                }

                projectionLayer.layerFlags = 0;
                projectionLayer.space = localSpace;
                projectionLayer.viewCount = activeSwapchainCount;
                projectionLayer.views = projectionViews.data();
                layers[0] = reinterpret_cast<const XrCompositionLayerBaseHeader*>(
                    &projectionLayer);
                layerCount = 1;
            }
            else
            {
                for (uint32_t eye = 0; eye < activeSwapchainCount; ++eye)
                {
                    XrCompositionLayerQuad& quad = quads[eye];
                    quad.layerFlags = 0;
                    quad.space = localSpace;
                    quad.eyeVisibility = UsesTwoEyeSwapchains()
                        ? (eye == 0 ? XR_EYE_VISIBILITY_LEFT :
                                      XR_EYE_VISIBILITY_RIGHT)
                        : XR_EYE_VISIBILITY_BOTH;
                    quad.subImage.swapchain = swapchains[eye];
                    quad.subImage.imageRect.offset = {0, 0};
                    quad.subImage.imageRect.extent = {
                        static_cast<int32_t>(swapchainWidth),
                        static_cast<int32_t>(swapchainHeight)
                    };
                    quad.subImage.imageArrayIndex = 0;
                    quad.pose.orientation.w = 1.0f;
                    quad.pose.position = {0.0f, 0.0f, -screenDistance};
                    quad.size.width = screenWidth;
                    quad.size.height = screenWidth / aspect;

                    layers[eye] = reinterpret_cast<
                        const XrCompositionLayerBaseHeader*>(&quad);
                }
                layerCount = activeSwapchainCount;
            }

            // 0.9B Refined Full-Frame Element-Masked HUD Plane.
            // The final captured frame supplies color. Explicit Headlocked HUD
            // candidates supply normalized mask rectangles, then a local background
            // estimator rejects scene pixels inside each rectangle. GLideN64 never
            // replays or redirects a draw for this path.
            if (UsesProjectionLayer() && !IsNativeStereoProjection() &&
                hudSwapchain != XR_NULL_HANDLE &&
                viewSpace != XR_NULL_HANDLE &&
                sourceColorTexture != 0 && sourceWidth != 0 && sourceHeight != 0 &&
                RenderElementMaskedHudSwapchain())
            {
                hunterHudQuad.layerFlags =
                    XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT |
                    XR_COMPOSITION_LAYER_UNPREMULTIPLIED_ALPHA_BIT;
                hunterHudQuad.space = viewSpace;
                hunterHudQuad.eyeVisibility = XR_EYE_VISIBILITY_BOTH;
                hunterHudQuad.subImage.swapchain = hudSwapchain;
                hunterHudQuad.subImage.imageRect.offset = {0, 0};
                hunterHudQuad.subImage.imageRect.extent = {
                    static_cast<int32_t>(hudSwapchainWidth),
                    static_cast<int32_t>(hudSwapchainHeight)
                };
                hunterHudQuad.subImage.imageArrayIndex = 0;
                hunterHudQuad.pose.orientation.w = 1.0f;
                hunterHudQuad.pose.position = {
                    hunterHudOffsetX, hunterHudOffsetY, -hunterHudDistance
                };
                const float sourceAspect = sourceHeight > 0
                    ? static_cast<float>(sourceWidth) /
                      static_cast<float>(sourceHeight)
                    : 4.0f / 3.0f;
                hunterHudQuad.size.width = std::max(0.10f, 2.0f * hunterHudScale);
                hunterHudQuad.size.height = hunterHudQuad.size.width /
                    std::max(0.10f, sourceAspect);
                if (layerCount < layers.size())
                {
                    layers[layerCount++] = reinterpret_cast<
                        const XrCompositionLayerBaseHeader*>(&hunterHudQuad);
                }
            }
        }

        XrCompositionLayerQuad resizeQuad{XR_TYPE_COMPOSITION_LAYER_QUAD};
        if(frameState.shouldRender&&PrepareQuestResizePanel(resizeQuad,layerCount))layers[layerCount++]=reinterpret_cast<const XrCompositionLayerBaseHeader*>(&resizeQuad);
        XrFrameEndInfo endInfo{XR_TYPE_FRAME_END_INFO};
        endInfo.displayTime = frameState.predictedDisplayTime;
        endInfo.environmentBlendMode = blendMode;
        endInfo.layerCount = layerCount;
        endInfo.layers = layerCount > 0 ? layers.data() : nullptr;

        return Check(xrEndFrame(session, &endInfo), "xrEndFrame");
    }

    void Destroy()
    {
        CoreXRInputClear();questInputActive=false;
        DestroyDirectBridge();
        DestroyStandalone();
        if (gl != nullptr)
        {
            if (hudCopyProgram != 0)
            {
                gl->glDeleteProgram(hudCopyProgram);
                hudCopyProgram = 0;
            }
            if (hudCopyVertexArray != 0)
            {
                gl->glDeleteVertexArrays(1, &hudCopyVertexArray);
                hudCopyVertexArray = 0;
            }
            if (hudFramebuffer != 0)
            {
                gl->glDeleteFramebuffers(1, &hudFramebuffer);
                hudFramebuffer = 0;
            }
            if (depthMeshProgram != 0)
            {
                gl->glDeleteProgram(depthMeshProgram);
                depthMeshProgram = 0;
            }
            if (depthMeshVertexArray != 0)
            {
                gl->glDeleteVertexArrays(1, &depthMeshVertexArray);
                depthMeshVertexArray = 0;
            }
            if (depthMeshDepthRenderbuffer != 0)
            {
                gl->glDeleteRenderbuffers(1, &depthMeshDepthRenderbuffer);
                depthMeshDepthRenderbuffer = 0;
            }
            if (projectionScreenProgram != 0)
            {
                gl->glDeleteProgram(projectionScreenProgram);
                projectionScreenProgram = 0;
            }
            if (projectionScreenVertexArray != 0)
            {
                gl->glDeleteVertexArrays(1, &projectionScreenVertexArray);
                projectionScreenVertexArray = 0;
            }
            if (stereoProgram != 0)
            {
                gl->glDeleteProgram(stereoProgram);
                stereoProgram = 0;
            }
            if (stereoVertexArray != 0)
            {
                gl->glDeleteVertexArrays(1, &stereoVertexArray);
                stereoVertexArray = 0;
            }
            if (!nativeEyeResourcesExternal)
            {
                for (uint32_t eye = 0; eye < nativeEyeFramebuffers.size(); ++eye)
                {
                    if (nativeEyeColorTextures[eye] != 0)
                        gl->glDeleteTextures(1, &nativeEyeColorTextures[eye]);
                    if (nativeEyeDepthTextures[eye] != 0)
                        gl->glDeleteTextures(1, &nativeEyeDepthTextures[eye]);
                    if (nativeEyeFramebuffers[eye] != 0)
                        gl->glDeleteFramebuffers(1, &nativeEyeFramebuffers[eye]);
                }
            }
            nativeEyeFramebuffers = {0, 0};
            nativeEyeColorTextures = {0, 0};
            nativeEyeDepthTextures = {0, 0};
            nativeEyeCaptureReady = false;
            nativeEyeResourcesExternal = false;
            nativeGetRasterEyeFrameFn = nullptr;
            nativeMarkRasterFrameConsumedFn = nullptr;

            if (sourceColorTexture != 0)
            {
                gl->glDeleteTextures(1, &sourceColorTexture);
                sourceColorTexture = 0;
            }
            if (sourceDepthTexture != 0)
            {
                gl->glDeleteTextures(1, &sourceDepthTexture);
                sourceDepthTexture = 0;
            }
            if (sourceFramebuffer != 0)
            {
                gl->glDeleteFramebuffers(1, &sourceFramebuffer);
                sourceFramebuffer = 0;
            }
        }

        if (gl != nullptr && copyFramebuffer != 0)
        {
            gl->glDeleteFramebuffers(1, &copyFramebuffer);
            copyFramebuffer = 0;
        }

        CancelQuickSettings();
        questActions.DestroySpaces();questResize.Reset();InvalidateQuestSizing();
        ::rmgxr::async_xr::Presenter::Binding teardown(xrPresenter.context);
        if(resizeSwapchain){xrDestroySwapchain(resizeSwapchain);resizeSwapchain=XR_NULL_HANDLE;}resizeImages.clear();resizePanelFailed=false;
        if (hudSwapchain != XR_NULL_HANDLE)
        {
            xrDestroySwapchain(hudSwapchain);
            hudSwapchain = XR_NULL_HANDLE;
        }
        hudSwapchainImages.clear();
        hudSwapchainWidth = 0;
        hudSwapchainHeight = 0;
        hudSwapchainSrgb = false;

        for (uint32_t eye = 0; eye < swapchains.size(); ++eye)
        {
            if (swapchains[eye] != XR_NULL_HANDLE)
            {
                xrDestroySwapchain(swapchains[eye]);
                swapchains[eye] = XR_NULL_HANDLE;
            }
            swapchainImages[eye].clear();
        }
        swapchainWidth = 0;
        swapchainHeight = 0;
        eyeImageWidth = 0;
        activeSwapchainCount = 0;
        hudSwapchainAspect = 4.0f / 3.0f;
        sourceWidth = 0;
        sourceHeight = 0;
        nativeEyeCaptureReady = false;
        nativeEyeCaptureLogged = false;

        if (viewSpace != XR_NULL_HANDLE)
        {
            xrDestroySpace(viewSpace);
            viewSpace = XR_NULL_HANDLE;
        }
        if (localSpace != XR_NULL_HANDLE)
        {
            xrDestroySpace(localSpace);
            localSpace = XR_NULL_HANDLE;
        }

        if (session != XR_NULL_HANDLE)
        {
            // xrEndSession is only valid after the runtime enters STOPPING.
            if (sessionRunning && sessionState == XR_SESSION_STATE_STOPPING)
            {
                xrEndSession(session);
            }
            xrDestroySession(session);
            session = XR_NULL_HANDLE;
        }
        teardown.Restore();
        xrPresenter.context.Destroy();

        questActions.Destroy();
        if (instance != XR_NULL_HANDLE)
        {
            xrDestroyInstance(instance);
            instance = XR_NULL_HANDLE;
        }

        RestoreNativeFixedWindowPolicy();

        if (hdc != nullptr && hwnd != nullptr)
        {
            ReleaseDC(hwnd, hdc);
        }

        hdc = nullptr;
        hwnd = nullptr;
        hglrc = nullptr;
        gl = nullptr;
        glContext = nullptr;
        window = nullptr;
        hunterGetOverlayFrameFn = nullptr;
        hunterGetStateFn = nullptr;
        hunterGetCandidateFn = nullptr;
        hunterOverlayApiLogged = false;
        hunterOverlayUnavailableLogged = false;
        hunterHudMaskRectCount = 0;
        hunterHudSeedCount = 0;
        hunterHudGroupedMemberCount = 0;
        hunterHudMaskRects.fill(0.0f);
        finalFrameHudLogged = false;
        headReferenceValid = false;
        headReferenceCenter = {0.0f, 0.0f, 0.0f};
        stereo6DofAmplifierLogged = false;
        nativeGeometrySbsProbeLogged = false;
        initialized = false;
        sessionRunning = false;
        exitRequested = false;
        sessionState = XR_SESSION_STATE_UNKNOWN;
    }
};

OpenXRContext::OpenXRContext() : impl(std::make_unique<Impl>())
{
}

OpenXRContext::~OpenXRContext()
{
    this->Shutdown();
}

bool OpenXRContext::Initialize(QOpenGLContext* openGLContext, QWindow* window, int modeOverride)
{
    return InitializeWithTiming(openGLContext, window, modeOverride, true);
}

bool OpenXRContext::InitializeWithTiming(QOpenGLContext* openGLContext, QWindow* window,
                                         int modeOverride, bool allowAsync)
{
    if (impl->initialized)
    {
        return true;
    }
    if (openGLContext == nullptr || window == nullptr || !openGLContext->isValid())
    {
        LogError("Cannot initialize OpenXR without a valid OpenGL context and window.");
        return false;
    }

    impl->glContext = openGLContext;
    impl->gl = openGLContext->extraFunctions();
    impl->window = window;
    const int configuredMode = modeOverride>=0?modeOverride:RMGVRSettings::Mode();
    rmgxr::live_mode::RememberVr(configuredMode);
    impl->standaloneSbs=configuredMode==7;
    CoreRomHeader romHeader{};
    const bool hasRomHeader=CoreHasRomOpen()&&CoreGetCurrentRomHeader(romHeader);
    impl->directMario64=hasRomHeader&&((romHeader.CRC1==0x635a2bffU&&romHeader.CRC2==0x8b022326U)||
        (romHeader.GameID.compare(0,3,"NSM")==0&&romHeader.Name.compare(0,14,"SUPER MARIO 64")==0));
    impl->directPaperMarioSupported=hasRomHeader&&
        rmgxr::paper_tabletop::Supported(romHeader.CRC1,romHeader.CRC2);
    // Capture the game profile once per ROM. Switching XR backends must
    // preserve the live pose even if a queued save is still pending.
    if(impl->gameProfileSection.empty() && CoreHasRomOpen()){
        CoreRomSettings game;
        if(CoreGetCurrentRomSettings(game) && !game.MD5.empty()){
            using namespace quest::battle_profile;
            auto& section=impl->gameProfileSection;
            section=RMGVRSettings::ProfileSection(game.MD5);
            impl->performanceGame=game.MD5;
            impl->readFrames=CoreFrameStatsReader();
            int overlayLevel=0;
            if(CoreSettingsKeyExists(section,"PerformanceOverlay"))
                overlayLevel=std::clamp(CoreSettingsGetIntValue(SettingsID::GUI_XR_PerformanceOverlay,section),0,3);
            if(qEnvironmentVariableIsSet("RMG_XR_SHOW_FPS"))
                overlayLevel=std::clamp(qEnvironmentVariableIntValue("RMG_XR_SHOW_FPS"),0,3);
            g_performanceOverlay.store((g_performanceOverlay.load()&~7)|4|overlayLevel);
            if(impl->directPaperMarioSupported && CoreSettingsKeyExists(section,OptionsKey)){
                impl->paperBattle.hasOptions=DecodeOptions(
                    CoreSettingsGetStringValue(SettingsID::GUI_XR_PaperBattleOptions,section),impl->paperBattle.options);
            }
            if(impl->directPaperMarioSupported && CoreSettingsKeyExists(section,Key)){
                quest::ResizeSizes saved;
                if(Decode(CoreSettingsGetStringValue(SettingsID::GUI_XR_PaperBattleLayout,section),saved)){
                    impl->paperBattle.Keep(saved);
                    LogInfo("Paper Mario Tabletop: battle layout loaded from game profile.");
                }else{
                    LogWarning("Paper Mario Tabletop: invalid battle layout. Using automatic fit.");
                }
            }
        }
    }
    // Ogre Battle 64 USA 1.0 composites its painted room, actors and dialogue
    // in source-camera coordinates. Independent reprojection separates them.
    impl->standaloneSourceFraming=impl->standaloneSbs&&hasRomHeader&&
        romHeader.CRC1==0xe6419bc5U&&romHeader.CRC2==0x69011de3U;
    switch (configuredMode)
    {
    case 7:impl->mode=XRMode::StandaloneSbs;break;
    case static_cast<int>(XRMode::SBSEyeRoutingTest):
        impl->mode = XRMode::SBSEyeRoutingTest;
        break;
    case static_cast<int>(XRMode::DepthStereoPrototype):
        impl->mode = XRMode::DepthStereoPrototype;
        break;
    case static_cast<int>(XRMode::DepthBufferPreview):
        impl->mode = XRMode::DepthBufferPreview;
        break;
    case static_cast<int>(XRMode::PerEyeTargetValidation):
        impl->mode = XRMode::PerEyeTargetValidation;
        break;
    case static_cast<int>(XRMode::DepthMeshStereo):
        impl->mode = XRMode::DepthMeshStereo;
        break;
    default:
        impl->mode = XRMode::VirtualScreen;
        break;
    }
    impl->screenDistance = std::max(0.25f,
        RMGVRSettings::Float(SettingsID::GUI_XR_ScreenDistance));
    impl->screenWidth = std::max(0.25f,
        RMGVRSettings::Float(SettingsID::GUI_XR_ScreenWidth));
    impl->sbsEyeShiftPercent = std::clamp(
        RMGVRSettings::Float(SettingsID::GUI_XR_SBSEyeShift), 0.0f, 5.0f);
    impl->stereoStrengthPercent = std::clamp(
        RMGVRSettings::Float(SettingsID::GUI_XR_StereoStrength), -5.0f, 5.0f);
    impl->stereoConvergence = std::clamp(
        RMGVRSettings::Float(SettingsID::GUI_XR_StereoConvergence), 0.0f, 1.0f);
    if(impl->liveSessionSettings.Begin(modeOverride<0)){
    SetLiveDesktopDisplay(CoreSettingsGetIntValue(SettingsID::GUI_XR_DesktopDisplay));
    SetLiveStandaloneSbs(RMGVRSettings::Float(SettingsID::GUI_XR_SbsImageSize),RMGVRSettings::Float(SettingsID::GUI_XR_SbsDepth),RMGVRSettings::Float(SettingsID::GUI_XR_SbsConvergence));
    SetLiveWorldRotation(RMGVRSettings::Float(SettingsID::GUI_XR_WorldYaw),RMGVRSettings::Float(SettingsID::GUI_XR_WorldPitch),RMGVRSettings::Float(SettingsID::GUI_XR_WorldRoll));
    SetLiveWorld(RMGVRSettings::Float(SettingsID::GUI_XR_WorldScale),RMGVRSettings::Float(SettingsID::GUI_XR_WorldOffsetX),RMGVRSettings::Float(SettingsID::GUI_XR_WorldOffsetY),RMGVRSettings::Float(SettingsID::GUI_XR_WorldDepth));
    SetLiveBackground(RMGVRSettings::Int(SettingsID::GUI_XR_BackgroundScreen),RMGVRSettings::Int(SettingsID::GUI_XR_BackgroundPlacement),RMGVRSettings::Float(SettingsID::GUI_XR_BackgroundWidth),RMGVRSettings::Float(SettingsID::GUI_XR_BackgroundImageHeight),RMGVRSettings::Float(SettingsID::GUI_XR_BackgroundDistance),RMGVRSettings::Float(SettingsID::GUI_XR_BackgroundOffsetX),RMGVRSettings::Float(SettingsID::GUI_XR_BackgroundOffsetY),RMGVRSettings::Int(SettingsID::GUI_XR_BackgroundCopies),RMGVRSettings::Float(SettingsID::GUI_XR_BackgroundParallax));
    SetLiveHud(RMGVRSettings::Int(SettingsID::GUI_XR_HudPlacement),RMGVRSettings::Float(SettingsID::GUI_XR_HudWidth),RMGVRSettings::Float(SettingsID::GUI_XR_HudDistance),RMGVRSettings::Float(SettingsID::GUI_XR_HudOffsetX),RMGVRSettings::Float(SettingsID::GUI_XR_HudOffsetY));
    {
        const auto angle=[](SettingsID id){
            const float value=RMGVRSettings::Float(id);
            return std::isfinite(value)?std::clamp(value,-180.f,180.f):0.f;
        };
        const std::array<float,3> rotation{angle(SettingsID::GUI_XR_HudYaw),angle(SettingsID::GUI_XR_HudPitch),angle(SettingsID::GUI_XR_HudRoll)};
        const std::array<float,3> backdropRotation{angle(SettingsID::GUI_XR_BackgroundYaw),angle(SettingsID::GUI_XR_BackgroundPitch),angle(SettingsID::GUI_XR_BackgroundRoll)};
        std::lock_guard<std::mutex> lock(g_questSizingMutex);
        g_liveBackgroundRotation=backdropRotation;
        g_liveHudRotation=rotation;
        g_liveHudRotationReady=true;
    }
    SetLiveStereoStrength(impl->stereoStrengthPercent);
    SetLiveStereoConvergence(impl->stereoConvergence);
    }
    impl->RefreshPoseAmplifierSettings();

    if(impl->standaloneSbs){
        if(!impl->gl)return false;impl->initialized=true;
        if(!impl->InstallDirectBridge()){impl->Destroy();return false;}
        qputenv("RMG_XR_DIRECT_PRESENTING", "1");
        rmgxr::live_mode::active.store(configuredMode,std::memory_order_release);
        LogInfo("1.00A Standalone Half-SBS initialized without OpenXR runtime or session");return true;
    }
    if (impl->gl == nullptr ||
        !impl->CreateInstance() ||
        !impl->SelectSystem() ||
        !impl->CreateSession(allowAsync) ||
        !impl->CreateSwapchain())
    {
        // A runtime may accept the shared context but reject transfer usage
        // on its eye images. Discard the partial session before retrying.
        const bool retry = allowAsync && impl->xrPresenter.Enabled();
        impl->Destroy();
        if (retry && QOpenGLContext::currentContext() == openGLContext)
        {
            LogWarning("XR clock: async setup failed, retrying with original timing");
            return InitializeWithTiming(openGLContext, window, modeOverride, false);
        }
        return false;
    }

    quest::ApplySavedBindings();
    if(impl->questActions.Initialize(impl->instance,impl->session))LogInfo("1.09A QUEST-INPUT Touch actions attached; player 1, left stick move, right stick C");
    else LogInfo("1.09A QUEST-INPUT unavailable; physical controller input retained");
    CoreXRInputSetEnabled(CoreSettingsGetBoolValue(SettingsID::GUI_XR_QuestControllers));
    impl->initialized = true;
    if (impl->DirectRequested() && !impl->InstallDirectBridge()) {
        impl->Destroy();
        return false;
    }
    rmgxr::live_mode::active.store(configuredMode,std::memory_order_release);
    qputenv("RMG_XR_DIRECT_PRESENTING", impl->DirectRequested() ? "1" : "0");
    LogInfo(std::string("OpenXR initialized for ") + impl->ModeName() +
            ". Waiting for the runtime to start the session.");
    return true;
}

bool OpenXRContext::RenderFrame()
{
    return impl->Render();
}

void OpenXRContext::Shutdown()
{
    impl->Destroy();
    qputenv("RMG_XR_DIRECT_PRESENTING", "0");
    rmgxr::live_mode::active.store(0,std::memory_order_release);
}

void OpenXRContext::ResetLiveSettings(){
    impl->paperBattle={};
    impl->directBattleScene=false;
    impl->quickPosePending=false;
    impl->gameProfileSection.clear();
    impl->performanceGame.clear();
    impl->readFrames=nullptr;
    g_performanceOverlay.store(((unsigned(g_performanceOverlay.load())+8u)&0x7ffffff8u));
    impl->performanceUndo={};
    impl->pendingQuestSave.reset();
    g_quickSavedRevision=0;
    g_quickSettingsRevision=0;
    impl->liveSessionSettings.Reset();
    // A ROM starts on the desktop until the requested backend succeeds.
    qputenv("RMG_XR_DIRECT_PRESENTING", "0");
    rmgxr::live_mode::active.store(0,std::memory_order_release);
    // These controls are live even on a Flat boot. Seed them once per ROM,
    // preserving previews across subsequent OpenXR and SBS switches.
    SetLiveStereoWindow(RMGVRSettings::Int(SettingsID::GUI_XR_StereoWindow)!=0,
        RMGVRSettings::Float(SettingsID::GUI_XR_StereoWindowDepth));
    SetLiveGameCameraLock(RMGVRSettings::Int(SettingsID::GUI_XR_GameCameraLock));
    const auto profile=RMGVRSettings::ActiveProfile();
    g_liveHideSky=!profile.empty() && CoreSettingsGetBoolValue(SettingsID::GUI_XR_HideSky,profile);
    SetLiveMixedReality(RMGVRSettings::MixedReality(profile),RMGVRSettings::HideBackdrop(profile),
        CoreSettingsGetIntValue(SettingsID::GUI_XR_MRKeyRgb));
    std::lock_guard<std::mutex> lock(g_questSizingMutex);
    InvalidateQuestSizingLocked();
    g_liveHudRotation={};
    g_liveBackgroundRotation={};
    g_liveHudRotationReady=false;
}

bool OpenXRContext::IsInitialized() const
{
    return impl->initialized;
}
} // namespace XR
