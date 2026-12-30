/*
 * RMG XR - experimental OpenXR support for Rosalie's Mupen GUI
 * Copyright (C) 2026 RMG XR contributors
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3.
 */
#ifndef RMG_XR_OPENXRCONTEXT_HPP
#define RMG_XR_OPENXRCONTEXT_HPP

#include <memory>
#include <array>
#include <string>
#include <cstdint>

class QOpenGLContext;
class QWindow;

namespace XR
{
// Thread-safe live tuning bridge used by the settings dialog while a ROM is running.
struct QuestSizing {
 float world=1,hud=2,background=20,height=15;std::uint64_t revision=0;int target=0;bool dragging=false;
 float worldDepth=0,worldX=0,worldY=0,yaw=0,pitch=0,roll=0,hudX=0,hudY=.15f,hudDistance=2.5f;
 float backgroundX=0,backgroundY=0,backgroundDistance=20;
 bool backgroundEnabled=false;
};
bool GetQuestSizing(QuestSizing& out);
int GetLivePerformanceOverlay();
int SetLivePerformanceOverlay(int level,int undoToken=0);
bool GetLiveHudRotation(std::array<float,3>& out);
std::array<float, 3> GetLiveBackgroundRotation();
void SetLiveLayerRotations(const std::array<float, 3>& hud, const std::array<float, 3>& background);
void SetLiveMixedReality(int mode,bool hideBackdrop,int keyRgb);
void RequestRecenter();
void SetLiveDesktopDisplay(int mode);
void SetLiveMode(int mode);
void ToggleLiveVr(int configuredMode=2);
int GetLiveMode();
int TakeLiveModeRequest();
void SetLiveStandaloneSbs(float size,float depth,float convergence);
void SetLiveStereoWindow(bool enabled,float depth);
void GetLiveStereoWindow(bool& enabled, float& depth);
void SetLiveGameCameraLock(int mode);
int GetLiveGameCameraLock();
void RequestControlsReset();
bool RequestMrEdgeCapture();
void SetLiveWorldRotation(float yaw,float pitch,float roll);
void SetLiveWorld(float scale,float x,float y,float depth);
void SetLiveBackground(int enabled,int placement,float width,float height,float distance,float offsetX,float offsetY,int copies,float parallax);
void SetLiveHud(int placement, float width, float distance, float offsetX=0.f, float offsetY=.15f);
void SetLiveStereoStrength(float percent);
void SetLiveStereoConvergence(float convergence);

class OpenXRContext
{
  public:
    OpenXRContext();
    ~OpenXRContext();

    OpenXRContext(const OpenXRContext&) = delete;
    OpenXRContext& operator=(const OpenXRContext&) = delete;

    bool Initialize(QOpenGLContext* openGLContext, QWindow* window, int modeOverride=-1);
    bool RenderFrame();
    void Shutdown();
    void ResetLiveSettings();

    bool IsInitialized() const;

  private:
    bool InitializeWithTiming(QOpenGLContext* openGLContext, QWindow* window, int modeOverride, bool allowAsync);
    struct Impl;
    std::unique_ptr<Impl> impl;
};
} // namespace XR

#endif // RMG_XR_OPENXRCONTEXT_HPP
