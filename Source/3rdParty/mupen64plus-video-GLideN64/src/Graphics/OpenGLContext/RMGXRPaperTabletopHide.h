#pragma once

#include "RMGXRCameraModes.h"
#include "RMGXRPaperRoomCamera.h"

namespace rmgxr::paper_tabletop {

// US gWorldNpcList, Npc and kmr_20/npc_intro.c. Parakarry is left at
// fixed endpoints before and after delivery. His shadow stays at ground
// level, and his wings use separate animated matrices.
struct MailCarrier {
    static constexpr std::uint32_t WorldNpcList = 0x800a0990;
    bool present = false, parked = false;
    paper_dialogue::Position pos{};

    void Update(const paper_dialogue::Memory& ram)
    {
        const int mode = ram.Half(paper_dialogue::CurrentGameMode);
        // The destination IDs are already published during the outgoing fade.
        if (mode == RoomCamera::ChangeMap && ram.Half(RoomCamera::TransitionStage) < 2) return;
        *this = {};
        if (mode != RoomCamera::World && mode != RoomCamera::EnterWorld) return;
        constexpr auto status = RoomCamera::GameStatus;
        if (!RoomCamera::MarioHouseIntro(ram.Half(status+0x86), ram.Half(status+0x8c), ram.Half(status+0x8e))) return;
        for (unsigned i = 0; i < 64; ++i) {
            const auto npc = ram.Word(WorldNpcList + i*4);
            if (!ram.Contains(npc,0xa5) || !ram.Word(npc) || ram.Byte(npc+0xa4) != 0) continue;
            pos = {ram.Float(npc+0x38), ram.Float(npc+0x3c), ram.Float(npc+0x40)};
            for (float v : pos) if (!std::isfinite(v)) return;
            present = true;
            // NpcFlyTo writes its exact destination on completion.
            parked = pos == paper_dialogue::Position{720,220,-150} ||
                     pos == paper_dialogue::Position{360,260,60};
            return;
        }
    }

    bool Matches(bool shadow, const float* translation) const
    {
        if (!present || !translation) return false;
        const float radius = shadow ? 1.f : 22.f;
        return std::abs(translation[0]-pos[0]) <= radius &&
               std::abs(translation[2]-pos[2]) <= radius &&
               (shadow || std::abs(translation[1]-pos[1]) <= 40.f);
    }
};

// The single pipeline-scope Hide rule from PAPER_MARIO.rmgxr-hunter.csv.
// Keep it transient so changing cameras never toggles or saves the user's profile.
struct CameraPolicy {
    static constexpr std::uint64_t BlackPanel = 0x00b11654ed68cf48ULL;
    bool active = false;
    bool reported = false;
    bool hybrid = false;
    RoomCamera room;
    MailCarrier carrier;

    bool Select(unsigned cameraMode, std::uint64_t rom)
    {
        const bool next = IsTabletop(cameraMode) && rom == paper_dialogue::UsRom;
        const bool nextHybrid = next && cameraMode == Hybrid;
        const bool changed = next != active || nextHybrid != hybrid;
        if (changed) {
            reported = false;
            room = {};
            carrier = {};
        }
        active = next;
        hybrid = nextHybrid;
        return changed;
    }

    bool Hide(std::uint64_t pipeline, bool manualOverride = false) const
    {
        return active && !manualOverride && pipeline == BlackPanel;
    }
};

inline CameraPolicy camera;

} // namespace rmgxr::paper_tabletop
