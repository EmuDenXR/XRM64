#pragma once

#include <QSettings>
#include <RMG-Core/Directories.hpp>

namespace XRCaptureSettings
{
inline QString FilePath()
{
    return QString::fromStdWString((CoreGetUserConfigDirectory() / "troubleshooting.ini").wstring());
}

inline bool ShortcutEnabled()
{
    const QSettings settings(FilePath(), QSettings::IniFormat);
    return settings.value("captureHotkey", false).toBool();
}

inline void SetShortcutEnabled(bool enabled)
{
    QSettings settings(FilePath(), QSettings::IniFormat);
    settings.setValue("captureHotkey", enabled);
}
}
