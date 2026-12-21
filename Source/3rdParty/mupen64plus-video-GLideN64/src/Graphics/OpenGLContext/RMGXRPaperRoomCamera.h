#pragma once
#include "RMGXRNativeCameraMath.h"
#include "RMGXRPaperDialogue.h"

namespace rmgxr::paper_tabletop {

// Neutral wide battle camera, measured at the idle pose in kmr, nok and
// arn. The first draw may still be a field frame, a transition quad or
// a close-up of the attacker. None of those should place the stage.
inline constexpr camera::Matrix BattleView{
    1, 0, 0, 0,
    0, .990257f, .139253f, 0,
    0, -.139253f, .990257f, 0,
    0, -59.41833f, -508.34827f, 1
};

// Paper Mario US rev 0, pmret/papermario: GameStatus, Camera, PlayerStatus,
// state_map_transitions.c and world/script_api/rooms.c. All reads are local
// to the emulator. The original game continues running its own camera.
struct RoomCamera {
    static constexpr std::uint32_t GameStatus = 0x80074024, TransitionStage = 0x800a0944;
    static constexpr std::uint32_t WorldCamera = 0x800b1d80;
    static constexpr std::uint32_t EntityHideMode = 0x80151310;
    static constexpr int World = 4, ChangeMap = 5, EnterWorld = 7;
    enum class Phase { Initial, Leaving, Arriving, Opening, Settling, Locked };
    static constexpr bool MarioHouseIntro(int area, int map, int entry) {
        return area == 0 && map == 11 && entry == 0; // kmr_20, EVS_Scene_BeginGame
    }
    Phase phase = Phase::Initial;
    int area = -1, map = -1, entry = -1;
    bool doorPan = false, inside = false, world = false;
    bool scripted = false, steering = false, interpolating = false;
    bool targeting = false, cutaway = false, hadScriptedTarget = false;
    paper_dialogue::Position target{};
    unsigned samples = 0, freeSamples = 0, stable = 0;
    camera::Matrix candidate{};

    // PanToTarget can start well after input was disabled, even after the
    // player walked around. Track the event camera's movePos, not the live
    // view (which also moves when Mario walks or talks to someone).
    bool BeginCutaway(const paper_dialogue::Memory& ram)
    {
        const bool wasTargeting = targeting;
        targeting = ram.Half(WorldCamera + 0x504) != 0;
        if (!targeting) return false;
        const auto previous = target;
        for (unsigned i = 0; i < 3; ++i)
            target[i] = ram.Float(WorldCamera + 0x4b0 + 4*i);
        if (phase != Phase::Locked || !scripted || (wasTargeting && target == previous))
            return false;
        // A camera reset targeting Mario himself (including rounded game
        // coordinates) or a close interaction must keep the tabletop still.
        float distance2 = 0;
        for (unsigned i = 0; i < 3; ++i) {
            const float d = target[i] - ram.Float(paper_dialogue::PlayerStatus + 0x28 + 4*i);
            distance2 += d*d;
        }
        return std::isfinite(distance2) && distance2 > 32.f * 32.f;
    }

    // Called for both metadata and draw requests. Release the old lock once,
    // only when the new room becomes visible. GotoMap writes IDs BEFORE fading out.
    bool Update(const paper_dialogue::Memory& ram)
    {
        using namespace paper_dialogue;
        world = false;
        if (!ram.Contains(EntityHideMode, 4)) return false;
        const int mode = ram.Half(CurrentGameMode);
        const bool change = mode == ChangeMap || mode == EnterWorld;
        if (change && ram.Half(TransitionStage) != (mode == ChangeMap ? 4 : 2)) {
            phase = Phase::Leaving;
            doorPan = false;
            return false;
        }
        if (!change && mode != World) return false; // pause, battles and menus

        const int nextArea = ram.Half(GameStatus + 0x86);
        const int nextMap = ram.Half(GameStatus + 0x8c);
        const int nextEntry = ram.Half(GameStatus + 0x8e);
        const bool changed = area != nextArea || map != nextMap || entry != nextEntry;
        area = nextArea;
        map = nextMap;
        entry = nextEntry;
        world = mode == World;
        scripted = (ram.Word(PlayerStatus) & 0x2000u) != 0;
        // Same-map interiors run EVS_EnterRoom_MoveCam/ExitRoom_MoveCam:
        // Float(1.796) encoded in the game's 1/1024 event units for ten ticks.
        const bool pan = world && scripted && ram.Float(WorldCamera + 0x490) == 1840.f / 1024.f;
        // A state loaded inside a building may skip the entire pan. The
        // door script changes entity visibility 0 -> 1 -> 2 on entry, 0 on exit.
        const auto visibility = ram.Word(EntityHideMode);
        const bool crossed = world && visibility <= 2 && inside != (visibility != 0);
        if (world && visibility <= 2) inside = visibility != 0;
        const bool roomStart = changed || phase == Phase::Leaving ||
            (change && phase != Phase::Arriving) || (pan && !doorPan) ||
            (crossed && phase == Phase::Locked);
        const bool newShot = world && BeginCutaway(ram);
        const bool start = roomStart || newShot;
        doorPan = pan;
        if (start) {
            cutaway = newShot && !roomStart;
            hadScriptedTarget = false;
            samples = freeSamples = stable = 0;
            phase = change ? Phase::Arriving : Phase::Settling;
        }
        if (world && phase == Phase::Arriving) phase = Phase::Settling;
        // The opening is one uninterrupted cutscene. The exterior zoom, cut
        // inside and tether to Luigi all share the same map and entry.
        // Other visits to this house keep normal locking.
        if (world && MarioHouseIntro(area, map, entry)) phase = Phase::Opening;
        if (phase == Phase::Settling) {
            const float progress = ram.Float(WorldCamera + 0x484);
            steering = ram.Byte(GameStatus + 0x40) || ram.Byte(GameStatus + 0x44);
            // Both a room intro and an in-room shot can start a new follow
            // interpolation as the game hands input back. Freeze before the
            // first step, but never interrupt the actual event camera.
            if (scripted && targeting) hadScriptedTarget = true;
            const bool resuming = hadScriptedTarget && !scripted && !targeting && steering;
            interpolating = progress > 0 && progress < 1 && !resuming;
        }
        return start;
    }

    // The first controllable frame can already include one step of movement.
    // Use the last steady view before that step, if the door pan has finished.
    bool HoldOnInput() const
    {
        // After a cut back to gameplay, even one controllable frame can
        // be the only clean view before the stick moves Mario.
        const bool returned = hadScriptedTarget && !targeting && freeSamples != 0;
        return world && phase == Phase::Settling && !scripted && !interpolating &&
               steering && (stable >= 3 || returned);
    }

    // Called exactly once for a rendered frame with a trusted 3D root.
    // Do not count blank frames, headset refreshes, or individual draws.
    bool Accept(const camera::Matrix& view)
    {
        if (!world || phase != Phase::Settling) return false;
        ++samples;
        bool still = stable != 0;
        for (unsigned i = 0; still && i < 15; ++i)
            still = std::abs(view[i] - candidate[i]) <= (i < 12 ? .0005f : .25f);
        if (!still) {
            candidate = view;
            stable = 0;
        }
        stable = interpolating || doorPan ? 0 : stable + 1;
        // A long stationary shot can precede another pan or a hard cut.
        // Only the player-controlled camera is eligible for a time limit.
        if (scripted) {
            freeSamples = 0;
            return false;
        }
        ++freeSamples;
        const bool settled = !interpolating && (steering || stable >= 3);
        const bool animatedGameplay = freeSamples >= 18 && (!interpolating || steering);
        if (!settled && !animatedGameplay) return false;
        phase = Phase::Locked;
        return true;
    }
};
} // namespace rmgxr::paper_tabletop
