@echo off
setlocal
cd /d "%~dp0"
if not exist "%~dp0Bin\Release\XRM64.exe" (
  echo Build XRM64 first. See docs\BUILD-WINDOWS.md.
  exit /b 2
)
rem Development launcher: start from UCRT64 for Qt/SDL/OpenXR dependency DLLs.
rem User profiles, not this launcher, control optional per-game visibility fixes.
set "RMG_XR_DIRECT_EYES=1"
set "RMG_XR_NATIVE_SBS_PROBE=1"
set "RMG_XR_NATIVE_CAMERA=1"
set "RMG_XR_NATIVE_HUD=1"
set "RMG_XR_SHARED_2D=1"
set "RMG_XR_LEGACY_2D=0"
set "RMG_XR_GENERIC_PROJECTION=1"
set "RMG_XR_GENERIC_FALLBACK=0"
set "RMG_XR_NATIVE_BILLBOARDS=1"
set "RMG_XR_NATIVE_UNCLIPPED=1"
set "RMG_XR_NATIVE_WORLD_ONLY=1"
set "RMG_XR_LOCK_WINDOW=0"
if not defined RMG_XR_EXPERIMENTAL_PROJECTIVE_SKY set "RMG_XR_EXPERIMENTAL_PROJECTIVE_SKY=1"
if not defined RMG_XR_EXPERIMENTAL_SOURCE_SURROUND set "RMG_XR_EXPERIMENTAL_SOURCE_SURROUND=1"
if not defined RMG_XR_EXPERIMENTAL_FLAT_REPEAT set "RMG_XR_EXPERIMENTAL_FLAT_REPEAT=1"
if not defined RMG_XR_EXPERIMENTAL_DEPTH_VOLUMES set "RMG_XR_EXPERIMENTAL_DEPTH_VOLUMES=1"
"%~dp0Bin\Release\XRM64.exe" %*
exit /b %ERRORLEVEL%
