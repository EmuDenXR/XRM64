/*
 * Rosalie's Mupen GUI - https://github.com/Rosalie241/RMG
 *  Copyright (C) 2020-2026 Rosalie Wanders <rosalie@mailbox.org>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License version 3.
 *  You should have received a copy of the GNU General Public License
 *  along with this program. If not, see <https://www.gnu.org/licenses/>.
 */
#ifndef CORE_EMULATION_HPP
#define CORE_EMULATION_HPP

#include <filesystem>
#include "../3rdParty/mupen64plus-core/src/main/RmgXrFrameStats.h"
#include <string>

// Return a session-scoped undo token, or zero when live changes are unavailable.
int CoreSetLiveVisibility(const std::string& md5, int mode, int undoToken=0);
int CoreSetLiveGameFPS(const std::string& md5, int rate, int undoToken=0);
int CoreSetLiveBKScenes(const std::string& md5, int enabled, int undoToken=0);
int CoreLiveBKScenes(); // -1 outside a supported offline Banjo session.
int CoreSetLiveInterpolationFPS(const std::string& md5, int rate, int undoToken=0);
// -2 unavailable in this build/session, -1 unlimited, 0 off, otherwise 60 or 120.
int CoreLiveInterpolationFPS();
// Valid only while the current game is attached.
rmgxr_read_frames CoreFrameStatsReader();

enum class CoreEmulationState
{
    Stopped = 1,
    Running,
    Paused
};

// starts emulation with given ROM
bool CoreStartEmulation(std::filesystem::path n64rom, std::filesystem::path n64ddrom, std::string address = "", int port = -1, int player = -1);

// stops emulation
bool CoreStopEmulation(void);

// pauses emulation
bool CorePauseEmulation(void);

// resumes emulation
bool CoreResumeEmulation(void);

// resets emulation
bool CoreResetEmulation(bool hard);

// returns whether emulation is running
bool CoreIsEmulationRunning(void);

// returns whether emulation is paused
bool CoreIsEmulationPaused(void);

#endif // CORE_EMULATION_HPP
