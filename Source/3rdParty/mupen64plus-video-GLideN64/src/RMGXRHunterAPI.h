#pragma once

#include <cstdint>

#if defined(_WIN32)
#define RMGXR_HUNTER_EXPORT extern "C" __declspec(dllexport)
#define RMGXR_HUNTER_CALL __cdecl
#else
#define RMGXR_HUNTER_EXPORT extern "C" __attribute__((visibility("default")))
#define RMGXR_HUNTER_CALL
#endif

// 0.7A.5.1: fixes the 0.7A.5 route-enum regression that accidentally
// suppressed ordinary triangle/line draws. Headlocked mirroring is now armed
// only at Material or Element scope; Pipeline Headlocked overrides remain
// staged. A Panic Reset command clears every live override immediately.
constexpr std::uint32_t RMGXR_HUNTER_API_VERSION = 0x00010602U;
constexpr std::uint32_t RMGXR_HUNTER_MAX_LABEL = 32U;

enum RMGXRHunterFilter : std::uint32_t
{
    RMGXR_HUNTER_FILTER_HUD = 0,
    RMGXR_HUNTER_FILTER_BACKGROUND = 1,
    RMGXR_HUNTER_FILTER_WORLD = 2,
    RMGXR_HUNTER_FILTER_UNKNOWN = 3,
    RMGXR_HUNTER_FILTER_ALL = 4
};

enum RMGXRHunterScope : std::uint32_t
{
    RMGXR_HUNTER_SCOPE_PIPELINE = 0,
    RMGXR_HUNTER_SCOPE_MATERIAL = 1,
    RMGXR_HUNTER_SCOPE_ELEMENT = 2
};

enum RMGXRHunterRenderMode : std::uint32_t
{
    RMGXR_HUNTER_RENDER_DEFAULT_WORLD = 0,
    RMGXR_HUNTER_RENDER_HEADLOCKED_HUD = 1,
    RMGXR_HUNTER_RENDER_WORLD_LOCKED_SCREEN = 2,
    RMGXR_HUNTER_RENDER_FULLSCREEN = 3,
    RMGXR_HUNTER_RENDER_MONO = 4,
    RMGXR_HUNTER_RENDER_FAR_BACKGROUND = 5,
    RMGXR_HUNTER_RENDER_SKIP = 6,
    RMGXR_HUNTER_RENDER_CUSTOM_DEPTH = 7,
    RMGXR_HUNTER_RENDER_MANUAL_HUD = 8,
    RMGXR_HUNTER_RENDER_MANUAL_WORLD = 9,
    RMGXR_HUNTER_RENDER_MANUAL_BACKGROUND = 10
};

// Internal drawer action. HEADLOCKED_HUD is retained for ABI/source history;
// current addRecord never returns it. Native Direct Eyes does not run the
// archived mirror callback. Manual classes use a scoped live draw context;
// this enum still carries only DEFAULT and SKIP.
enum RMGXRHunterDrawRoute : std::uint32_t
{
    RMGXR_HUNTER_DRAW_DEFAULT = 0,
    RMGXR_HUNTER_DRAW_SKIP = 1,
    RMGXR_HUNTER_DRAW_HEADLOCKED_HUD = 2
};

enum RMGXRHunterCommand : std::uint32_t
{
    RMGXR_HUNTER_COMMAND_SET_ENABLED = 0,
    RMGXR_HUNTER_COMMAND_PREVIOUS = 1,
    RMGXR_HUNTER_COMMAND_NEXT = 2,
    RMGXR_HUNTER_COMMAND_SET_FILTER = 3,
    RMGXR_HUNTER_COMMAND_SET_BLINK = 4,
    RMGXR_HUNTER_COMMAND_SET_ISOLATE = 5,
    RMGXR_HUNTER_COMMAND_SELECT_INDEX = 6,
    RMGXR_HUNTER_COMMAND_REFRESH = 7,
    RMGXR_HUNTER_COMMAND_SET_SCOPE = 8,
    RMGXR_HUNTER_COMMAND_SET_RENDER_MODE = 9,
    RMGXR_HUNTER_COMMAND_RESET_OVERRIDE = 10,
    RMGXR_HUNTER_COMMAND_SET_DISTANCE = 11,
    RMGXR_HUNTER_COMMAND_SET_SCALE = 12,
    RMGXR_HUNTER_COMMAND_SET_OFFSET_X = 13,
    RMGXR_HUNTER_COMMAND_SET_OFFSET_Y = 14,
    RMGXR_HUNTER_COMMAND_SET_OPACITY = 15,
    RMGXR_HUNTER_COMMAND_SAVE_PROFILE = 16,
    RMGXR_HUNTER_COMMAND_RELOAD_PROFILE = 17,
    RMGXR_HUNTER_COMMAND_PANIC_RESET = 18,
    // value=0: ordinary source capture; value=2..64: bounded full-geometry burst.
    RMGXR_HUNTER_COMMAND_CAPTURE_TRACE = 19,
    RMGXR_HUNTER_COMMAND_SET_PROFILE_ENABLED = 20,
    RMGXR_HUNTER_COMMAND_SELECT_KEY = 21,
    RMGXR_HUNTER_COMMAND_FREEZE_LIST = 22,
    RMGXR_HUNTER_COMMAND_SET_COLOR = 24,
    RMGXR_HUNTER_COMMAND_SET_HIDE_SELECTED = 25,
    // Preview effect above bit 23, RGB color in the low 24 bits.
    RMGXR_HUNTER_COMMAND_SET_PREVIEW_EFFECT = 26
};

enum RMGXRHunterPreviewEffect : std::uint32_t
{
    RMGXR_HUNTER_PREVIEW_OFF = 0,
    RMGXR_HUNTER_PREVIEW_HIDE,
    RMGXR_HUNTER_PREVIEW_FLASH,
    RMGXR_HUNTER_PREVIEW_COLOR
};

struct RMGXRHunterState
{
    std::uint32_t structSize;
    std::uint32_t apiVersion;
    std::uint32_t sessionActive;
    std::uint32_t hunterEnabled;
    std::uint32_t blinkEnabled;
    std::uint32_t isolateEnabled;
    std::uint32_t filter;
    std::uint32_t scope;
    std::uint32_t frameIndex;
    std::uint32_t candidateCount;
    std::uint32_t selectedIndex;
    std::uint32_t selectedRenderMode;
    std::uint32_t selectedOverridePresent;
    std::uint32_t profileDirty;
    std::uint32_t selectedModeIsLive;
    std::uint64_t selectedKey;
    std::uint64_t selectedElementId;
    float distance;
    float scale;
    float offsetX;
    float offsetY;
    float opacity;
    std::uint32_t profileEnabled;
    std::uint32_t profileRuleCount;
    std::uint32_t profileRevision;
    char gameName[64];
    char profilePath[1024];
    char profileMessage[256];
};

struct RMGXRHunterCandidate
{
    std::uint32_t structSize;
    std::uint32_t index;
    std::uint32_t scope;
    std::uint32_t renderMode;
    std::uint32_t overridePresent;
    std::uint32_t modeIsLive;
    std::uint64_t key;
    std::uint64_t elementId;
    std::uint64_t pipelineId;
    std::uint64_t materialId;
    std::uint32_t framesSeen;
    std::uint32_t ageFrames;
    std::uint64_t draws;
    float confidence;
    float minX;
    float minY;
    float maxX;
    float maxY;
    float centreX;
    float centreY;
    float averageArea;
    char className[RMGXR_HUNTER_MAX_LABEL];
    char primitiveName[RMGXR_HUNTER_MAX_LABEL];
    char targetName[RMGXR_HUNTER_MAX_LABEL];
};

// Snapshot published at GLideN64 frame end. texture is a shared OpenGL texture
// name from the current context; RMG reads it before the desktop buffer swap.
// valid is false when no eligible head-locked rectangle was mirrored during
// that frame.
struct RMGXRHunterOverlayFrame
{
    std::uint32_t structSize;
    std::uint32_t apiVersion;
    std::uint32_t valid;
    std::uint32_t frameIndex;
    std::uint32_t texture;
    std::uint32_t width;
    std::uint32_t height;
    std::uint32_t renderMode;
    std::uint32_t scope;
    std::uint64_t key;
    float distance;
    float scale;
    float offsetX;
    float offsetY;
    float opacity;
};

// 0.9D: element-level mask feed for the OpenXR HUD layer. Unlike the Hunter
// candidate list, this feed is always expanded to real Elements after resolving
// Element > Material > Pipeline overrides. A Pipeline Headlocked override can
// therefore publish every eligible HUD element that belongs to that pipeline.
struct RMGXRHunterMaskElement
{
    std::uint32_t structSize;
    std::uint32_t scope;
    std::uint32_t ageFrames;
    std::uint32_t reserved;
    std::uint64_t key;
    std::uint64_t elementId;
    std::uint64_t pipelineId;
    std::uint64_t materialId;
    float confidence;
    float minX;
    float minY;
    float maxX;
    float maxY;
    float distance;
    float scale;
    float offsetX;
    float offsetY;
    float opacity;
    char className[RMGXR_HUNTER_MAX_LABEL];
    char primitiveName[RMGXR_HUNTER_MAX_LABEL];
    char targetName[RMGXR_HUNTER_MAX_LABEL];
};

using RMGXRHunterGetStateFn = int (RMGXR_HUNTER_CALL*)(RMGXRHunterState* state);
using RMGXRHunterGetCandidateFn = int (RMGXR_HUNTER_CALL*)(std::uint32_t index, RMGXRHunterCandidate* candidate);
using RMGXRHunterGetOverlayFrameFn = int (RMGXR_HUNTER_CALL*)(RMGXRHunterOverlayFrame* frame);
using RMGXRHunterGetMaskElementCountFn = int (RMGXR_HUNTER_CALL*)(std::uint32_t* count);
using RMGXRHunterGetMaskElementFn = int (RMGXR_HUNTER_CALL*)(std::uint32_t index, RMGXRHunterMaskElement* element);
using RMGXRHunterPreviewProfileFn = int (RMGXR_HUNTER_CALL*)(const char* gameName, const char* csv, std::uint32_t bytes, std::uint32_t dirty);
using RMGXRHunterCommandFn = int (RMGXR_HUNTER_CALL*)(std::uint32_t command, std::uint64_t value);
