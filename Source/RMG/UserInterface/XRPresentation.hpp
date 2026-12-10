/* RMG XR user-interface policy. GPL-3.0-only. */
#pragma once

#include <QComboBox>
#include <QCoreApplication>
#include <QSignalBlocker>
#include <cstdlib>
#include <cstring>

namespace UserInterface::XRPresentation
{
inline bool DeveloperToolsEnabled()
{
    const char* value = std::getenv("RMG_XR_DEVELOPER_MODE");
    return value != nullptr && std::strcmp(value, "1") == 0;
}

inline bool NativeVrConfigured()
{
    // Match the renderer's existing environment switches; do not enable a path
    // merely by choosing a friendlier label in the settings dialog.
    const char* probe = std::getenv("RMG_XR_NATIVE_SBS_PROBE");
    const char* direct = std::getenv("RMG_XR_DIRECT_EYES");
    const char* camera = std::getenv("RMG_XR_NATIVE_CAMERA");
    return probe && probe[0] != '\0' && probe[0] != '0' &&
           direct && direct[0] == '1' && camera && camera[0] == '1';
}

inline void PopulateModes(QComboBox* combo, int savedMode)
{
    const QSignalBlocker blocker(combo);
    combo->clear();
    const auto text = [](const char* source) {
        return QCoreApplication::translate("SettingsDialog", source);
    };
    // Item data, not row indices, is the persisted XR/Mode value. Do not
    // renumber: existing configurations and the renderer use values 0..6.
    combo->addItem(text(QT_TRANSLATE_NOOP("SettingsDialog", "Off")), 0);
    combo->addItem(text(QT_TRANSLATE_NOOP("SettingsDialog", "Virtual screen (2D)")), 1);
    if (NativeVrConfigured())
        combo->addItem(text(QT_TRANSLATE_NOOP("SettingsDialog", "Native VR (experimental)")), 2);
    else if (DeveloperToolsEnabled())
        combo->addItem(text(QT_TRANSLATE_NOOP("SettingsDialog", "Eye routing diagnostic (developer)")), 2);
    if (DeveloperToolsEnabled())
    {
        combo->addItem(text(QT_TRANSLATE_NOOP("SettingsDialog", "Depth stereo (experimental)")), 3);
        combo->addItem(text(QT_TRANSLATE_NOOP("SettingsDialog", "Depth buffer preview (developer)")), 4);
        combo->addItem(text(QT_TRANSLATE_NOOP("SettingsDialog", "World-locked projection (experimental)")), 5);
        combo->addItem(text(QT_TRANSLATE_NOOP("SettingsDialog", "Depth mesh stereo (experimental)")), 6);
    }
    combo->setPlaceholderText(text(QT_TRANSLATE_NOOP("SettingsDialog", "Saved advanced configuration")));
    combo->setCurrentIndex(combo->findData(savedMode));
}

inline int SelectedMode(const QComboBox* combo, int savedMode)
{
    // Opening and saving unrelated settings must not replace a hidden mode.
    return combo->currentIndex() < 0 ? savedMode : combo->currentData().toInt();
}
}
