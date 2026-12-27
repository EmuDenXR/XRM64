#pragma once

#include <QDir>
#include <QFileInfo>
#include <QtGlobal>

namespace XR
{
inline void ApplyPortableRendererDefaults(const QString& executableDirectory)
{
    if (!QFileInfo(QDir(executableDirectory).filePath("portable.txt")).isFile())
        return;

    // Keep Explorer launches on the same renderer routes as the Windows portable launcher.
    constexpr const char* enabled[] = {
        "RMG_XR_DIRECT_EYES", "RMG_XR_NATIVE_SBS_PROBE", "RMG_XR_NATIVE_CAMERA",
        "RMG_XR_NATIVE_HUD", "RMG_XR_SHARED_2D", "RMG_XR_GENERIC_PROJECTION",
        "RMG_XR_NATIVE_BILLBOARDS", "RMG_XR_NATIVE_UNCLIPPED", "RMG_XR_NATIVE_WORLD_ONLY",
        "RMG_XR_EXPERIMENTAL_PROJECTIVE_SKY", "RMG_XR_EXPERIMENTAL_SOURCE_SURROUND",
        "RMG_XR_EXPERIMENTAL_FLAT_REPEAT", "RMG_XR_EXPERIMENTAL_DEPTH_VOLUMES",
        "RMG_XR_SOURCE_FRAME_COMPLETE", "RMG_XR_EXPERIMENTAL_SOURCE_EPOCH",
        "RMG_XR_PAPER_WORLD_CULL",
        // Membership also requires the DK64 ROM header and observed sky pass.
        "RMG_XR_DK64_SKY_WORLD",
        "RMG_XR_ASYNC_CLOCK",
    };
    constexpr const char* disabled[] = {
        "RMG_XR_LEGACY_2D", "RMG_XR_GENERIC_FALLBACK", "RMG_XR_LOCK_WINDOW",
    };
    for (const char* name : enabled)
        if (!qEnvironmentVariableIsSet(name)) qputenv(name, "1");
    for (const char* name : disabled)
        if (!qEnvironmentVariableIsSet(name)) qputenv(name, "0");

    // Leave continuous measurements for explicitly profiled runs.
    if (!qEnvironmentVariableIsSet("RMG_XR_AUTO_FRAME_COST"))
        qputenv("RMG_XR_AUTO_FRAME_COST", "0");
}
}
