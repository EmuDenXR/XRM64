#include "RMGXRCaptureFile.h"
#include "RMGXRElementTracker.h"
#include "RMGXRPerfTiming.h"
#include "RMGXRShaderFamily.h"
#include "RMGXRTrackerStorage.h"
#include "RMGXRHunterProfile.h"
#include "RMGXRHunterDraft.h"
#include <cstdio>
#include "RMGXRInspectorDiagnostics.h"
#include "Graphics/OpenGLContext/RMGXRTelephotoFit.h"
#include "Graphics/OpenGLContext/RMGXRPaperTabletopHide.h"
#include "RMGXRTriangleEvidence.h"
#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRSurfaceUploadTrace.h"
#include "Graphics/OpenGLContext/RMGXRForcedProjection.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <ctime>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#ifdef OS_WINDOWS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include "GBI.h"
#include "Config.h"
#include "Log.h"
#include "Graphics/OpenGLContext/GLFunctions.h"
#include "Graphics/OpenGLContext/ThreadedOpenGl/opengl_Wrapper.h"
#include "N64.h"
#include "PluginAPI.h"
#include "RSP.h"
#include "Textures.h"
#include "VI.h"
#include "gDP.h"
#include "gSP.h"
#include "FrameBuffer.h"
#include "DepthBuffer.h"
#include "Graphics/OpenGLContext/CachedStereoPolicy.h"

extern "C" unsigned RMGXR_NativeStereo_CaptureComparison(const char*);
extern "C" int RMGXR_NativeStereo_GetDirectEyeStats(std::uint64_t*,std::uint64_t*,std::uint64_t*);

namespace rmgxr {
namespace {

constexpr std::uint64_t kFnvOffset = 1469598103934665603ULL;
constexpr std::uint64_t kFnvPrime = 1099511628211ULL;
constexpr std::uint32_t kSummaryFirstFrame = 60;
constexpr std::uint32_t kSummaryInterval = 300;
constexpr std::size_t kSummaryCandidateCount = 10;
constexpr float kBoundsEpsilon = 1.0e-6f;

inline void hashBytes(std::uint64_t& hash, const void* data, std::size_t size)
{
    const auto* bytes = static_cast<const unsigned char*>(data);
    for (std::size_t i = 0; i < size; ++i) {
        hash ^= bytes[i];
        hash *= kFnvPrime;
    }
}

template <typename T>
inline void hashValue(std::uint64_t& hash, const T& value)
{
    hashBytes(hash, &value, sizeof(value));
}

inline float clamp01(float value)
{
    return std::max(0.0f, std::min(1.0f, value));
}

inline float safeVariance(double sum, double sumSquares, std::uint64_t count)
{
    if (count < 2)
        return 0.0f;
    const double mean = sum / static_cast<double>(count);
    return static_cast<float>(std::max(0.0, sumSquares / static_cast<double>(count) - mean * mean));
}

struct Bounds
{
    float minX = 1.0f;
    float minY = 1.0f;
    float maxX = 0.0f;
    float maxY = 0.0f;
    bool valid = false;

    void addNormalised(float x, float y)
    {
        if (!std::isfinite(x) || !std::isfinite(y))
            return;
        const float sx = clamp01(x);
        const float sy = clamp01(y);
        minX = std::min(minX, sx);
        minY = std::min(minY, sy);
        maxX = std::max(maxX, sx);
        maxY = std::max(maxY, sy);
        valid = true;
    }

    void addClip(float x, float y, float w)
    {
        if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(w) || std::fabs(w) < kBoundsEpsilon)
            return;
        const float ndcX = x / w;
        const float ndcY = y / w;
        if (!std::isfinite(ndcX) || !std::isfinite(ndcY))
            return;
        addNormalised(ndcX * 0.5f + 0.5f, 0.5f - ndcY * 0.5f);
    }

    float width() const { return valid ? clamp01(maxX - minX) : 0.0f; }
    float height() const { return valid ? clamp01(maxY - minY) : 0.0f; }
    float area() const { return width() * height(); }
    float centreX() const { return valid ? 0.5f * (minX + maxX) : 0.5f; }
    float centreY() const { return valid ? 0.5f * (minY + maxY) : 0.5f; }
};

Bounds rectBounds(const RectVertex* vertices, std::uint32_t count)
{
    Bounds bounds;
    if (vertices == nullptr || count == 0)
        return bounds;

    float maxAbsX = 0.0f;
    float maxAbsY = 0.0f;
    for (std::uint32_t i = 0; i < count; ++i) {
        maxAbsX = std::max(maxAbsX, std::fabs(vertices[i].x));
        maxAbsY = std::max(maxAbsY, std::fabs(vertices[i].y));
    }

    // GLideN64 has two rectangle coordinate paths:
    //  * copy/post-process rectangles are already in NDC [-1, 1]
    //  * N64 fill/texture rectangles are in native framebuffer pixels
    const bool ndcCoordinates = maxAbsX <= 2.5f && maxAbsY <= 2.5f;
    const float framebufferWidth = static_cast<float>(std::max(1U,
        gDP.colorImage.width != 0 ? gDP.colorImage.width : (VI.width != 0 ? VI.width : 320U)));
    const std::uint32_t fallbackHeight = VI.height != 0 ? VI.height :
        (gDP.colorImage.height != 0 ? gDP.colorImage.height : std::max(1U, static_cast<std::uint32_t>(framebufferWidth * 0.75f)));
    const float framebufferHeight = static_cast<float>(std::max(1U,
        gDP.colorImage.height != 0 ? gDP.colorImage.height : fallbackHeight));

    for (std::uint32_t i = 0; i < count; ++i) {
        if (ndcCoordinates) {
            bounds.addNormalised(vertices[i].x * 0.5f + 0.5f, vertices[i].y * 0.5f + 0.5f);
        } else {
            bounds.addNormalised(vertices[i].x / framebufferWidth, vertices[i].y / framebufferHeight);
        }
    }
    return bounds;
}

enum class PrimitiveKind : std::uint8_t
{
    Triangles,
    Rect,
    TexRect,
    Line
};

enum class AutoClass : std::uint8_t
{
    World,
    HUD,
    FarBackground,
    FullscreenPass,
    Unknown
};

enum class TargetRole : std::uint8_t
{
    Unknown,
    Present,
    MainSized,
    Offscreen
};

enum class HunterFilter : std::uint8_t
{
    HUD,
    Background,
    World,
    Unknown,
    All
};

const char* primitiveName(PrimitiveKind kind)
{
    switch (kind) {
    case PrimitiveKind::Triangles: return "triangles";
    case PrimitiveKind::Rect: return "rect";
    case PrimitiveKind::TexRect: return "texrect";
    case PrimitiveKind::Line: return "line";
    }
    return "unknown";
}

const char* className(AutoClass autoClass)
{
    switch (autoClass) {
    case AutoClass::World: return "world";
    case AutoClass::HUD: return "hud";
    case AutoClass::FarBackground: return "far-background";
    case AutoClass::FullscreenPass: return "fullscreen-pass";
    case AutoClass::Unknown: return "unknown";
    }
    return "unknown";
}

const char* targetRoleName(TargetRole role)
{
    switch (role) {
    case TargetRole::Present: return "present";
    case TargetRole::MainSized: return "main-sized";
    case TargetRole::Offscreen: return "offscreen";
    case TargetRole::Unknown: return "unknown";
    }
    return "unknown";
}

const char* hunterFilterName(HunterFilter filter)
{
    switch (filter) {
    case HunterFilter::HUD: return "hud";
    case HunterFilter::Background: return "background";
    case HunterFilter::World: return "world";
    case HunterFilter::Unknown: return "unknown";
    case HunterFilter::All: return "all";
    }
    return "all";
}

const char* hunterScopeName(std::uint32_t scope)
{
    switch (scope) {
    case RMGXR_HUNTER_SCOPE_PIPELINE: return "pipeline";
    case RMGXR_HUNTER_SCOPE_MATERIAL: return "material";
    case RMGXR_HUNTER_SCOPE_ELEMENT: return "element";
    }
    return "pipeline";
}

const char* renderModeName(std::uint32_t mode)
{
    switch (mode) {
    case RMGXR_HUNTER_RENDER_DEFAULT_WORLD: return "default-world";
    case RMGXR_HUNTER_RENDER_HEADLOCKED_HUD: return "headlocked-hud";
    case RMGXR_HUNTER_RENDER_WORLD_LOCKED_SCREEN: return "world-locked-screen";
    case RMGXR_HUNTER_RENDER_FULLSCREEN: return "fullscreen";
    case RMGXR_HUNTER_RENDER_MONO: return "mono";
    case RMGXR_HUNTER_RENDER_FAR_BACKGROUND: return "far-background";
    case RMGXR_HUNTER_RENDER_SKIP: return "skip";
    case RMGXR_HUNTER_RENDER_CUSTOM_DEPTH: return "custom-depth";
    }
    return "default-world";
}

bool primitiveEligibleForHeadlockedMirror(PrimitiveKind kind)
{
    return kind == PrimitiveKind::Rect || kind == PrimitiveKind::TexRect;
}

bool renderModeIsLive(std::uint32_t mode, PrimitiveKind kind, std::uint32_t scope)
{
    (void)kind;
    (void)scope;
    // 0.9A mask-only Headlocked tag: Headlocked HUD is persisted and
    // published to OpenXR, but never changes or replays the GLideN64 draw.
    return mode == RMGXR_HUNTER_RENDER_SKIP || manual_draw::ManualClass(mode);
}

float decodeCommandFloat(std::uint64_t value)
{
    const std::uint32_t bits = static_cast<std::uint32_t>(value & 0xFFFFFFFFULL);
    float result = 0.0f;
    static_assert(sizeof(result) == sizeof(bits), "float command ABI requires 32-bit float");
    std::memcpy(&result, &bits, sizeof(result));
    return std::isfinite(result)?result:0.f;
}

void copyHunterLabel(char* destination, std::size_t capacity, const char* source)
{
    if (destination == nullptr || capacity == 0)
        return;
    const char* safeSource = source != nullptr ? source : "";
    std::strncpy(destination, safeSource, capacity - 1U);
    destination[capacity - 1U] = '\0';
}

struct TileState
{
    std::uint32_t address = 0;
    std::uint32_t tmem = 0;
    std::uint32_t format = 0;
    std::uint32_t size = 0;
    std::uint32_t line = 0;
    std::uint32_t palette = 0;
    std::uint32_t cmt = 0;
    std::uint32_t cms = 0;
    std::uint32_t maskt = 0;
    std::uint32_t masks = 0;
    std::uint32_t shiftt = 0;
    std::uint32_t shifts = 0;
    std::uint32_t uls = 0;
    std::uint32_t ult = 0;
    std::uint32_t lrs = 0;
    std::uint32_t lrt = 0;
    std::uint16_t loadWidth = 0;
    std::uint16_t loadHeight = 0;
};

struct SignatureState
{
    // Observed descriptor evidence only; never part of stable identity hashes.
    rmgxr::raster_panorama::Command rasterCommand{};
    std::array<float,4> rasterRect{};
    std::uint32_t xrFlags = 0;
    std::uint32_t preclipRoute = 0;
    PrimitiveKind kind = PrimitiveKind::Triangles;
    TargetRole targetRole = TargetRole::Unknown;
    std::uint64_t combinerMux = 0;
    std::uint64_t otherMode = 0;
    std::uint32_t geometryMode = 0;

    // Diagnostic addresses. They are intentionally excluded from pipeline_id.
    std::uint32_t colourImageAddress = 0;
    std::uint32_t depthImageAddress = 0;
    std::uint32_t textureImageAddress = 0;

    std::uint32_t colourImageFormat = 0;
    std::uint32_t colourImageSize = 0;
    std::uint32_t colourImageWidth = 0;
    std::uint32_t colourImageHeight = 0;
    std::uint32_t textureImageFormat = 0;
    std::uint32_t textureImageSize = 0;
    std::uint32_t textureImageWidth = 0;

    TileState tiles[2];

    std::uint8_t usedTileMask = 0; // Capture-only; old Hunter identities are unchanged.
    std::uint8_t usesTexture = 0;
    std::uint8_t usesShade = 0;
    std::uint8_t texrect = 0;
    std::uint8_t depthCompare = 0;
    std::uint8_t depthUpdate = 0;
};

void hashTileDescriptor(std::uint64_t& hash, const TileState& tile, bool includeAddress)
{
    if (includeAddress)
        hashValue(hash, tile.address);
    hashValue(hash, tile.tmem);
    hashValue(hash, tile.format);
    hashValue(hash, tile.size);
    hashValue(hash, tile.line);
    hashValue(hash, tile.palette);
    hashValue(hash, tile.cmt);
    hashValue(hash, tile.cms);
    hashValue(hash, tile.maskt);
    hashValue(hash, tile.masks);
    hashValue(hash, tile.shiftt);
    hashValue(hash, tile.shifts);
    hashValue(hash, tile.uls);
    hashValue(hash, tile.ult);
    hashValue(hash, tile.lrs);
    hashValue(hash, tile.lrt);
    hashValue(hash, tile.loadWidth);
    hashValue(hash, tile.loadHeight);
}

shader_family::Evidence captureFamilyEvidence(const SignatureState&state,const inspector::TriangleEvidence*triangle){
 shader_family::Evidence f;f.primitive=static_cast<shader_family::Primitive>(state.kind);
 f.target=state.colourImageAddress&&state.colourImageAddress==state.depthImageAddress?shader_family::Target::Depth:
     VI.width>=64&&state.colourImageWidth==VI.width?shader_family::Target::MainColor:
     state.colourImageWidth?shader_family::Target::AuxiliaryColor:shader_family::Target::Unknown;
 f.combiner=state.combinerMux;f.otherMode=state.otherMode;f.geometry=state.geometryMode;
 f.cycle=gDP.otherMode.cycleType;f.textured=state.usesTexture;f.shade=state.usesShade;f.depthCompare=state.depthCompare;f.depthUpdate=state.depthUpdate;
 f.primitiveDepth=gDP.otherMode.depthSource==G_ZS_PRIM;f.internalResolve=(state.xrFlags&1U)!=0;
 f.source=f.textured?shader_family::Source::Unknown:shader_family::Source::None;
 bool first=true;
 for(unsigned tile=0;tile<2;++tile)if(f.textured&&(state.usedTileMask&(1U<<tile))){
  const auto*t=gSP.textureTile[tile];auto origin=shader_family::Source::Unknown;
  if(t&&t->textureMode==TEXTUREMODE_NORMAL)origin=shader_family::Source::Texture;
  else if(t&&(t->textureMode==TEXTUREMODE_FRAMEBUFFER||t->textureMode==TEXTUREMODE_FRAMEBUFFER_BG)){
   const auto*image=frameBufferList().findBuffer(t->frameBufferAddress);if(image)origin=image->m_isDepthBuffer?shader_family::Source::DepthImage:shader_family::Source::ColorImage;
  }
  if(first){f.source=origin;first=false;}else if(f.source!=origin)f.source=shader_family::Source::Mixed;
 }
 if(state.kind==PrimitiveKind::Rect||state.kind==PrimitiveKind::TexRect)f.position=shader_family::Position::ScreenXY;
 else if(triangle&&triangle->supported&&!triangle->nonfinite&&triangle->references){
  f.position=triangle->xyModified==0&&triangle->zModified==0?shader_family::Position::Clip:
   triangle->xyModified==triangle->references&&triangle->zModified==0?shader_family::Position::ScreenXY:
   triangle->xyModified==triangle->references&&triangle->zModified==triangle->references?shader_family::Position::ScreenXYZ:shader_family::Position::Mixed;
 }
 // Projection is irrelevant to rectangle families and excluded from their keys.
 if (state.kind==PrimitiveKind::Rect || state.kind==PrimitiveKind::TexRect) return f;
 camera::Matrix inverse{};
 f.projection=two_d::HomogeneousPixelOrtho(&gSP.matrix.projection[0][0],VI.width,VI.height)?shader_family::Projection::PixelOrtho:
     camera::InverseCameraProjection(&gSP.matrix.projection[0][0],inverse,true)?shader_family::Projection::Perspective:shader_family::Projection::Unknown;
 return f;
}

std::uint64_t makePipelineId(const SignatureState& state)
{
    std::uint64_t hash = kFnvOffset;
    hashValue(hash, state.kind);
    hashValue(hash, state.targetRole);
    hashValue(hash, state.combinerMux);
    hashValue(hash, state.otherMode);
    hashValue(hash, state.geometryMode);
    hashValue(hash, state.colourImageFormat);
    hashValue(hash, state.colourImageSize);
    hashValue(hash, state.colourImageWidth);
    hashValue(hash, state.colourImageHeight);
    hashValue(hash, state.usesTexture);
    hashValue(hash, state.usesShade);
    hashValue(hash, state.texrect);
    hashValue(hash, state.depthCompare);
    hashValue(hash, state.depthUpdate);
    return hash;
}

std::uint64_t makeMaterialId(const SignatureState& state, std::uint64_t pipelineId)
{
    std::uint64_t hash = pipelineId;
    hashValue(hash, state.textureImageFormat);
    hashValue(hash, state.textureImageSize);
    hashValue(hash, state.textureImageWidth);
    // Texture/tile addresses are useful material identities inside one ROM, but
    // rotating colour/depth framebuffer addresses never enter this ID.
    hashValue(hash, state.textureImageAddress);
    hashTileDescriptor(hash, state.tiles[0], true);
    hashTileDescriptor(hash, state.tiles[1], true);
    return hash;
}

std::uint16_t quantiseNormalised(float value)
{
    if (!std::isfinite(value))
        return 0xFFFFU;
    return static_cast<std::uint16_t>(std::lround(clamp01(value) * 127.0f));
}

std::uint64_t makeElementId(const SignatureState& state, const Bounds& bounds, std::uint64_t materialId)
{
    std::uint64_t hash = materialId;
    // Screen-space elements need position in their identity. World triangle
    // positions move every frame, so geometry deliberately stays material-based.
    if (state.kind == PrimitiveKind::Rect || state.kind == PrimitiveKind::TexRect || state.kind == PrimitiveKind::Line) {
        const std::uint16_t minX = bounds.valid ? quantiseNormalised(bounds.minX) : 0xFFFFU;
        const std::uint16_t minY = bounds.valid ? quantiseNormalised(bounds.minY) : 0xFFFFU;
        const std::uint16_t maxX = bounds.valid ? quantiseNormalised(bounds.maxX) : 0xFFFFU;
        const std::uint16_t maxY = bounds.valid ? quantiseNormalised(bounds.maxY) : 0xFFFFU;
        hashValue(hash, minX);
        hashValue(hash, minY);
        hashValue(hash, maxX);
        hashValue(hash, maxY);
    }
    return hash;
}

std::uint64_t makeRawSignature(const SignatureState& state, std::uint64_t materialId)
{
    std::uint64_t hash = materialId;
    hashValue(hash, state.colourImageAddress);
    hashValue(hash, state.depthImageAddress);
    return hash;
}

TargetRole determineTargetRole()
{
    const std::uint32_t address = gDP.colorImage.address & 0x00FFFFFFU;
    if (REG.VI_ORIGIN != nullptr && address == (*REG.VI_ORIGIN & 0x00FFFFFFU))
        return TargetRole::Present;

    if (gDP.colorImage.width == 0)
        return TargetRole::Unknown;

    const std::uint32_t viWidth = VI.width != 0 ? VI.width : gDP.colorImage.width;
    const std::uint32_t viHeight = VI.height != 0 ? VI.height :
        (gDP.colorImage.height != 0 ? gDP.colorImage.height : std::max(1U, viWidth * 3U / 4U));
    const std::uint32_t colorHeight = gDP.colorImage.height != 0 ? gDP.colorImage.height : viHeight;
    const bool widthMatches = gDP.colorImage.width * 10U >= viWidth * 9U && gDP.colorImage.width * 10U <= viWidth * 11U;
    const bool heightMatches = colorHeight * 10U >= viHeight * 8U && colorHeight * 10U <= viHeight * 12U;
    return widthMatches && heightMatches ? TargetRole::MainSized : TargetRole::Offscreen;
}

SignatureState captureState(PrimitiveKind kind, const graphics::CombinerProgram* combiner, bool texrect, bool familyCapture=false)
{
    SignatureState state;
    state.kind = kind;
    state.targetRole = determineTargetRole();
    state.otherMode = gDP.otherMode._u64;
    if(familyCapture&&combiner)for(unsigned tile=0;tile<2;++tile)if(combiner->usesTile(tile))state.usedTileMask|=1U<<tile;
    state.geometryMode = gSP.geometryMode;
    state.colourImageAddress = gDP.colorImage.address;
    state.depthImageAddress = gDP.depthImageAddress;
    state.textureImageAddress = gDP.textureImage.address;
    state.colourImageFormat = gDP.colorImage.format;
    state.colourImageSize = gDP.colorImage.size;
    state.colourImageWidth = gDP.colorImage.width;
    state.colourImageHeight = gDP.colorImage.height;
    state.textureImageFormat = gDP.textureImage.format;
    state.textureImageSize = gDP.textureImage.size;
    state.textureImageWidth = gDP.textureImage.width;
    state.texrect = texrect ? 1U : 0U;
    state.depthCompare = gDP.otherMode.depthCompare ? 1U : 0U;
    state.depthUpdate = gDP.otherMode.depthUpdate ? 1U : 0U;

    if (combiner != nullptr) {
        state.combinerMux = combiner->getKey().getMux();
        state.usesTexture = combiner->usesTexture() ? 1U : 0U;
        state.usesShade = combiner->usesShade() ? 1U : 0U;
    }

    for (unsigned int index = 0; index < 2; ++index) {
        const gDPTile* tile = gSP.textureTile[index];
        if (tile == nullptr)
            continue;
        TileState& out = state.tiles[index];
        out.address = tile->imageAddress;
        out.tmem = tile->tmem;
        out.format = tile->format;
        out.size = tile->size;
        out.line = tile->line;
        out.palette = tile->palette;
        out.cmt = tile->cmt;
        out.cms = tile->cms;
        out.maskt = tile->maskt;
        out.masks = tile->masks;
        out.shiftt = tile->shiftt;
        out.shifts = tile->shifts;
        out.uls = tile->uls;
        out.ult = tile->ult;
        out.lrs = tile->lrs;
        out.lrt = tile->lrt;
        out.loadWidth = tile->loadWidth;
        out.loadHeight = tile->loadHeight;
    }

    return state;
}

bool hidePaperPanel(std::uint64_t pipeline, bool manualOverride = false)
{
    auto& camera = paper_tabletop::camera;
    if (!camera.Hide(pipeline, manualOverride)) return false;
    if (!camera.reported) {
        LOG(LOG_MINIMAL, "Paper Mario Tabletop auto-hide matched black panel %016llx",
            static_cast<unsigned long long>(pipeline));
        camera.reported = true;
    }
    return true;
}

std::string sanitiseFileComponent(const char* text, std::size_t maxLength)
{
    auto output = hunter_profile::ProfileStem(text, maxLength);
    if (output.empty())
        output = "unknown-rom";
    return output;
}

std::string timestampForFilename()
{
    const auto now = std::chrono::system_clock::now();
    const std::time_t time = std::chrono::system_clock::to_time_t(now);
    std::tm local{};
#ifdef OS_WINDOWS
    localtime_s(&local, &time);
#else
    localtime_r(&time, &local);
#endif
    std::ostringstream stream;
    stream << std::put_time(&local, "%Y%m%d-%H%M%S");
    return stream.str();
}

// 0.9D real-element mask feed. This deliberately lives outside the Hunter
// candidate scope so a Pipeline/Material override can be expanded back into
// its real constituent Elements for the OpenXR HUD layer.
std::mutex gHunterMaskFeedMutex;
std::vector<RMGXRHunterMaskElement> gPublishedHunterMaskElements;

} // namespace

struct ElementTracker::Impl
{
    std::uint64_t renderThreadProbeSequence = 0;
    std::uint32_t renderThreadProbeSuccesses = 0;
    std::uint32_t renderThreadProbeFailures = 0;

    void runRenderThreadBridgeProbe(const char* reason)
    {
        RMGXRRenderThreadProbeResult result{};
        const std::uint64_t sequence = ++renderThreadProbeSequence;
        const bool success = opengl::FunctionWrapper::wrRMGXRRenderThreadProbe(&result, sequence);
        if (success)
            ++renderThreadProbeSuccesses;
        else
            ++renderThreadProbeFailures;

        const bool separatedThreads = result.usedCommandQueue != 0U &&
            result.callerThreadIdHash != result.executionThreadIdHash;
        LOG(success ? LOG_MINIMAL : LOG_WARNING,
            "RMG XR Render-Thread Bridge 0.7A.8-R2: probe=%llu reason=%s result=%s dispatch=%s caller=%016llx executor=%016llx separated=%s gl-context=%s state-roundtrip=%s restored=%s depth-mask=%u->%u GL=\"%s\" program=%d draw-fbo=%d (controlled depth-mask mutation; no draw)",
            static_cast<unsigned long long>(result.sequence),
            reason != nullptr ? reason : "unspecified",
            success ? "PASS" : "FAIL",
            result.usedCommandQueue != 0U ? "command-queue" : "inline",
            static_cast<unsigned long long>(result.callerThreadIdHash),
            static_cast<unsigned long long>(result.executionThreadIdHash),
            separatedThreads ? "yes" : "no",
            result.glContextValid != 0U ? "valid" : "invalid",
            result.stateRoundTripAttempted != 0U ? "attempted" : "unavailable",
            result.stateRestored != 0U ? "yes" : "no",
            result.depthMaskBefore,
            result.depthMaskAfter,
            result.glVersion,
            result.currentProgram,
            result.drawFramebuffer);
    }

    Impl()
    {
        publishedHunterState.structSize = sizeof(RMGXRHunterState);
        publishedHunterState.apiVersion = RMGXR_HUNTER_API_VERSION;
        publishedOverlayFrame.structSize = sizeof(RMGXRHunterOverlayFrame);
        publishedOverlayFrame.apiVersion = RMGXR_HUNTER_API_VERSION;
    }

    struct FrameRecord
    {
        SignatureState state;
        std::uint64_t elementId = 0;
        std::uint64_t pipelineId = 0;
        std::uint64_t materialId = 0;
        std::uint64_t rawSignatureSample = 0;
        std::uint32_t draws = 0;
        std::uint64_t vertices = 0;
        std::uint32_t firstDrawIndex = std::numeric_limits<std::uint32_t>::max();
        std::uint32_t lastDrawIndex = 0;
        std::uint32_t validBoundsDraws = 0;
        double areaSum = 0.0;
        float maxArea = 0.0f;
        double minXSum = 0.0;
        double minYSum = 0.0;
        double maxXSum = 0.0;
        double maxYSum = 0.0;
        double centreXSum = 0.0;
        double centreYSum = 0.0;
        double centreXSquares = 0.0;
        double centreYSquares = 0.0;
        double widthSum = 0.0;
        double heightSum = 0.0;
        double widthSquares = 0.0;
        double heightSquares = 0.0;
    };

    struct GlobalRecord
    {
        std::size_t frameSlot = 0;
        SignatureState state;
        std::uint64_t elementId = 0;
        std::uint64_t pipelineId = 0;
        std::uint64_t materialId = 0;
        std::uint64_t rawSignatureSample = 0;
        std::uint64_t draws = 0;
        std::uint64_t vertices = 0;
        std::uint32_t framesSeen = 0;
        std::uint32_t lastSeenFrame = 0;
        std::uint64_t validBoundsDraws = 0;
        double areaSum = 0.0;
        float maxArea = 0.0f;
        double minXSum = 0.0;
        double minYSum = 0.0;
        double maxXSum = 0.0;
        double maxYSum = 0.0;
        double centreXSum = 0.0;
        double centreYSum = 0.0;
        double centreXSquares = 0.0;
        double centreYSquares = 0.0;
        double widthSum = 0.0;
        double heightSum = 0.0;
        double widthSquares = 0.0;
        double heightSquares = 0.0;
        double lateOrderSum = 0.0;
        std::array<std::uint32_t, 5> classVotes{{0, 0, 0, 0, 0}};
        double confidenceSum = 0.0;
        tracker_storage::Addresses colourTargets;
        tracker_storage::Addresses depthTargets;
        tracker_storage::Addresses textureSources;
        tracker_storage::Addresses tile0Sources;
        tracker_storage::Addresses tile1Sources;
    };

    struct HunterCandidateRef
    {
        std::uint64_t key = 0;
        std::uint64_t representativeElementId = 0;
    };

    struct OverrideKey
    {
        std::uint32_t scope = RMGXR_HUNTER_SCOPE_PIPELINE;
        std::uint64_t key = 0;

        bool operator==(const OverrideKey& other) const
        {
            return scope == other.scope && key == other.key;
        }
    };

    struct OverrideKeyHash
    {
        std::size_t operator()(const OverrideKey& value) const
        {
            std::uint64_t hash = kFnvOffset;
            hashValue(hash, value.scope);
            hashValue(hash, value.key);
            return static_cast<std::size_t>(hash);
        }
    };

    using RenderOverride = hunter_profile::Rule;
    bool freezeHunterList=true;
    bool profileEnabled=false;unsigned profileRevision=0;
    std::string activeProfilePath,activeGameName,profileMessage;

    bool enabled = false;
    bool sessionActive = false;
    std::uint32_t frameIndex = 0;
    std::uint32_t drawIndex = 0;
    std::uint64_t totalDraws = 0;
    inspector::FrameTrace trace;
    bool traceRoutePriority=false;
    bool traceRequested = false;
    inspector::SourceFrameSearch traceSearch;
    inspector::CaptureBurst traceBurst;
    bool commandGeometryBurst=false,commandBurstFirstPixels=false;
    bool fullTriangleTrace() const {
        static const bool geometry=[] {const char*p=std::getenv("RMG_XR_CAPTURE_GEOMETRY_BURST");return p&&p[0]=='1';}();
        return !traceBurst.Active()||commandGeometryBurst||geometry;
    }

    inspector::ReadyCaptureGate autoCapture;
    unsigned burstTriangles=0;bool readyFrameHasHud=false;
    tracker_storage::FrameRecords<GlobalRecord, FrameRecord> frameRecords;
    std::unordered_map<std::uint64_t, GlobalRecord> globalRecords;

    bool hunterEnabled = false;
    bool hunterBlink = false;
    bool hunterHideSelected = false;
    std::uint32_t hunterColor = 0;
    std::uint32_t hunterFlashTint = 0;
    std::uint64_t flashSelection = 0;
    std::chrono::steady_clock::time_point flashStart;
    std::chrono::steady_clock::time_point lastCandidateSnapshot;
    bool hunterIsolate = false;
    HunterFilter hunterFilter = HunterFilter::All;
    std::uint32_t hunterScope = RMGXR_HUNTER_SCOPE_PIPELINE;
    std::uint64_t selectedKey = 0;
    std::uint64_t selectedElementId = 0;
    std::size_t selectedCandidateIndex = 0;
    std::vector<HunterCandidateRef> hunterCandidates;
    std::unordered_map<OverrideKey, RenderOverride, OverrideKeyHash> overrides;
    bool profileDirty = false;

    // Transparent target used for live Headlocked HUD routing. It is created
    // lazily from the active viewport and shared with RMG through the OpenGL
    // texture name published by RMGXR_Hunter_GetOverlayFrame.
    GLuint overlayFramebuffer = 0;
    GLuint overlayTexture = 0;
    GLuint overlayDepthStencil = 0;
    std::uint32_t overlayWidth = 0;
    std::uint32_t overlayHeight = 0;
    bool overlayNeedsClear = true;
    bool overlayFrameHasDraws = false;
    bool overlayRouteParametersSet = false;
    bool routedDrawActive = false;
    GLint previousDrawFramebuffer = 0;
    GLint previousViewport[4] = {0, 0, 0, 0};
    GLint previousScissor[4] = {0, 0, 0, 0};
    GLboolean previousScissorEnabled = GL_FALSE;
    RMGXRHunterDrawRoute pendingDrawRoute = RMGXR_HUNTER_DRAW_DEFAULT;
    RenderOverride pendingDrawOverride{};
    OverrideKey pendingDrawOverrideKey{};
    RenderOverride overlayFrameOverride{};
    OverrideKey overlayFrameOverrideKey{};

    struct PendingHunterCommand
    {
        std::uint32_t command = 0;
        std::uint64_t value = 0;
        std::string expectedGame,profileText;
    };

    mutable std::mutex hunterBridgeMutex;
    std::deque<PendingHunterCommand> pendingHunterCommands;
    RMGXRHunterState publishedHunterState{};
    std::vector<RMGXRHunterCandidate> publishedHunterCandidates;
    RMGXRHunterOverlayFrame publishedOverlayFrame{};
#ifdef OS_WINDOWS
    bool keyHDown = false;
    bool keyLeftDown = false;
    bool keyRightDown = false;
    bool keyFDown = false;
    bool keyBDown = false;
    bool keyIDown = false;
#endif

    bool readEnabled() const
    {
        const char* value = std::getenv("RMG_XR_ELEMENT_CAPTURE");
        return value != nullptr && value[0] != '\0' && value[0] != '0';
    }

    void reset()
    {
        trace.Cancel();traceRequested=false;traceBurst.Reset();autoCapture.Reset();burstTriangles=0;readyFrameHasHud=false;inspector::CancelRoute();manual_draw::Cancel();
        renderThreadProbeSequence = 0;
        renderThreadProbeSuccesses = 0;
        renderThreadProbeFailures = 0;

        frameIndex = 0;
        drawIndex = 0;
        totalDraws = 0;
        frameRecords.clear();
        globalRecords.clear();
        frameRecords.reserve(512);
        globalRecords.reserve(512);
        hunterEnabled = false;
        hunterBlink = false;
        hunterHideSelected = false;
        hunterColor = 0;
        hunterFlashTint = 0;
        flashSelection = 0;
        hunterIsolate = false;
        hunterFilter = HunterFilter::All;
        hunterScope = RMGXR_HUNTER_SCOPE_PIPELINE;
        selectedKey = 0;
        selectedElementId = 0;
        selectedCandidateIndex = 0;
        hunterCandidates.clear();
        overrides.clear();
        profileDirty = false;profileEnabled=false;profileRevision=0;activeProfilePath.clear();activeGameName.clear();profileMessage.clear();
        overlayNeedsClear = true;
        overlayFrameHasDraws = false;
        overlayRouteParametersSet = false;
        routedDrawActive = false;
        pendingDrawRoute = RMGXR_HUNTER_DRAW_DEFAULT;
        pendingDrawOverride = RenderOverride{};
        pendingDrawOverrideKey = OverrideKey{};
        overlayFrameOverride = RenderOverride{};
        overlayFrameOverrideKey = OverrideKey{};
        {
            std::lock_guard<std::mutex> lock(hunterBridgeMutex);
            pendingHunterCommands.clear();
            publishedHunterCandidates.clear();
            publishedHunterState = {};
            publishedHunterState.structSize = sizeof(RMGXRHunterState);
            publishedHunterState.apiVersion = RMGXR_HUNTER_API_VERSION;
            publishedOverlayFrame = {};
            publishedOverlayFrame.structSize = sizeof(RMGXRHunterOverlayFrame);
            publishedOverlayFrame.apiVersion = RMGXR_HUNTER_API_VERSION;
        }
        {
            std::lock_guard<std::mutex> lock(gHunterMaskFeedMutex);
            gPublishedHunterMaskElements.clear();
        }
#ifdef OS_WINDOWS
        keyHDown = false;
        keyLeftDown = false;
        keyRightDown = false;
        keyFDown = false;
        keyBDown = false;
        keyIDown = false;
#endif
    }

    void destroyOverlayTarget()
    {
        if (routedDrawActive) {
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<GLuint>(previousDrawFramebuffer));
            glViewport(previousViewport[0], previousViewport[1],
                       previousViewport[2], previousViewport[3]);
            glScissor(previousScissor[0], previousScissor[1],
                      previousScissor[2], previousScissor[3]);
            if (previousScissorEnabled)
                glEnable(GL_SCISSOR_TEST);
            else
                glDisable(GL_SCISSOR_TEST);
            routedDrawActive = false;
        }
        if (overlayDepthStencil != 0) {
            glDeleteRenderbuffers(1, &overlayDepthStencil);
            overlayDepthStencil = 0;
        }
        if (overlayTexture != 0) {
            glDeleteTextures(1, &overlayTexture);
            overlayTexture = 0;
        }
        if (overlayFramebuffer != 0) {
            glDeleteFramebuffers(1, &overlayFramebuffer);
            overlayFramebuffer = 0;
        }
        overlayWidth = 0;
        overlayHeight = 0;
        overlayNeedsClear = true;
        overlayFrameHasDraws = false;
        overlayRouteParametersSet = false;
    }

    bool ensureOverlayTarget(std::uint32_t width, std::uint32_t height)
    {
        if (width == 0 || height == 0)
            return false;
        if (overlayFramebuffer != 0 && overlayTexture != 0 &&
            overlayWidth == width && overlayHeight == height)
            return true;

        destroyOverlayTarget();

        GLint previousActiveTexture = GL_TEXTURE0;
        GLint previousTexture = 0;
        GLint previousRenderbuffer = 0;
        GLint previousDrawFbo = 0;
        glGetIntegerv(GL_ACTIVE_TEXTURE, &previousActiveTexture);
        glActiveTexture(GL_TEXTURE0);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);
        glGetIntegerv(GL_RENDERBUFFER_BINDING, &previousRenderbuffer);
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previousDrawFbo);

        glGenTextures(1, &overlayTexture);
        glBindTexture(GL_TEXTURE_2D, overlayTexture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8,
                     static_cast<GLsizei>(width), static_cast<GLsizei>(height),
                     0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

        glGenRenderbuffers(1, &overlayDepthStencil);
        glBindRenderbuffer(GL_RENDERBUFFER, overlayDepthStencil);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8,
                              static_cast<GLsizei>(width), static_cast<GLsizei>(height));

        glGenFramebuffers(1, &overlayFramebuffer);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, overlayFramebuffer);
        glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_2D, overlayTexture, 0);
        glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT,
                                  GL_RENDERBUFFER, overlayDepthStencil);
        const GLenum drawBuffer = GL_COLOR_ATTACHMENT0;
        glDrawBuffers(1, &drawBuffer);
        const GLenum status = glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER);

        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<GLuint>(previousDrawFbo));
        glBindRenderbuffer(GL_RENDERBUFFER, static_cast<GLuint>(previousRenderbuffer));
        glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture));
        glActiveTexture(static_cast<GLenum>(previousActiveTexture));

        if (status != GL_FRAMEBUFFER_COMPLETE) {
            LOG(LOG_WARNING,
                "RMG XR Hunter 0.7A.7: headlocked target is incomplete (0x%04x)",
                static_cast<unsigned int>(status));
            destroyOverlayTarget();
            return false;
        }

        overlayWidth = width;
        overlayHeight = height;
        overlayNeedsClear = true;
        LOG(LOG_MINIMAL,
            "RMG XR Hunter 0.7A.7: created transparent headlocked target %ux%u texture=%u",
            width, height, static_cast<unsigned int>(overlayTexture));
        return true;
    }

    bool beginMirroredDraw(RMGXRHunterDrawRoute route)
    {
        if (route != RMGXR_HUNTER_DRAW_HEADLOCKED_HUD ||
            pendingDrawRoute != route || routedDrawActive)
            return false;

        GLint viewport[4] = {0, 0, 0, 0};
        glGetIntegerv(GL_VIEWPORT, viewport);
        if (viewport[2] <= 0 || viewport[3] <= 0 ||
            !ensureOverlayTarget(static_cast<std::uint32_t>(viewport[2]),
                                 static_cast<std::uint32_t>(viewport[3])))
            return false;

        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previousDrawFramebuffer);
        glGetIntegerv(GL_VIEWPORT, previousViewport);
        glGetIntegerv(GL_SCISSOR_BOX, previousScissor);
        previousScissorEnabled = glIsEnabled(GL_SCISSOR_TEST);

        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, overlayFramebuffer);
        glViewport(0, 0, static_cast<GLsizei>(overlayWidth),
                   static_cast<GLsizei>(overlayHeight));

        if (overlayNeedsClear) {
            GLfloat previousClearColor[4] = {0, 0, 0, 0};
            GLboolean previousColorMask[4] = {GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE};
            GLboolean previousDepthMask = GL_TRUE;
            glGetFloatv(GL_COLOR_CLEAR_VALUE, previousClearColor);
            glGetBooleanv(GL_COLOR_WRITEMASK, previousColorMask);
            glGetBooleanv(GL_DEPTH_WRITEMASK, &previousDepthMask);
            glDisable(GL_SCISSOR_TEST);
            glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
            glDepthMask(GL_TRUE);
            glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
            glClearColor(previousClearColor[0], previousClearColor[1],
                         previousClearColor[2], previousClearColor[3]);
            glColorMask(previousColorMask[0], previousColorMask[1],
                        previousColorMask[2], previousColorMask[3]);
            glDepthMask(previousDepthMask);
            overlayNeedsClear = false;
        }

        if (previousScissorEnabled) {
            const GLint adjustedX = std::max(0, previousScissor[0] - previousViewport[0]);
            const GLint adjustedY = std::max(0, previousScissor[1] - previousViewport[1]);
            glEnable(GL_SCISSOR_TEST);
            glScissor(adjustedX, adjustedY, previousScissor[2], previousScissor[3]);
        } else {
            glDisable(GL_SCISSOR_TEST);
        }

        overlayFrameHasDraws = true;
        if (!overlayRouteParametersSet) {
            overlayFrameOverride = pendingDrawOverride;
            overlayFrameOverrideKey = pendingDrawOverrideKey;
            overlayRouteParametersSet = true;
        }
        routedDrawActive = true;
        return true;
    }

    void endMirroredDraw()
    {
        if (!routedDrawActive)
            return;
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,
                          static_cast<GLuint>(previousDrawFramebuffer));
        glViewport(previousViewport[0], previousViewport[1],
                   previousViewport[2], previousViewport[3]);
        glScissor(previousScissor[0], previousScissor[1],
                  previousScissor[2], previousScissor[3]);
        if (previousScissorEnabled)
            glEnable(GL_SCISSOR_TEST);
        else
            glDisable(GL_SCISSOR_TEST);
        routedDrawActive = false;
        pendingDrawRoute = RMGXR_HUNTER_DRAW_DEFAULT;
    }

    void publishOverlaySnapshot()
    {
        if (overlayFrameHasDraws)
            glFlush();

        RMGXRHunterOverlayFrame snapshot{};
        snapshot.structSize = sizeof(snapshot);
        snapshot.apiVersion = RMGXR_HUNTER_API_VERSION;
        snapshot.valid = overlayFrameHasDraws && overlayTexture != 0 ? 1U : 0U;
        snapshot.frameIndex = frameIndex + 1U;
        snapshot.texture = overlayTexture;
        snapshot.width = overlayWidth;
        snapshot.height = overlayHeight;
        snapshot.renderMode = snapshot.valid ? RMGXR_HUNTER_RENDER_HEADLOCKED_HUD
                                             : RMGXR_HUNTER_RENDER_DEFAULT_WORLD;
        snapshot.scope = overlayFrameOverrideKey.scope;
        snapshot.key = overlayFrameOverrideKey.key;
        snapshot.distance = overlayFrameOverride.distance;
        snapshot.scale = overlayFrameOverride.scale;
        snapshot.offsetX = overlayFrameOverride.offsetX;
        snapshot.offsetY = overlayFrameOverride.offsetY;
        snapshot.opacity = overlayFrameOverride.opacity;

        std::lock_guard<std::mutex> lock(hunterBridgeMutex);
        publishedOverlayFrame = snapshot;
    }

    int copyPublishedOverlayFrame(RMGXRHunterOverlayFrame* frame) const
    {
        if (frame == nullptr || frame->structSize < sizeof(RMGXRHunterOverlayFrame))
            return 0;
        std::lock_guard<std::mutex> lock(hunterBridgeMutex);
        *frame = publishedOverlayFrame;
        return 1;
    }

    void initialiseGlobal(GlobalRecord& global, const FrameRecord& frame)
    {
        global.state = frame.state;
        global.elementId = frame.elementId;
        global.pipelineId = frame.pipelineId;
        global.materialId = frame.materialId;
        global.rawSignatureSample = frame.rawSignatureSample;
    }


    std::uint64_t keyForIds(std::uint64_t elementId, std::uint64_t pipelineId, std::uint64_t materialId) const
    {
        switch (hunterScope) {
        case RMGXR_HUNTER_SCOPE_PIPELINE: return pipelineId;
        case RMGXR_HUNTER_SCOPE_MATERIAL: return materialId;
        case RMGXR_HUNTER_SCOPE_ELEMENT: return elementId;
        }
        return pipelineId;
    }

    std::uint64_t keyForRecord(const GlobalRecord& record) const
    {
        return keyForIds(record.elementId, record.pipelineId, record.materialId);
    }

    OverrideKey currentOverrideKey() const
    {
        return {hunterScope, selectedKey};
    }

    RenderOverride selectedOverrideValue() const
    {
        const auto found = overrides.find(currentOverrideKey());
        return found != overrides.end() ? found->second : RenderOverride{};
    }

    RenderOverride& ensureSelectedOverride()
    {
        profileDirty = true;
        return overrides[currentOverrideKey()];
    }

    const RenderOverride* exactOverride(std::uint32_t scope, std::uint64_t key) const
    {
        const auto found = overrides.find({scope, key});
        return found != overrides.end() && found->second.enabled ? &found->second : nullptr;
    }

    const RenderOverride* effectiveOverride(std::uint64_t elementId, std::uint64_t pipelineId,
                                            std::uint64_t materialId,
                                            OverrideKey* resolvedKey = nullptr) const
    {
        unsigned scope=0;std::uint64_t key=0;
        const auto*value=hunter_profile::Resolve(elementId,pipelineId,materialId,[this](unsigned scope,std::uint64_t key){return exactOverride(scope,key);},&scope,&key);
        if(value&&resolvedKey)*resolvedKey={scope,key};return value;
    }

    std::filesystem::path profilePath() const
    {
        wchar_t userDataPath[PLUGIN_PATH_SIZE]{};
        api().GetUserDataPath(userDataPath);
        std::filesystem::path directory(userDataPath);
        directory /= "RMG-XR";
        directory /= "HunterProfiles";
        std::error_code error;
        std::filesystem::create_directories(directory, error);
        directory /= sanitiseFileComponent(RSP.romname, sizeof(RSP.romname)) + ".rmgxr-hunter.csv";
        return directory;
    }

    void saveProfile()
    {
        const auto path=profilePath();auto temporary=path;temporary += ".tmp";
        hunter_profile::Profile profile;profile.enabled=profileEnabled;
        for(const auto&pair:overrides){auto rule=pair.second;rule.scope=pair.first.scope;rule.key=pair.first.key;profile.rules.push_back(rule);}
        std::sort(profile.rules.begin(),profile.rules.end(),[](const auto&a,const auto&b){return a.scope==b.scope?a.key<b.key:a.scope<b.scope;});
        std::ofstream stream(temporary,std::ios::binary|std::ios::trunc);
        if(!stream||!hunter_profile::Write(stream,profile)){profileMessage="Could not write profile. Changes remain unsaved.";return;}
        stream.flush();const bool complete=bool(stream);stream.close();
        if(!complete||!stream){profileMessage="Profile write failed. Existing file preserved.";return;}
        std::error_code error;
        if(std::filesystem::exists(path,error)){
            auto backup=path;backup += ".bak";std::filesystem::copy_file(path,backup,std::filesystem::copy_options::overwrite_existing,error);
            if(error){profileMessage="Could not create profile backup. Existing file preserved.";return;}
        }
#ifdef OS_WINDOWS
        if(!MoveFileExW(temporary.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
            profileMessage="Could not replace profile. Existing file preserved.";return;
        }
#else
        std::filesystem::rename(temporary,path,error);if(error){profileMessage="Could not replace profile. Existing file preserved.";return;}
#endif
        profileDirty=false;++profileRevision;profileMessage="Game profile saved.";
        LOG(LOG_MINIMAL,"1.06A Hunter profile saved: %s",path.u8string().c_str());
    }

    void loadProfile()
    {
        const auto path=profilePath();activeProfilePath=path.u8string();activeGameName=sanitiseFileComponent(RSP.romname,sizeof(RSP.romname));
        std::error_code error;
        if(!std::filesystem::exists(path,error)&&!error){overrides.clear();profileEnabled=false;profileDirty=false;++profileRevision;profileMessage="No saved rules for this game yet.";return;}
        if(std::filesystem::file_size(path,error)>4*1024*1024&&!error){profileMessage="Profile too large; existing live rules preserved.";return;}
        std::ifstream stream(path,std::ios::binary);hunter_profile::Profile profile;std::string reason;
        if(!stream||!hunter_profile::Read(stream,profile,reason)){profileMessage="Profile not loaded: "+reason;LOG(LOG_WARNING,"1.06A Hunter profile rejected: %s",profileMessage.c_str());return;}
        decltype(overrides) loaded;for(const auto&rule:profile.rules)loaded[{rule.scope,rule.key}]=rule;
        overrides=std::move(loaded);profileEnabled=profile.enabled;profileDirty=false;++profileRevision;profileMessage="Saved game profile loaded.";
    }

    RMGXRHunterDrawRoute addRecord(const SignatureState& state, const Bounds& bounds,
                                       std::uint64_t vertices, const inspector::TriangleEvidence* triangle = nullptr, const RectVertex* rect = nullptr,
                                       const graphics::Context::DrawTriangleParameters* triangleParams = nullptr)
    {
        if (!enabled || !sessionActive)
            return RMGXR_HUNTER_DRAW_DEFAULT;

        const std::uint64_t pipelineId = makePipelineId(state);
        const std::uint64_t materialId = makeMaterialId(state, pipelineId);
        const std::uint64_t elementId = makeElementId(state, bounds, materialId);

        auto globalInserted = globalRecords.try_emplace(elementId);
        GlobalRecord& global = globalInserted.first->second;
        FrameRecord& record = frameRecords.get(global, [&](FrameRecord& record) {
            record.state = state;
            record.elementId = elementId;
            record.pipelineId = pipelineId;
            record.materialId = materialId;
            record.rawSignatureSample = makeRawSignature(state, materialId);
        });

        record.draws += 1;
        record.vertices += vertices;
        record.firstDrawIndex = std::min(record.firstDrawIndex, drawIndex);
        record.lastDrawIndex = std::max(record.lastDrawIndex, drawIndex);
        if (bounds.valid) {
            const float area = bounds.area();
            const float centreX = bounds.centreX();
            const float centreY = bounds.centreY();
            const float width = bounds.width();
            const float height = bounds.height();
            record.validBoundsDraws += 1;
            record.areaSum += area;
            record.maxArea = std::max(record.maxArea, area);
            record.minXSum += bounds.minX;
            record.minYSum += bounds.minY;
            record.maxXSum += bounds.maxX;
            record.maxYSum += bounds.maxY;
            record.centreXSum += centreX;
            record.centreYSum += centreY;
            record.centreXSquares += static_cast<double>(centreX) * centreX;
            record.centreYSquares += static_cast<double>(centreY) * centreY;
            record.widthSum += width;
            record.heightSum += height;
            record.widthSquares += static_cast<double>(width) * width;
            record.heightSquares += static_cast<double>(height) * height;
        }

        if (globalInserted.second)
            initialiseGlobal(global, record);
        global.colourTargets.insert(state.colourImageAddress);
        global.depthTargets.insert(state.depthImageAddress);
        global.textureSources.insert(state.textureImageAddress);
        global.tile0Sources.insert(state.tiles[0].address);
        global.tile1Sources.insert(state.tiles[1].address);

        ++drawIndex;
        ++totalDraws;

        RMGXRHunterDrawRoute route = RMGXR_HUNTER_DRAW_DEFAULT;
        OverrideKey resolvedKey{};
        const RenderOverride* value = (hunterEnabled || profileEnabled)
            ? effectiveOverride(elementId, pipelineId, materialId, &resolvedKey) : nullptr;
        if (value) {
            if(manual_draw::ManualClass(value->mode))manual_draw::Arm(*value);
            if (hunter_profile::ActiveSkip(*value,profileEnabled,hunterEnabled)) {
                route = RMGXR_HUNTER_DRAW_SKIP;
            } else if (value->mode == RMGXR_HUNTER_RENDER_HEADLOCKED_HUD) {
                // 0.7A.7 never redirects the original draw. Only main/present
                // Rect/TexRect draws without depth compare/write are eligible for the
                // post-draw mirror target. Triangle pipelines remain staged.
                const bool rectLike = primitiveEligibleForHeadlockedMirror(state.kind);
                const bool safeTarget = state.targetRole == TargetRole::MainSized ||
                                        state.targetRole == TargetRole::Present;
                const bool safeScope = resolvedKey.scope != RMGXR_HUNTER_SCOPE_PIPELINE;
                if (safeScope && rectLike && safeTarget &&
                    state.depthCompare == 0 && state.depthUpdate == 0) {
                    // 0.9A mask-only Headlocked tag: keep the original draw route DEFAULT.
                    // OpenXR consumes candidate bounds; no mirror/replay is armed.
                    pendingDrawOverride = *value;
                    pendingDrawOverrideKey = resolvedKey;
                }
            }
        }

        const std::uint64_t drawKey = keyForIds(elementId, pipelineId, materialId);
        const bool selected = selectedKey != 0 && drawKey == selectedKey;
        const bool skip = (profileEnabled && route == RMGXR_HUNTER_DRAW_SKIP) ||
            inspector::Hide(hunterEnabled, route == RMGXR_HUNTER_DRAW_SKIP,
                selected, selectedKey != 0 && hunterIsolate, hunterHideSelected);
        const bool xrOnlyHide = state.kind == PrimitiveKind::Rect && hidePaperPanel(pipelineId, value != nullptr);
        route = manual_draw::Route(skip, xrOnlyHide);
        inspector::currentTint = hunterEnabled && selected && !skip && !xrOnlyHide
            ? (hunterBlink ? hunterFlashTint : hunterColor) : 0U;

        if(trace.Active()&&(fullTriangleTrace()||state.kind!=PrimitiveKind::Triangles)) {
            std::ostringstream out;out.imbue(std::locale::classic());out<<std::setprecision(9);
            const auto classification=classify(record);
            out<<"{\"draw\":"<<(drawIndex-1)<<",\"pipeline\":\""<<std::hex<<pipelineId
               <<"\",\"material\":\""<<materialId<<"\",\"element\":\""<<elementId<<std::dec
               <<"\",\"primitive\":\""<<primitiveName(state.kind)<<"\",\"target\":\""<<targetRoleName(state.targetRole)
               <<"\",\"color_address\":"<<state.colourImageAddress<<",\"depth_address\":"<<state.depthImageAddress
               <<",\"color_width\":"<<state.colourImageWidth<<",\"color_height\":"<<state.colourImageHeight
               <<",\"texture_image_address\":"<<state.textureImageAddress
               <<",\"texture_image_format\":"<<state.textureImageFormat<<",\"texture_image_size\":"<<state.textureImageSize
               <<",\"texture_image_width\":"<<state.textureImageWidth<<",\"tile_sources\":["<<state.tiles[0].address<<','<<state.tiles[1].address
               <<"],\"tile_framebuffers\":[";
            for(unsigned i=0;i<2;++i){if(i)out<<',';if(gSP.textureTile[i])out<<gSP.textureTile[i]->frameBufferAddress;else out<<"null";}
            out<<"],\"tile_framebuffer_ranges\":[";
            for(unsigned i=0;i<2;++i){
                if(i)out<<',';
                const auto*tile=gSP.textureTile[i];
                const bool sampled=tile&&(tile->textureMode==TEXTUREMODE_FRAMEBUFFER||tile->textureMode==TEXTUREMODE_FRAMEBUFFER_BG);
                const auto*image=sampled?frameBufferList().findBuffer(tile->frameBufferAddress):nullptr;
                if(image)out<<'['<<image->m_startAddress<<','<<image->m_endAddress<<','<<image->m_width<<','<<image->m_height<<','<<unsigned(image->m_isDepthBuffer)<<']';else out<<"null";
            }
            // Capture-only allocation provenance for copied color/depth images.
            // Do not resolve, bind, read back or retain any framebuffer here.
            out<<"],\"sampled_framebuffer_storage\":[";
            const auto textureJson=[&](const CachedTexture*t){if(!t){out<<"null";return;}out<<'['<<u32(t->name)<<','<<t->width<<','<<t->height<<','<<unsigned(t->frameBufferTexture)<<']';};
            const auto depthJson=[&](const DepthBuffer*d){if(!d){out<<"null";return;}out<<"{\"address\":"<<d->m_address<<",\"width\":"<<d->m_width<<",\"cleared\":"<<unsigned(d->m_cleared)<<",\"native\":";textureJson(d->m_pDepthBufferTexture);out<<",\"resolved\":";textureJson(d->m_pResolveDepthBufferTexture);out<<",\"copy\":";textureJson(d->m_pDepthBufferCopyTexture);out<<",\"n64_z\":";textureJson(d->m_pDepthImageZTexture);out<<'}';};
            for(unsigned i=0;i<2;++i){
                if(i)out<<',';const auto*tile=gSP.textureTile[i];
                const bool sampled=tile&&(tile->textureMode==TEXTUREMODE_FRAMEBUFFER||tile->textureMode==TEXTUREMODE_FRAMEBUFFER_BG);
                const auto*image=sampled?frameBufferList().findBuffer(tile->frameBufferAddress):nullptr;
                if(!image){out<<"null";continue;}
                out<<"{\"fbo\":"<<u32(image->m_FBO)<<",\"color\":";textureJson(image->m_pTexture);out<<",\"depth_copy\":";textureJson(image->m_pDepthTexture);
                out<<",\"attached_depth\":";depthJson(image->m_pDepthBuffer);out<<",\"address_depth\":";depthJson(depthBufferList().findBuffer(image->m_startAddress));out<<'}';
                static unsigned reports=0;if(reports++<2)LOG(LOG_MINIMAL,"1.12H COPY-DEPTH-PROVENANCE: capture-only cached color/depth allocations; rendering unchanged");
            }
            out<<"],\"tile_modes\":[";
            for(unsigned i=0;i<2;++i){if(i)out<<',';if(gSP.textureTile[i])out<<gSP.textureTile[i]->textureMode;else out<<"null";}
            out<<"],\"other_mode\":\""<<std::hex<<state.otherMode<<"\",\"combiner\":\""<<state.combinerMux<<std::dec
               <<"\",\"geometry_mode\":"<<state.geometryMode<<",\"depth_compare\":"<<unsigned(state.depthCompare)
               <<",\"depth_update\":"<<unsigned(state.depthUpdate)<<",\"projection\":";
            inspector::Array(out,&gSP.matrix.projection[0][0],16);
            // Capture-only presentation provenance; never affects draw identity.
            out<<",\"vi_raster\":["<<VI.width<<','<<VI.height<<','<<VI.real_height<<','<<unsigned(VI.interlaced)<<']';
            out<<",\"vi_origin\":[";if(REG.VI_ORIGIN)out<<(*REG.VI_ORIGIN&0xffffffU);else out<<"null";
            out<<','<<(VI.lastOrigin&0xffffffU)<<']';
            out<<",\"vi_width_register\":";if(REG.VI_WIDTH)out<<*REG.VI_WIDTH;else out<<"null";
            const auto*colorBuffer=frameBufferList().findBuffer(gDP.colorImage.address);
            GLint capturedFbo=0,capturedProgram=0;glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&capturedFbo);glGetIntegerv(GL_CURRENT_PROGRAM,&capturedProgram);
            const auto&cachedStereo=::rmgxr::cached_color_depth::diagnostics;
            out<<",\"cached_stereo_state\":["<<cachedStereo.stage<<','<<cachedStereo.color<<','<<cachedStereo.depth<<','<<cachedStereo.captures<<','<<cachedStereo.uses<<']';
            out<<",\"target_before_depth\":"<<(overlay::gSharedPhase.BeforeTargetDepth(overlay::DmaMenuScope())?"true":"false");
            out<<",\"rsp_busy\":"<<(RSP.busy?"true":"false")<<",\"observed_draw_fbo\":"<<capturedFbo<<",\"observed_program\":"<<capturedProgram;
            out<<",\"declared_color_fbo\":";if(colorBuffer)out<<GLuint(colorBuffer->m_FBO);else out<<"null";
            out<<",\"staged_frame_base\":"<<(frame_base::current.Staged(gDP.colorImage.address)?1:0);
            const auto baseColor=frame_base::current.Color(gDP.colorImage.address);
            out<<",\"pending_frame_base\":["<<(frame_base::current.Matches(gDP.colorImage.address)?1:0);
            for(float c:baseColor)out<<','<<c;
            out<<']';
            out<<",\"color_storage_info\":";
            if(colorBuffer&&colorBuffer->m_pTexture){const auto*texture=colorBuffer->m_pTexture;out<<'['<<texture->clampWidth<<','<<texture->clampHeight<<','<<texture->width<<','<<texture->height<<']';}else out<<"null";
            // 0.98A requested-frame values only. Never retained or used for routing.
            out<<",\"rect_vertices\":";
            if(rect){out<<'[';for(unsigned i=0;i<4;++i){if(i)out<<',';const float v[]{rect[i].x,rect[i].y,rect[i].z,rect[i].w,rect[i].s0,rect[i].t0,rect[i].s1,rect[i].t1};inspector::Array(out,v,8);}out<<']';}else out<<"null";
            out<<",\"rdp_colors\":{\"primitive\":";inspector::Array(out,&gDP.primColor.r,4);
            out<<",\"environment\":";inspector::Array(out,&gDP.envColor.r,4);
            out<<",\"fog\":";inspector::Array(out,&gDP.fogColor.r,4);
            out<<",\"rectangle\":";inspector::Array(out,&gDP.rectColor.r,4);
            out<<",\"fill_word\":"<<gDP.fillColor.color;
            out<<'}';
            out<<",\"color_buffer_info\":";
            if(colorBuffer)out<<'['<<colorBuffer->m_startAddress<<','<<colorBuffer->m_endAddress<<','<<colorBuffer->m_width<<','<<colorBuffer->m_height<<','<<unsigned(colorBuffer->m_isMainBuffer)<<','<<unsigned(colorBuffer->m_isDepthBuffer)<<']';else out<<"null";

            // Requested capture only; uploads are observations, not current pixel ownership.
            out<<",\"surface_state\":";
            if(colorBuffer)out<<'['<<unsigned(colorBuffer->m_cfb)<<','<<unsigned(colorBuffer->m_cleared)<<','<<unsigned(colorBuffer->m_changed)<<','<<unsigned(colorBuffer->m_copiedToRdram)<<','<<colorBuffer->m_size<<','<<colorBuffer->m_swapCount<<']';else out<<"null";
            out<<",\"resident_raster\":";
            if(colorBuffer){const auto&r=colorBuffer->m_rmgxrResidentRaster;out<<'['<<unsigned(r.defined)<<','<<r.width<<','<<r.height<<','<<r.writes<<']';}else out<<"null";
            out<<",\"cpu_canvas_state\":";
            if(colorBuffer)out<<'['<<colorBuffer->m_rmgxrCpuCanvas.width<<','<<colorBuffer->m_rmgxrCpuCanvas.lines<<']';else out<<"null";
            out<<",\"cpu_canvas_audit\":";
            if(colorBuffer){const auto&c=colorBuffer->m_rmgxrCpuCanvas;out<<'['<<c.cause<<','<<c.uploads<<','<<c.invalidations<<','<<c.lastWidth<<','<<c.lastLines<<','<<c.lastFlags<<']';}else out<<"null";
            out<<",\"cpu_canvas_triangle\":";
            if(colorBuffer){const auto&c=colorBuffer->m_rmgxrCpuCanvas;out<<'['<<c.triangleFlags<<','<<c.triangleCount;for(float v:c.triangleLens){out<<',';if(std::isfinite(v))out<<v;else out<<"null";}for(float v:c.triangleWZ){out<<',';if(std::isfinite(v))out<<v;else out<<"null";}out<<']';}else out<<"null";
            out<<",\"retained_menu_evidence\":["<<overlay::gSharedPhase.retainedMenuUi.draws<<','<<overlay::gSharedPhase.retainedMenuUi.cells.count()<<','<<unsigned(overlay::gSharedPhase.retainedMenuUi.panel)<<','<<unsigned(overlay::gSharedPhase.retainedMenuUi.blocked)<<','<<overlay::gRetainedMenu.streak<<','<<unsigned(overlay::gRetainedMenu.active)<<','<<unsigned(overlay::gSharedPhase.retainedMenuUi.screen)<<','<<overlay::gSharedPhase.retainedMenuUi.fills<<']';
            out<<",\"complete_source_image\":";
            if(colorBuffer)out<<'['<<colorBuffer->m_rmgxrCpuCanvas.imageWidth<<','<<colorBuffer->m_rmgxrCpuCanvas.imageLines<<']';else out<<"null";
            out<<",\"cpu_menu_ui_scope\":"<<overlay::gSharedPhase.cpuCanvasUiScope;
            out<<",\"surface_upload_sequence\":"<<surface_upload::history.sequence;
            out<<",\"surface_last_upload\":";
            const auto*upload=colorBuffer?surface_upload::history.Last(colorBuffer->m_startAddress,colorBuffer->m_width):nullptr;
            if(upload)out<<'['<<upload->sequence<<','<<upload->start<<','<<upload->end<<','<<upload->width<<','<<upload->height<<','<<upload->lines<<','<<unsigned(upload->fullAlpha)<<','<<unsigned(upload->selected)<<','<<unsigned(upload->sparse)<<','<<unsigned(upload->cfb)<<','<<unsigned(upload->depth)<<']';else out<<"null";

            out<<",\"dma_matrix_bank\":"<<(gSP.matrix.modelViewi<32U&&gSP.matrix.rmgxrDmaMatrix[gSP.matrix.modelViewi]?"true":"false");
            out<<",\"dma_billboard_mode\":"<<unsigned(gSP.matrix.billboard)<<",\"dma_billboard_anchor_valid\":"<<unsigned(gSP.matrix.rmgxrDmaAnchorValid);
            const float dmaAnchor[2]={gSP.matrix.rmgxrDmaAnchorZ,gSP.matrix.rmgxrDmaAnchorW};
            out<<",\"dma_billboard_anchor\":";inspector::Array(out,dmaAnchor,2);
            // Requested-frame diagnostics only; never used for identities or routing.
            out<<",\"combined\":";inspector::Array(out,&gSP.matrix.combined[0][0],16);
            out<<",\"modelview_index\":"<<gSP.matrix.modelViewi<<",\"modelview\":";
            if(gSP.matrix.modelViewi<32U)
                inspector::Array(out,&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0],16);
            else out<<"null";
            out<<",\"forced_combined\":"<<(gSP.matrix.rmgxrForcedCombined?"true":"false");
            out<<",\"microcode_id\":"<<GBI.getMicrocodeType()
               <<",\"rsp_lle\":"<<(RSP.LLE?"true":"false")
               <<",\"matrix_changed\":"<<((gSP.changed&CHANGED_MATRIX)?"true":"false");
            out<<",\"requested_n64_depth_mode\":"<<config.frameBufferEmulation.N64DepthCompare
               <<",\"effective_n64_depth_mode\":"<<config.effectiveN64DepthCompare()
               <<",\"native_depth_backend\":"<<(config.nativeHardwareDepth?"true":"false");
            out<<",\"texture_enabled\":"<<gSP.texture.on
               <<",\"sprite_canvas\":"<<(overlay::SpriteCanvasActive()?1:0)
               <<",\"sprite_raster_cells\":"<<overlay::gSharedPhase.spriteRasterCells.count()
               <<",\"shared_world_seen\":"<<(overlay::gSharedPhase.world?"true":"false")
               <<",\"shared_geometry_seen\":"<<(overlay::gSharedPhase.geometry?"true":"false")
               <<",\"dma_menu_canvas\":"<<(overlay::gSharedPhase.dmaMenuCanvas?"true":"false")
               <<",\"dma_menu_stage\":"<<(overlay::gSharedPhase.dmaStageValid?"true":"false")
               <<",\"dma_product_lens\":"<<(camera::gForcedProjection.DmaProductReadyFor((uint64_t(gDP.colorImage.address)<<32)|gDP.colorImage.width,&gSP.matrix.combined[0][0])?"true":"false")
               <<",\"forced_lens_ready\":"<<(camera::gForcedProjection.Ready()?"true":"false")
               <<",\"forced_lens_resets\":"<<camera::gForcedProjection.Resets()
               <<",\"forced_lens_seeds\":"<<camera::gForcedProjection.Seeds()
               <<",\"forced_lens_reset_origin\":"<<camera::gForcedProjection.ResetOrigin();
            const auto canvas=overlay::gSharedCanvas.Status(overlay::ScreenFamily()^0x4d4f444946494544ULL);
            out<<",\"modified_canvas_state\":";inspector::Array(out,canvas.data(),unsigned(canvas.size()));
            const auto&objectPlane=overlay::gSharedPhase.screenObjects;
            const std::array<float,10>objectState{float(objectPlane.active),float(objectPlane.drained),float(objectPlane.closed),float(objectPlane.pending),objectPlane.depth,objectPlane.top,objectPlane.bottom,float(objectPlane.stablePass),float(objectPlane.planarWitness),float(objectPlane.planarInvalid)};
            out<<",\"screen_object_plane\":";inspector::Array(out,objectState.data(),unsigned(objectState.size()));
            out<<",\"triangle_evidence\":";if(triangle)triangle->Json(out);else out<<"null";
            // 0.98D: requested-frame numeric probe of elongated translucent
            // meshes only. No live-path GL queries, retained pointers or pixels.
            const bool elongatedProbe=triangle&&triangle->supported&&triangle->wLo>0&&
                triangle->alphaLo>=0&&triangle->alphaHi>0&&triangle->alphaHi<1&&triangle->viewPlane.span>triangle->wLo*10;
            // Capture-only topology for finite read-only depth layers. Their
            // signed/near-zero W may prevent the aggregate view-plane fit.
            const bool layerProbe=triangle&&triangle->supported&&triangle->references<=96&&
                !(state.geometryMode&(G_LIGHTING|G_FOG))&&gSP.texture.on;
            // 1.12E: compact unlit textured layers can intentionally disable Z compare
            // (projected decals/shadows). Capture their topology too, never alter draws.
            const bool noCompareLayer=triangleParams&&!state.depthCompare&&!state.depthUpdate&&layerProbe;
            // Explicit capture only: inspect bounded depth-writing surfaces too,
            // so coplanar artwork can be compared with its supporting wall.
            const bool writeDepthLayer=triangleParams&&triangle&&triangle->supported&&triangle->references<=96&&state.depthCompare&&state.depthUpdate;
            if(writeDepthLayer||(triangleParams&&!state.depthUpdate&&((state.depthCompare&&(elongatedProbe||layerProbe))||noCompareLayer))){
                GLint depthFunc=0,cullMode=0;GLboolean depthMask=0;
                glGetIntegerv(GL_DEPTH_FUNC,&depthFunc);glGetIntegerv(GL_CULL_FACE_MODE,&cullMode);glGetBooleanv(GL_DEPTH_WRITEMASK,&depthMask);
                out<<(writeDepthLayer?",\"depth_write_layer_probe\":{\"depth_test\":" :noCompareLayer?",\"depth_disabled_layer_probe\":{\"depth_test\":":elongatedProbe?",\"elongated_translucent_probe\":{\"depth_test\":":",\"depth_readonly_layer_probe\":{\"depth_test\":")<<unsigned(glIsEnabled(GL_DEPTH_TEST))
                   <<",\"depth_func\":"<<depthFunc<<",\"depth_mask\":"<<unsigned(depthMask)
                   <<",\"cull\":"<<unsigned(glIsEnabled(GL_CULL_FACE))<<",\"cull_mode\":"<<cullMode
                   <<",\"depth_source\":"<<unsigned(gDP.otherMode.depthSource)<<",\"primitive_depth\":";
                inspector::Number(out,gDP.primDepth.z);
                GLint srcRgb=0,dstRgb=0,blendEquation=0;GLfloat factor=0,units=0;
                glGetIntegerv(GL_BLEND_SRC_RGB,&srcRgb);glGetIntegerv(GL_BLEND_DST_RGB,&dstRgb);glGetIntegerv(GL_BLEND_EQUATION_RGB,&blendEquation);
                glGetFloatv(GL_POLYGON_OFFSET_FACTOR,&factor);glGetFloatv(GL_POLYGON_OFFSET_UNITS,&units);
                out<<",\"blend\":"<<unsigned(glIsEnabled(GL_BLEND))<<",\"blend_rgb\":["<<srcRgb<<','<<dstRgb<<','<<blendEquation<<"],\"polygon_offset\":["<<unsigned(glIsEnabled(GL_POLYGON_OFFSET_FILL))<<',';
                inspector::Number(out,factor);out<<',';inspector::Number(out,units);out<<"],\"referenced_xyzw_st_rgba\":[";
                if(noCompareLayer){static unsigned reports=0;if(reports++<2)LOG(LOG_MINIMAL,"1.12E CAPTURE-NO-Z-LAYER: bounded referenced vertices/state recorded; rendering unchanged");}
                const auto&p=*triangleParams;const unsigned count=std::min(triangle->references,96U);
                for(unsigned i=0;i<count;++i){
                    const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];
                    if(i)out<<',';const auto&v=p.vertices[j];
                    const float values[]={v.x,v.y,v.z,v.w,v.s,v.t,v.r,v.g,v.b,v.a};inspector::Array(out,values,10);
                }
                out<<"],\"truncated\":"<<(triangle->references>count?"true":"false");
                const float textureScale[]={gSP.texture.scales,gSP.texture.scalet};out<<",\"texture_scale\":";inspector::Array(out,textureScale,2);
                out<<",\"texture_perspective\":"<<unsigned(gDP.otherMode.texturePersp)<<",\"tiles\":[";
                for(unsigned t=0;t<2;++t){if(t)out<<',';if(const auto*tile=gSP.textureTile[t]){
                    const float values[]={float(tile->masks),float(tile->maskt),float(tile->shifts),float(tile->shiftt),float(tile->clamps),float(tile->clampt),float(tile->mirrors),float(tile->mirrort),tile->fuls,tile->fult,tile->flrs,tile->flrt};inspector::Array(out,values,12);
                }else out<<"null";}
                out<<"]}";
            }
            out<<",\"viewport_scale\":";inspector::Array(out,gSP.viewport.vscale,3);
            out<<",\"viewport_translate\":";inspector::Array(out,gSP.viewport.vtrans,3);
            const float scissor[]={gDP.scissor.ulx,gDP.scissor.uly,gDP.scissor.lrx,gDP.scissor.lry};
            out<<",\"scissor\":";inspector::Array(out,scissor,4);
            out<<",\"bounds\":";
            if(bounds.valid){const float xy[]={bounds.minX,bounds.minY,bounds.maxX,bounds.maxY};inspector::Array(out,xy,4);}else out<<"null";
            out<<",\"raster_rect\":";inspector::Array(out,state.rasterRect.data(),4);
            const auto& bg=state.rasterCommand;
            out<<",\"s2dex_background\":";
            if(bg.copy){out<<"{\"inferred\":"<<(bg.inferred?"true":"false")<<",\"source\":"<<bg.source<<",\"image\":["<<bg.width<<','<<bg.height<<"],\"format\":"<<bg.format<<",\"size\":"<<bg.size<<",\"flip\":"<<bg.flip<<",\"frame\":[";
                const float frame[]={bg.x,bg.y,bg.w,bg.h};for(unsigned i=0;i<4;++i){if(i)out<<',';inspector::Number(out,frame[i]);}
                out<<"],\"phase\":[";inspector::Number(out,bg.s);out<<',';inspector::Number(out,bg.t);out<<"]}";
            }else out<<"null";
            out<<",\"raster_wrap_phase\":[";inspector::Number(out,bg.wrapPhase);out<<','<<unsigned(bg.wrapPhaseValid)<<']';
            const auto stream=raster_panorama::stream.Status();out<<",\"raster_stream_state\":["<<stream[0]<<','<<stream[1]<<','<<stream[2]<<','<<stream[3]<<']';
            out<<",\"descriptor_xr_flags\":"<<state.xrFlags<<",\"preclip_route\":"<<state.preclipRoute
               <<",\"hunter_route\":"<<unsigned(route)<<",\"tracker_class\":\""<<className(classification.first)
               <<"\",\"confidence\":";inspector::Number(out,classification.second);
            const auto family=captureFamilyEvidence(state,triangle);
            if(triangleParams)out<<",\"screen_command_flags\":["<<unsigned(triangleParams->rmgxrScreenSpace)<<','<<unsigned(triangleParams->rmgxrScreenBackdrop)<<']';
            out<<",\"shader_family\":{\"schema\":"<<shader_family::Schema<<",\"id\":\"sf1-"<<std::hex<<shader_family::Key(family)<<std::dec
               <<"\",\"kind\":\""<<shader_family::Name(shader_family::Classify(family))<<"\",\"target\":\""<<shader_family::Name(family.target)
               <<"\",\"source\":\""<<shader_family::Name(family.source)<<"\",\"position\":\""<<shader_family::Name(family.position)<<"\",\"routing_authority\":false}";
            static unsigned familyNotes=0;if(familyNotes++<2)LOG(LOG_MINIMAL,"1.13A SHADER-FAMILIES: structural evidence only; original routing and saved Hunter keys retained");
            out<<",\"reason\":\"tracker heuristic; not universal routing evidence\",\"rdp_opcode\":null,\"producer_link\":null,\"eye_routes\":null,\"eye_coverage\":null}";
            traceRoutePriority=state.kind!=PrimitiveKind::Triangles;
            trace.Add(out.str(),(state.xrFlags&1U)==0,traceRoutePriority);
            inspector::ArmRoute(this,[](void*owner,const inspector::RouteOutcome&result){
                auto*self=static_cast<Impl*>(owner);
                if(self->trace.Active())self->trace.Add(inspector::RouteJson(result),false,self->traceRoutePriority);
            },frameIndex,drawIndex-1);
        }

        pendingDrawRoute = route;
        return route;
    }

    std::pair<AutoClass, float> classify(const FrameRecord& record) const
    {
        const float draws = static_cast<float>(std::max(1U, record.draws));
        const float validBounds = static_cast<float>(std::max(1U, record.validBoundsDraws));
        const float averageArea = record.validBoundsDraws > 0 ? static_cast<float>(record.areaSum / validBounds) : 0.0f;
        const float centreX = record.validBoundsDraws > 0 ? static_cast<float>(record.centreXSum / validBounds) : 0.5f;
        const float centreY = record.validBoundsDraws > 0 ? static_cast<float>(record.centreYSum / validBounds) : 0.5f;
        const float order = drawIndex > 1 ? static_cast<float>(record.lastDrawIndex) / static_cast<float>(drawIndex - 1) : 0.0f;
        const bool depthCompare = record.state.depthCompare != 0;
        const bool depthUpdate = record.state.depthUpdate != 0;
        const bool rectLike = record.state.kind == PrimitiveKind::Rect || record.state.kind == PrimitiveKind::TexRect;
        const bool atEdge = centreX < 0.22f || centreX > 0.78f || centreY < 0.18f || centreY > 0.82f;
        const bool boundsReliable = record.validBoundsDraws * 2U >= record.draws;

        float hud = 0.0f;
        if (rectLike) hud += 0.30f;
        if (!depthCompare) hud += 0.13f;
        if (!depthUpdate) hud += 0.11f;
        if (order > 0.68f) hud += 0.15f;
        if (boundsReliable && atEdge) hud += 0.13f;
        if (boundsReliable && averageArea > 0.00005f && averageArea < 0.20f) hud += 0.12f;

        float world = 0.0f;
        if (record.state.kind == PrimitiveKind::Triangles) world += 0.42f;
        if (depthCompare) world += 0.22f;
        if (depthUpdate) world += 0.18f;
        if (averageArea > 0.01f) world += 0.08f;
        if (order < 0.80f) world += 0.06f;

        float background = 0.0f;
        if (record.maxArea > 0.55f) background += 0.38f;
        if (!depthUpdate) background += 0.18f;
        if (order < 0.45f) background += 0.16f;
        if (rectLike) background += 0.12f;
        if (record.state.usesTexture != 0) background += 0.08f;

        float fullscreen = 0.0f;
        if (record.maxArea > 0.78f) fullscreen += 0.48f;
        if (!depthCompare && !depthUpdate) fullscreen += 0.20f;
        if (order > 0.72f) fullscreen += 0.18f;
        if (rectLike) fullscreen += 0.08f;

        std::array<std::pair<AutoClass, float>, 4> scores{{
            {AutoClass::World, world},
            {AutoClass::HUD, hud},
            {AutoClass::FarBackground, background},
            {AutoClass::FullscreenPass, fullscreen}
        }};
        std::sort(scores.begin(), scores.end(), [](const auto& left, const auto& right) {
            return left.second > right.second;
        });

        const float best = scores[0].second;
        const float margin = best - scores[1].second;
        float confidence = clamp01(0.65f * best + 0.75f * std::max(0.0f, margin));
        if (!boundsReliable && rectLike)
            confidence *= 0.75f;
        if (best < 0.48f || margin < 0.08f)
            return {AutoClass::Unknown, confidence};
        return {scores[0].first, confidence};
    }

    void mergeFrame()
    {
        for (const auto& pair : frameRecords) {
            const FrameRecord& frame = pair.value;
            const auto classification = classify(frame);
            GlobalRecord& global = *pair.owner;
            global.draws += frame.draws;
            global.vertices += frame.vertices;
            global.framesSeen += 1;
            global.lastSeenFrame = frameIndex;
            global.validBoundsDraws += frame.validBoundsDraws;
            global.areaSum += frame.areaSum;
            global.maxArea = std::max(global.maxArea, frame.maxArea);
            global.minXSum += frame.minXSum;
            global.minYSum += frame.minYSum;
            global.maxXSum += frame.maxXSum;
            global.maxYSum += frame.maxYSum;
            global.centreXSum += frame.centreXSum;
            global.centreYSum += frame.centreYSum;
            global.centreXSquares += frame.centreXSquares;
            global.centreYSquares += frame.centreYSquares;
            global.widthSum += frame.widthSum;
            global.heightSum += frame.heightSum;
            global.widthSquares += frame.widthSquares;
            global.heightSquares += frame.heightSquares;
            global.lateOrderSum += drawIndex > 1 ? static_cast<double>(frame.lastDrawIndex) / static_cast<double>(drawIndex - 1) : 0.0;
            global.classVotes[static_cast<std::size_t>(classification.first)] += 1;
            global.confidenceSum += classification.second;
        }
    }

    std::pair<AutoClass, float> globalClass(const GlobalRecord& record) const
    {
        std::size_t bestIndex = 0;
        std::uint32_t bestVotes = 0;
        for (std::size_t i = 0; i < record.classVotes.size(); ++i) {
            if (record.classVotes[i] > bestVotes) {
                bestVotes = record.classVotes[i];
                bestIndex = i;
            }
        }
        const float voteRatio = record.framesSeen > 0 ? static_cast<float>(bestVotes) / static_cast<float>(record.framesSeen) : 0.0f;
        const float averageConfidence = record.framesSeen > 0 ? static_cast<float>(record.confidenceSum / record.framesSeen) : 0.0f;
        return {static_cast<AutoClass>(bestIndex), clamp01(0.55f * voteRatio + 0.45f * averageConfidence)};
    }


    bool matchesHunterFilter(const GlobalRecord& record) const
    {
        const AutoClass autoClass = globalClass(record).first;
        switch (hunterFilter) {
        case HunterFilter::HUD:
            return autoClass == AutoClass::HUD;
        case HunterFilter::Background:
            return autoClass == AutoClass::FarBackground || autoClass == AutoClass::FullscreenPass;
        case HunterFilter::World:
            return autoClass == AutoClass::World;
        case HunterFilter::Unknown:
            return autoClass == AutoClass::Unknown;
        case HunterFilter::All:
            return true;
        }
        return true;
    }

    void rebuildHunterCandidates(bool preserveSelection)
    {
        if(preserveSelection && freezeHunterList && !hunterCandidates.empty())return;
        const std::uint64_t oldSelection = preserveSelection ? selectedKey : 0;
        hunterCandidates.clear();

        std::unordered_map<std::uint64_t, std::uint64_t> representatives;
        representatives.reserve(globalRecords.size());
        for (const auto& pair : globalRecords) {
            const GlobalRecord& record = pair.second;
            if (record.framesSeen < 2)
                continue;
            const std::uint32_t age = frameIndex >= record.lastSeenFrame ? frameIndex - record.lastSeenFrame : 0;
            if (age > 120U || !matchesHunterFilter(record))
                continue;

            const std::uint64_t key = keyForRecord(record);
            auto inserted = representatives.emplace(key, record.elementId);
            if (!inserted.second) {
                const GlobalRecord& previous = globalRecords.at(inserted.first->second);
                if (record.framesSeen > previous.framesSeen ||
                    (record.framesSeen == previous.framesSeen && record.draws > previous.draws))
                    inserted.first->second = record.elementId;
            }
        }

        hunterCandidates.reserve(representatives.size());
        for (const auto& pair : representatives)
            hunterCandidates.push_back({pair.first, pair.second});

        std::sort(hunterCandidates.begin(), hunterCandidates.end(),
            [this](const HunterCandidateRef& leftRef, const HunterCandidateRef& rightRef) {
                const GlobalRecord& left = globalRecords.at(leftRef.representativeElementId);
                const GlobalRecord& right = globalRecords.at(rightRef.representativeElementId);
                const auto leftClass = globalClass(left).first;
                const auto rightClass = globalClass(right).first;
                if (leftClass != rightClass)
                    return static_cast<unsigned int>(leftClass) < static_cast<unsigned int>(rightClass);

                const bool leftRect = left.state.kind == PrimitiveKind::Rect || left.state.kind == PrimitiveKind::TexRect;
                const bool rightRect = right.state.kind == PrimitiveKind::Rect || right.state.kind == PrimitiveKind::TexRect;
                if (leftRect != rightRect)
                    return leftRect > rightRect;

                const double leftCount = static_cast<double>(std::max<std::uint64_t>(1, left.validBoundsDraws));
                const double rightCount = static_cast<double>(std::max<std::uint64_t>(1, right.validBoundsDraws));
                const float leftY = left.validBoundsDraws > 0 ? static_cast<float>(left.centreYSum / leftCount) : 0.5f;
                const float rightY = right.validBoundsDraws > 0 ? static_cast<float>(right.centreYSum / rightCount) : 0.5f;
                if (std::fabs(leftY - rightY) > 0.01f)
                    return leftY < rightY;
                const float leftX = left.validBoundsDraws > 0 ? static_cast<float>(left.centreXSum / leftCount) : 0.5f;
                const float rightX = right.validBoundsDraws > 0 ? static_cast<float>(right.centreXSum / rightCount) : 0.5f;
                if (std::fabs(leftX - rightX) > 0.01f)
                    return leftX < rightX;
                if (left.framesSeen != right.framesSeen)
                    return left.framesSeen > right.framesSeen;
                return leftRef.key < rightRef.key;
            });

        if (hunterCandidates.empty()) {
            selectedKey = 0;
            selectedElementId = 0;
            selectedCandidateIndex = 0;
            return;
        }

        auto selected = std::find_if(hunterCandidates.begin(), hunterCandidates.end(),
            [oldSelection](const HunterCandidateRef& value) { return value.key == oldSelection; });
        selectedCandidateIndex = selected != hunterCandidates.end()
            ? static_cast<std::size_t>(std::distance(hunterCandidates.begin(), selected)) : 0U;
        selectedKey = hunterCandidates[selectedCandidateIndex].key;
        selectedElementId = hunterCandidates[selectedCandidateIndex].representativeElementId;
    }

    void logHunterSelection(const char* action) const
    {
        if (!hunterEnabled) {
            LOG(LOG_MINIMAL, "RMG XR Hunter 0.7A.7: %s; hunter=off", action);
            return;
        }
        if (selectedKey == 0 || selectedElementId == 0 || hunterCandidates.empty()) {
            LOG(LOG_MINIMAL,
                "RMG XR Hunter 0.7A.7: %s; scope=%s filter=%s candidates=0",
                action, hunterScopeName(hunterScope), hunterFilterName(hunterFilter));
            return;
        }

        const auto found = globalRecords.find(selectedElementId);
        if (found == globalRecords.end())
            return;
        const GlobalRecord& record = found->second;
        const auto classification = globalClass(record);
        const RenderOverride value = selectedOverrideValue();
        const bool hasOverride = overrides.find(currentOverrideKey()) != overrides.end();
        LOG(LOG_MINIMAL,
            "RMG XR Hunter 0.7A.7: %s; scope=%s filter=%s item=%u/%u key=%016llx representative=%016llx class=%s primitive=%s mode=%s override=%s live=%s blink=%s isolate=%s",
            action,
            hunterScopeName(hunterScope),
            hunterFilterName(hunterFilter),
            static_cast<unsigned int>(selectedCandidateIndex + 1U),
            static_cast<unsigned int>(hunterCandidates.size()),
            static_cast<unsigned long long>(selectedKey),
            static_cast<unsigned long long>(record.elementId),
            className(classification.first),
            primitiveName(record.state.kind),
            renderModeName(value.mode),
            hasOverride ? "yes" : "no",
            renderModeIsLive(value.mode, record.state.kind, hunterScope) ? "yes" : "staged",
            hunterBlink ? "on" : "off",
            hunterIsolate ? "on" : "off");
    }

    void selectRelative(int direction)
    {
        rebuildHunterCandidates(true);
        if (hunterCandidates.empty()) {
            logHunterSelection("selection");
            return;
        }
        const std::size_t count = hunterCandidates.size();
        if (direction < 0)
            selectedCandidateIndex = (selectedCandidateIndex + count - 1U) % count;
        else
            selectedCandidateIndex = (selectedCandidateIndex + 1U) % count;
        selectedKey = hunterCandidates[selectedCandidateIndex].key;
        selectedElementId = hunterCandidates[selectedCandidateIndex].representativeElementId;
        logHunterSelection(direction < 0 ? "previous" : "next");
    }

    void cycleHunterFilter()
    {
        switch (hunterFilter) {
        case HunterFilter::HUD: hunterFilter = HunterFilter::Background; break;
        case HunterFilter::Background: hunterFilter = HunterFilter::World; break;
        case HunterFilter::World: hunterFilter = HunterFilter::Unknown; break;
        case HunterFilter::Unknown: hunterFilter = HunterFilter::All; break;
        case HunterFilter::All: hunterFilter = HunterFilter::HUD; break;
        }
        rebuildHunterCandidates(false);
        logHunterSelection("filter");
    }

    void queueHunterCommand(std::uint32_t command, std::uint64_t value)
    {
        std::lock_guard<std::mutex> lock(hunterBridgeMutex);
        if(command==RMGXR_HUNTER_COMMAND_PANIC_RESET)pendingHunterCommands.clear();
        pendingHunterCommands.push_back({command, value});
    }

    void finishTrace()
    {
        if(!trace.Active())return;
        const bool burst=traceBurst.Active();
        if(burst&&!fullTriangleTrace()){trace.Add("{\"kind\":\"omitted-triangle-draws\",\"count\":"+std::to_string(burstTriangles)+",\"boundary_rsp_busy\":"+(RSP.busy?"true":"false")+"}");}
        burstTriangles=0;
        if(!burst&&traceSearch.Retry(trace.HasSourceDraws())){
            trace.Cancel();traceRequested=true;return;
        }
        if(!burst&&!trace.HasSourceDraws())LOG(LOG_WARNING,"Inspector source search exhausted after 120 display-only frames; capture may contain only internal resolves");
        LOG(LOG_MINIMAL,"Inspector source frame search skipped %u display-only frames",traceSearch.Skipped());
        // Passive frame linkage: correlate capture boundaries with the host's
        // acquire/publish serial, without acquiring an image or changing state.
        std::uint64_t serial=0,pairs=0,hud=0;
        RMGXR_NativeStereo_GetDirectEyeStats(&serial,&pairs,&hud);
        const auto&d=rmgxr::telephoto::diagnostics;
        trace.Add("{\"kind\":\"native-boundary\",\"direct_serial\":"+std::to_string(serial)+
            ",\"draw_pairs\":"+std::to_string(pairs)+",\"hud_draws\":"+std::to_string(hud)+
            ",\"world_seen\":"+(rmgxr::overlay::gSharedPhase.world?"true":"false")+
            ",\"background_draws\":"+std::to_string(d.backgrounds)+",\"ground_draws\":"+std::to_string(d.grounded)+
            ",\"front_draws\":"+std::to_string(d.front)+",\"native_failed\":"+std::to_string(d.nativeFailed)+
            ",\"scene_focus\":"+std::to_string(rmgxr::telephoto::sceneFocus.DiagnosticFocus())+
            ",\"surface_samples\":"+std::to_string(rmgxr::telephoto::ground.SamplesForDiagnostics())+
            ",\"source_generation\":"+std::to_string(rmgxr::source_epoch::current.generation)+
            ",\"source_hud_reset_pending\":"+(rmgxr::source_epoch::current.hudPending?"true":"false")+"}");
        const std::string contents=trace.Finish();
        if(burst&&!traceBurst.Accept(contents.size())){LOG(LOG_WARNING,"0.94H raw burst stopped at 32MiB budget");return;}
        wchar_t userDataPath[PLUGIN_PATH_SIZE]{};api().GetUserDataPath(userDataPath);
        auto directory=std::filesystem::path(userDataPath)/"RMG-XR"/"RenderTraces";
        std::error_code error;std::filesystem::create_directories(directory,error);
        if(error){LOG(LOG_WARNING,"Inspector trace: output directory unavailable");return;}
        const auto stem=std::string(burst?"inspector-burst-":"inspector-")+timestampForFilename()+"-frame"+std::to_string(frameIndex);
        auto path=directory/(stem+".jsonl");
        for(unsigned n=1;std::filesystem::exists(path,error)&&!error;++n)path=directory/(stem+"-"+std::to_string(n)+".jsonl");
        // Pixel sets are one explicit non-burst boundary, never 64 full-size
        // readbacks. Metadata bursts remain lightweight and bounded.
        if(!burst||commandBurstFirstPixels){
            commandBurstFirstPixels=false;
            const auto prefix=(directory/path.stem()).u8string();
            const unsigned images=RMGXR_NativeStereo_CaptureComparison(prefix.c_str());
            std::ofstream manifest(directory/(path.stem().u8string()+"-images.json"),std::ios::binary);
            manifest<<"{\"frame\":"<<frameIndex<<",\"saved_mask\":"<<images<<",\"flat\":\"current desktop draw target before swap\",\"eyes\":\"same source boundary, before host final HUD composition\",\"hud\":\"separate RGBA with alpha PGM; no automatic pixel-difference score because projections differ\"}";
            LOG(LOG_MINIMAL,"1.04K CAPTURE-PIXELS frame=%u saved=%u prefix=%s",frameIndex,images,prefix.c_str());
        }
        std::ofstream file(path,std::ios::binary);file<<contents;
        LOG(file?LOG_MINIMAL:LOG_WARNING,"Inspector metadata trace %s: %s",file?"saved":"failed",path.u8string().c_str());
    }

    void queueProfileDocument(std::string game,std::string document,bool dirty){
        std::lock_guard<std::mutex> lock(hunterBridgeMutex);
        PendingHunterCommand pending;pending.command=hunter_profile::DraftCommand;pending.value=dirty;pending.expectedGame=std::move(game);pending.profileText=std::move(document);hunter_profile::QueueLatest(pendingHunterCommands,std::move(pending));
    }
    bool processBridgeCommands()
    {
        std::deque<PendingHunterCommand> commands;
        {
            std::lock_guard<std::mutex> lock(hunterBridgeMutex);
            commands.swap(pendingHunterCommands);
        }

        for (const PendingHunterCommand& pending : commands) {
            switch (pending.command) {
            case hunter_profile::DraftCommand: { // One complete UI draft, atomically installed on the render thread.
                hunter_profile::Profile parsed;std::string reason;
                if(!hunter_profile::ParseDraft(pending.expectedGame,activeGameName,pending.profileText,parsed,reason)){profileMessage="Preview rejected: "+reason;break;}
                decltype(overrides) replacement;for(auto&rule:parsed.rules)replacement.emplace(OverrideKey{rule.scope,rule.key},std::move(rule));
                overrides=std::move(replacement);profileEnabled=parsed.enabled;profileDirty=pending.value!=0;++profileRevision;
                profileMessage=profileDirty?"Unsaved shared draft preview. Save commits; Cancel restores the file.":"Saved profile synchronized with both editors.";break;
            }
            case RMGXR_HUNTER_COMMAND_CAPTURE_TRACE:
                traceSearch.Reset();traceBurst.Reset();autoCapture.Cancel();
                commandGeometryBurst=pending.value>1&&pending.value<=64;commandBurstFirstPixels=commandGeometryBurst;
                if(commandGeometryBurst){traceBurst.Arm(unsigned(pending.value));LOG(LOG_MINIMAL,"1.05J geometry capture armed: %u boundaries, 32MiB maximum",unsigned(pending.value));}
                if(!commandGeometryBurst)if(const char*p=std::getenv("RMG_XR_CAPTURE_BURST")){
                    char*end=nullptr;const long count=std::strtol(p,&end,10);
                    if(end!=p&&*end=='\0'&&count>1&&count<=64){traceBurst.Arm(unsigned(count));LOG(LOG_MINIMAL,"0.94H raw consecutive-display burst armed: %u boundaries, 32MiB maximum",unsigned(count));}
                }
                traceRequested=true;
                break;
            case RMGXR_HUNTER_COMMAND_SET_ENABLED:
                hunterEnabled = pending.value != 0;
                if (!hunterEnabled) {
                    hunterIsolate = false;
                    hunterHideSelected = false;
                    hunterBlink = false;
                    hunterColor = 0;
                }
                rebuildHunterCandidates(true);
                logHunterSelection(hunterEnabled ? "panel-enabled" : "panel-disabled");
                break;
            case RMGXR_HUNTER_COMMAND_PREVIOUS:
                if (hunterEnabled)
                    selectRelative(-1);
                break;
            case RMGXR_HUNTER_COMMAND_NEXT:
                if (hunterEnabled)
                    selectRelative(1);
                break;
            case RMGXR_HUNTER_COMMAND_SET_FILTER:
                if (pending.value <= static_cast<std::uint64_t>(HunterFilter::All)) {
                    hunterFilter = static_cast<HunterFilter>(pending.value);
                    rebuildHunterCandidates(false);
                    logHunterSelection("panel-filter");
                }
                break;
            case RMGXR_HUNTER_COMMAND_SET_BLINK:
                hunterBlink = hunterEnabled && pending.value != 0;
                flashSelection = 0;
                break;
            case RMGXR_HUNTER_COMMAND_SET_PREVIEW_EFFECT: {
                const auto mode = pending.value >> 24;
                hunterHideSelected = hunterEnabled && mode == RMGXR_HUNTER_PREVIEW_HIDE;
                hunterBlink = hunterEnabled && mode == RMGXR_HUNTER_PREVIEW_FLASH;
                hunterColor = hunterEnabled && (hunterBlink || mode == RMGXR_HUNTER_PREVIEW_COLOR)
                    ? static_cast<std::uint32_t>(pending.value & 0xffffffU) + 1U : 0U;
                flashSelection = 0;
                break;
            }
            case RMGXR_HUNTER_COMMAND_SET_HIDE_SELECTED:
                hunterHideSelected = hunterEnabled && pending.value != 0;
                break;
            case RMGXR_HUNTER_COMMAND_SET_COLOR:
                hunterColor = hunterEnabled && pending.value <= 0x1000000U ?
                    static_cast<std::uint32_t>(pending.value) : 0U;
                break;
            case RMGXR_HUNTER_COMMAND_SET_ISOLATE:
                hunterIsolate = hunterEnabled && pending.value != 0;
                logHunterSelection("panel-isolate");
                break;
            case RMGXR_HUNTER_COMMAND_FREEZE_LIST:
                freezeHunterList=pending.value!=0;break;
            case RMGXR_HUNTER_COMMAND_SELECT_KEY:
                for(std::size_t i=0;i<hunterCandidates.size();++i)if(hunterCandidates[i].key==pending.value){selectedCandidateIndex=i;selectedKey=pending.value;selectedElementId=hunterCandidates[i].representativeElementId;break;}
                break;
            case RMGXR_HUNTER_COMMAND_SELECT_INDEX:
                rebuildHunterCandidates(true);
                if (pending.value < hunterCandidates.size()) {
                    selectedCandidateIndex = static_cast<std::size_t>(pending.value);
                    selectedKey = hunterCandidates[selectedCandidateIndex].key;
                    selectedElementId = hunterCandidates[selectedCandidateIndex].representativeElementId;
                    logHunterSelection("panel-select");
                }
                break;
            case RMGXR_HUNTER_COMMAND_REFRESH:
                {const bool frozen=freezeHunterList;freezeHunterList=false;rebuildHunterCandidates(true);freezeHunterList=frozen;}
                break;
            case RMGXR_HUNTER_COMMAND_SET_SCOPE:
                if (pending.value <= RMGXR_HUNTER_SCOPE_ELEMENT) {
                    hunterScope = static_cast<std::uint32_t>(pending.value);
                    hunterIsolate = false;
                    rebuildHunterCandidates(false);
                    logHunterSelection("panel-scope");
                }
                break;
            case RMGXR_HUNTER_COMMAND_SET_RENDER_MODE:
                if(pending.value!=RMGXR_HUNTER_RENDER_DEFAULT_WORLD&&pending.value!=RMGXR_HUNTER_RENDER_SKIP&&!manual_draw::ManualClass(unsigned(pending.value))){
                    LOG(LOG_WARNING,"Inspector: incomplete composition mode is read-only/staged");break;
                }
                if (selectedKey != 0 && pending.value <= RMGXR_HUNTER_RENDER_MANUAL_BACKGROUND) {
                    if (pending.value == RMGXR_HUNTER_RENDER_DEFAULT_WORLD) {
                        auto&rule=ensureSelectedOverride();rule.mode=RMGXR_HUNTER_RENDER_DEFAULT_WORLD;rule.enabled=true;
                    } else {
                        auto&rule=ensureSelectedOverride();rule.mode=static_cast<std::uint32_t>(pending.value);rule.enabled=true;
                        if (pending.value == RMGXR_HUNTER_RENDER_HEADLOCKED_HUD)
                            hunterBlink = false;
                    }
                    logHunterSelection("panel-render-mode");
                }
                break;
            case RMGXR_HUNTER_COMMAND_RESET_OVERRIDE:
                if (selectedKey != 0) {
                    overrides.erase(currentOverrideKey());
                    profileDirty = true;
                    logHunterSelection("panel-reset-override");
                }
                break;
            case RMGXR_HUNTER_COMMAND_SET_DISTANCE:
                if (selectedKey != 0)
                    ensureSelectedOverride().distance = std::clamp(decodeCommandFloat(pending.value), 0.05f, 100.0f);
                break;
            case RMGXR_HUNTER_COMMAND_SET_SCALE:
                if (selectedKey != 0)
                    ensureSelectedOverride().scale = std::clamp(decodeCommandFloat(pending.value), 0.01f, 10.0f);
                break;
            case RMGXR_HUNTER_COMMAND_SET_OFFSET_X:
                if (selectedKey != 0)
                    ensureSelectedOverride().offsetX = std::clamp(decodeCommandFloat(pending.value), -2.0f, 2.0f);
                break;
            case RMGXR_HUNTER_COMMAND_SET_OFFSET_Y:
                if (selectedKey != 0)
                    ensureSelectedOverride().offsetY = std::clamp(decodeCommandFloat(pending.value), -2.0f, 2.0f);
                break;
            case RMGXR_HUNTER_COMMAND_SET_OPACITY:
                if (selectedKey != 0)
                    ensureSelectedOverride().opacity = std::clamp(decodeCommandFloat(pending.value), 0.0f, 1.0f);
                break;
            case RMGXR_HUNTER_COMMAND_SET_PROFILE_ENABLED:
                profileEnabled=pending.value!=0;profileDirty=true;profileMessage="Profile switch changed. Save to remember for this game.";
                break;
            case RMGXR_HUNTER_COMMAND_SAVE_PROFILE:
                saveProfile();
                break;
            case RMGXR_HUNTER_COMMAND_RELOAD_PROFILE:
                loadProfile();
                logHunterSelection("panel-reload-profile");
                break;
            case RMGXR_HUNTER_COMMAND_PANIC_RESET:
                trace.Cancel();traceRequested=false;traceBurst.Reset();autoCapture.Reset();burstTriangles=0;readyFrameHasHud=false;inspector::CancelRoute();manual_draw::Cancel();
                hunterEnabled=false;profileEnabled=false;
                overrides.clear();
                profileDirty = true;
                hunterBlink = false;
                hunterHideSelected = false;
                hunterColor = 0;
                hunterIsolate = false;
                pendingDrawRoute = RMGXR_HUNTER_DRAW_DEFAULT;
                overlayFrameHasDraws = false;
                overlayRouteParametersSet = false;
                {
                    std::lock_guard<std::mutex> lock(hunterBridgeMutex);
                    publishedOverlayFrame.valid = 0;
                    publishedOverlayFrame.texture = 0;
                    publishedOverlayFrame.width = 0;
                    publishedOverlayFrame.height = 0;
                }
                destroyOverlayTarget();
                LOG(LOG_WARNING,
                    "RMG XR Hunter 0.7A.7: PANIC RESET cleared all overrides and live overlay state.");
                rebuildHunterCandidates(true);
                break;
            default:
                break;
            }
        }
        return !commands.empty();
    }

    void updateHunterFlash(std::chrono::steady_clock::time_point now)
    {
        hunterFlashTint = 0;
        if (!hunterEnabled || !hunterBlink || selectedKey == 0) {
            flashSelection = 0;
            return;
        }
        if (flashSelection != selectedKey) {
            flashSelection = selectedKey;
            flashStart = now;
        }
        constexpr auto halfCycle = std::chrono::milliseconds(120);
        constexpr std::uint32_t defaultTint = 0xff32e6U + 1U;
        if ((now - flashStart) / halfCycle % 2 == 0)
            hunterFlashTint = hunterColor ? hunterColor : defaultTint;
    }

    void publishHunterSnapshot(bool publishCandidates = true)
    {
        RMGXRHunterState state{};
        state.structSize = sizeof(RMGXRHunterState);
        state.apiVersion = RMGXR_HUNTER_API_VERSION;
        state.sessionActive = sessionActive ? 1U : 0U;
        state.hunterEnabled = hunterEnabled ? 1U : 0U;
        state.blinkEnabled = hunterBlink ? 1U : 0U;
        state.isolateEnabled = hunterIsolate ? 1U : 0U;
        state.filter = static_cast<std::uint32_t>(hunterFilter);
        state.scope = hunterScope;
        state.frameIndex = frameIndex;
        state.candidateCount = static_cast<std::uint32_t>(hunterCandidates.size());
        state.selectedIndex = hunterCandidates.empty() ? 0U : static_cast<std::uint32_t>(selectedCandidateIndex);
        state.selectedKey = selectedKey;
        state.selectedElementId = selectedElementId;
        state.profileDirty = profileDirty ? 1U : 0U;
        state.profileEnabled=profileEnabled;state.profileRuleCount=unsigned(overrides.size());state.profileRevision=profileRevision;
        std::snprintf(state.gameName,sizeof(state.gameName),"%s",activeGameName.c_str());
        std::snprintf(state.profilePath,sizeof(state.profilePath),"%s",activeProfilePath.c_str());
        std::snprintf(state.profileMessage,sizeof(state.profileMessage),"%s",profileMessage.c_str());

        const auto selectedFound = overrides.find(currentOverrideKey());
        const RenderOverride selectedValue = selectedFound != overrides.end() ? selectedFound->second : RenderOverride{};
        state.selectedRenderMode = selectedValue.mode;
        state.selectedOverridePresent = selectedFound != overrides.end() ? 1U : 0U;
        const auto selectedRecordFound = globalRecords.find(selectedElementId);
        const PrimitiveKind selectedKind = selectedRecordFound != globalRecords.end()
            ? selectedRecordFound->second.state.kind : PrimitiveKind::Triangles;
        state.selectedModeIsLive = selectedFound!=overrides.end() && selectedValue.enabled && (hunterEnabled || profileEnabled) && (selectedValue.mode==RMGXR_HUNTER_RENDER_DEFAULT_WORLD||renderModeIsLive(selectedValue.mode, selectedKind, hunterScope)) ? 1U : 0U;
        state.distance = selectedValue.distance;
        state.scale = selectedValue.scale;
        state.offsetX = selectedValue.offsetX;
        state.offsetY = selectedValue.offsetY;
        state.opacity = selectedValue.opacity;

        std::vector<RMGXRHunterCandidate> candidates;
        if (publishCandidates)
            candidates.reserve(hunterCandidates.size());
        for (std::size_t index = 0; publishCandidates && index < hunterCandidates.size(); ++index) {
            const HunterCandidateRef& candidateRef = hunterCandidates[index];
            const auto found = globalRecords.find(candidateRef.representativeElementId);
            if (found == globalRecords.end())
                continue;

            const GlobalRecord& record = found->second;
            const auto classification = globalClass(record);
            const double validCount = static_cast<double>(std::max<std::uint64_t>(1, record.validBoundsDraws));
            const auto overrideFound = overrides.find({hunterScope, candidateRef.key});
            const RenderOverride overrideValue = overrideFound != overrides.end() ? overrideFound->second : RenderOverride{};

            RMGXRHunterCandidate candidate{};
            candidate.structSize = sizeof(RMGXRHunterCandidate);
            candidate.index = static_cast<std::uint32_t>(index);
            candidate.scope = hunterScope;
            candidate.key = candidateRef.key;
            candidate.elementId = record.elementId;
            candidate.pipelineId = record.pipelineId;
            candidate.materialId = record.materialId;
            candidate.renderMode = overrideValue.mode;
            candidate.overridePresent = overrideFound != overrides.end() ? 1U : 0U;
            candidate.modeIsLive = overrideFound!=overrides.end() && overrideValue.enabled && (hunterEnabled || profileEnabled) && (overrideValue.mode==RMGXR_HUNTER_RENDER_DEFAULT_WORLD||renderModeIsLive(overrideValue.mode, record.state.kind, hunterScope)) ? 1U : 0U;
            candidate.framesSeen = record.framesSeen;
            candidate.ageFrames = frameIndex >= record.lastSeenFrame ? frameIndex - record.lastSeenFrame : 0U;
            candidate.draws = record.draws;
            candidate.confidence = classification.second;
            candidate.minX = record.validBoundsDraws > 0 ? static_cast<float>(record.minXSum / validCount) : 0.0f;
            candidate.minY = record.validBoundsDraws > 0 ? static_cast<float>(record.minYSum / validCount) : 0.0f;
            candidate.maxX = record.validBoundsDraws > 0 ? static_cast<float>(record.maxXSum / validCount) : 0.0f;
            candidate.maxY = record.validBoundsDraws > 0 ? static_cast<float>(record.maxYSum / validCount) : 0.0f;
            candidate.centreX = record.validBoundsDraws > 0 ? static_cast<float>(record.centreXSum / validCount) : 0.5f;
            candidate.centreY = record.validBoundsDraws > 0 ? static_cast<float>(record.centreYSum / validCount) : 0.5f;
            candidate.averageArea = record.validBoundsDraws > 0 ? static_cast<float>(record.areaSum / validCount) : 0.0f;
            copyHunterLabel(candidate.className, sizeof(candidate.className), className(classification.first));
            copyHunterLabel(candidate.primitiveName, sizeof(candidate.primitiveName), primitiveName(record.state.kind));
            copyHunterLabel(candidate.targetName, sizeof(candidate.targetName), targetRoleName(record.state.targetRole));
            candidates.push_back(candidate);
        }
        std::vector<RMGXRHunterMaskElement> maskElements;
        const bool tracksHudMasks = hunterEnabled && sessionActive &&
            std::any_of(overrides.begin(), overrides.end(), [](const auto& entry) {
                return entry.second.enabled && entry.second.mode == RMGXR_HUNTER_RENDER_HEADLOCKED_HUD;
            });
        if (tracksHudMasks) for (const auto& pair : globalRecords) {
            const GlobalRecord& record = pair.second;
            const std::uint32_t age = frameIndex >= record.lastSeenFrame
                ? frameIndex - record.lastSeenFrame : 0U;
            if (age > 4U)
                continue;

            const bool rectLike = record.state.kind == PrimitiveKind::Rect ||
                                  record.state.kind == PrimitiveKind::TexRect;
            const bool safeTarget = record.state.targetRole == TargetRole::MainSized ||
                                    record.state.targetRole == TargetRole::Present;
            if (!rectLike || !safeTarget)
                continue;

            OverrideKey resolvedKey{};
            const RenderOverride* overrideValue = effectiveOverride(
                record.elementId, record.pipelineId, record.materialId, &resolvedKey);
            if (overrideValue == nullptr ||
                overrideValue->mode != RMGXR_HUNTER_RENDER_HEADLOCKED_HUD ||
                record.validBoundsDraws == 0) {
                continue;
            }

            const auto classification = globalClass(record);
            const double validCount = static_cast<double>(
                std::max<std::uint64_t>(1, record.validBoundsDraws));
            const float averageArea = static_cast<float>(record.areaSum / validCount);

            // An explicit Element override is trusted. Material/Pipeline
            // expansion is intentionally stricter so unrelated world draws
            // that happen to share state do not leak onto the HUD plane.
            if (resolvedKey.scope != RMGXR_HUNTER_SCOPE_ELEMENT) {
                const bool noDepth = record.state.depthCompare == 0 &&
                                     record.state.depthUpdate == 0;
                const float averageOrder = record.framesSeen > 0
                    ? static_cast<float>(record.lateOrderSum / record.framesSeen)
                    : 0.0f;
                const bool classifiedHud = classification.first == AutoClass::HUD &&
                                           classification.second >= 0.45f;
                const bool smallLateHudFallback = noDepth &&
                                                  averageArea <= 0.08f &&
                                                  averageOrder >= 0.55f;
                if ((!classifiedHud && !smallLateHudFallback) ||
                    !noDepth || averageArea > 0.25f)
                    continue;
            }

            RMGXRHunterMaskElement element{};
            element.structSize = sizeof(RMGXRHunterMaskElement);
            element.scope = resolvedKey.scope;
            element.ageFrames = age;
            element.key = resolvedKey.key;
            element.elementId = record.elementId;
            element.pipelineId = record.pipelineId;
            element.materialId = record.materialId;
            element.confidence = classification.second;
            element.minX = static_cast<float>(record.minXSum / validCount);
            element.minY = static_cast<float>(record.minYSum / validCount);
            element.maxX = static_cast<float>(record.maxXSum / validCount);
            element.maxY = static_cast<float>(record.maxYSum / validCount);
            element.distance = overrideValue->distance;
            element.scale = overrideValue->scale;
            element.offsetX = overrideValue->offsetX;
            element.offsetY = overrideValue->offsetY;
            element.opacity = overrideValue->opacity;
            copyHunterLabel(element.className, sizeof(element.className),
                            className(classification.first));
            copyHunterLabel(element.primitiveName, sizeof(element.primitiveName),
                            primitiveName(record.state.kind));
            copyHunterLabel(element.targetName, sizeof(element.targetName),
                            targetRoleName(record.state.targetRole));
            maskElements.push_back(element);
        }

        std::sort(maskElements.begin(), maskElements.end(),
            [](const RMGXRHunterMaskElement& left,
               const RMGXRHunterMaskElement& right) {
                if (left.scope != right.scope)
                    return left.scope < right.scope;
                if (left.key != right.key)
                    return left.key < right.key;
                if (std::fabs(left.minY - right.minY) > 0.001f)
                    return left.minY < right.minY;
                if (std::fabs(left.minX - right.minX) > 0.001f)
                    return left.minX < right.minX;
                return left.elementId < right.elementId;
            });

        {
            std::lock_guard<std::mutex> maskLock(gHunterMaskFeedMutex);
            gPublishedHunterMaskElements = std::move(maskElements);
        }

        std::lock_guard<std::mutex> lock(hunterBridgeMutex);
        if (publishCandidates)
            publishedHunterCandidates = std::move(candidates);
        state.candidateCount = static_cast<std::uint32_t>(publishedHunterCandidates.size());
        publishedHunterState = state;
    }

    int copyPublishedState(RMGXRHunterState* state) const
    {
        if (state == nullptr || state->structSize < sizeof(RMGXRHunterState))
            return 0;
        std::lock_guard<std::mutex> lock(hunterBridgeMutex);
        *state = publishedHunterState;
        return 1;
    }

    int copyPublishedCandidate(std::uint32_t index, RMGXRHunterCandidate* candidate) const
    {
        if (candidate == nullptr || candidate->structSize < sizeof(RMGXRHunterCandidate))
            return 0;
        std::lock_guard<std::mutex> lock(hunterBridgeMutex);
        if (index >= publishedHunterCandidates.size())
            return 0;
        *candidate = publishedHunterCandidates[index];
        return 1;
    }

#ifdef OS_WINDOWS
    static bool keyPressed(int virtualKey, bool& wasDown)
    {
        const bool down = (GetAsyncKeyState(virtualKey) & 0x8000) != 0;
        const bool pressed = down && !wasDown;
        wasDown = down;
        return pressed;
    }

    void processHunterHotkeys()
    {
        const bool h = keyPressed('H', keyHDown);
        const bool left = keyPressed(VK_LEFT, keyLeftDown);
        const bool right = keyPressed(VK_RIGHT, keyRightDown);
        const bool f = keyPressed('F', keyFDown);
        const bool b = keyPressed('B', keyBDown);
        const bool i = keyPressed('I', keyIDown);
        const bool modifiers = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0 &&
                               (GetAsyncKeyState(VK_MENU) & 0x8000) != 0;

        if (modifiers && h) {
            hunterEnabled = !hunterEnabled;
            hunterIsolate = false;
            if (hunterEnabled)
                rebuildHunterCandidates(false);
            else {
                selectedKey = 0;
                selectedElementId = 0;
            }
            logHunterSelection(hunterEnabled ? "enabled" : "disabled");
        }

        if ((frameIndex % 30U) == 0U)
            rebuildHunterCandidates(true);

        if (!hunterEnabled)
            return;

        if (modifiers && left)
            selectRelative(-1);
        if (modifiers && right)
            selectRelative(1);
        if (modifiers && f)
            cycleHunterFilter();
        if (modifiers && b) {
            hunterBlink = !hunterBlink;
            logHunterSelection("blink");
        }
        if (modifiers && i) {
            hunterIsolate = !hunterIsolate;
            logHunterSelection("isolate");
        }

    }
#else
    void processHunterHotkeys() {}
#endif

    void logSummary() const
    {
        std::array<std::uint32_t, 5> classCounts{{0, 0, 0, 0, 0}};
        std::unordered_set<std::uint64_t> pipelineIds;
        std::unordered_set<std::uint64_t> materialIds;
        std::vector<const GlobalRecord*> candidates;
        candidates.reserve(globalRecords.size());
        for (const auto& pair : globalRecords) {
            const auto classification = globalClass(pair.second);
            classCounts[static_cast<std::size_t>(classification.first)] += 1;
            pipelineIds.insert(pair.second.pipelineId);
            materialIds.insert(pair.second.materialId);
            candidates.push_back(&pair.second);
        }

        std::partial_sort(candidates.begin(), candidates.begin() + std::min(kSummaryCandidateCount, candidates.size()),
                          candidates.end(), [](const GlobalRecord* left, const GlobalRecord* right) {
            if (left->framesSeen != right->framesSeen)
                return left->framesSeen > right->framesSeen;
            if (left->draws != right->draws) return left->draws > right->draws;
            return left->elementId < right->elementId;
        });

        LOG(LOG_MINIMAL,
            "RMG XR Element Capture 0.7A.7: frame=%u draws=%llu stable-elements=%u materials=%u pipelines=%u classes[world=%u hud=%u far=%u fullscreen=%u unknown=%u] (capture active; live Skip may suppress and Headlocked may mirror eligible rect draws)",
            frameIndex,
            static_cast<unsigned long long>(totalDraws),
            static_cast<unsigned int>(globalRecords.size()),
            static_cast<unsigned int>(materialIds.size()),
            static_cast<unsigned int>(pipelineIds.size()),
            classCounts[static_cast<std::size_t>(AutoClass::World)],
            classCounts[static_cast<std::size_t>(AutoClass::HUD)],
            classCounts[static_cast<std::size_t>(AutoClass::FarBackground)],
            classCounts[static_cast<std::size_t>(AutoClass::FullscreenPass)],
            classCounts[static_cast<std::size_t>(AutoClass::Unknown)]);

        const std::size_t count = std::min(kSummaryCandidateCount, candidates.size());
        for (std::size_t index = 0; index < count; ++index) {
            const GlobalRecord& record = *candidates[index];
            const auto classification = globalClass(record);
            const float averageArea = record.validBoundsDraws > 0 ? static_cast<float>(record.areaSum / record.validBoundsDraws) : 0.0f;
            const float averageOrder = record.framesSeen > 0 ? static_cast<float>(record.lateOrderSum / record.framesSeen) : 0.0f;
            const float validRatio = record.draws > 0 ? static_cast<float>(record.validBoundsDraws) / static_cast<float>(record.draws) : 0.0f;
            LOG(LOG_MINIMAL,
                "RMG XR Element element=%016llx pipeline=%016llx class=%s confidence=%.2f primitive=%s frames=%u draws=%llu bounds=%.2f avg-area=%.3f max-area=%.3f avg-order=%.2f target=%s",
                static_cast<unsigned long long>(record.elementId),
                static_cast<unsigned long long>(record.pipelineId),
                className(classification.first),
                classification.second,
                primitiveName(record.state.kind),
                record.framesSeen,
                static_cast<unsigned long long>(record.draws),
                validRatio,
                averageArea,
                record.maxArea,
                averageOrder,
                targetRoleName(record.state.targetRole));
        }
    }

    void writeCsv() const
    {
        if (globalRecords.empty())
            return;

        wchar_t userDataPath[PLUGIN_PATH_SIZE]{};
        api().GetUserDataPath(userDataPath);
        if (!userDataPath[0]) {
            LOG(LOG_WARNING, "RMG XR Element Capture: no configured capture directory; report not saved.");
            return;
        }
        const auto directory = std::filesystem::path(userDataPath) / "RMG-XR" / "ElementCaptures";
        const auto stem = sanitiseFileComponent(RSP.romname, sizeof(RSP.romname)) + "-" + timestampForFilename();
        std::filesystem::path path;
        std::error_code error;
        const bool saved = capture_file::PublishComplete(directory, stem, "-stable-elements.csv",
            [&](std::ostream& stream) {
        stream << "schema,element_id,pipeline_id,material_id,raw_signature_sample,class,confidence,primitive,target_role,frames_seen,draws,vertices,bounds_valid_ratio,avg_area,max_area,avg_draw_order,avg_min_x,avg_min_y,avg_max_x,avg_max_y,avg_center_x,avg_center_y,position_variance,avg_width,avg_height,size_variance,combiner_mux,other_mode,geometry_mode,color_format,color_size,color_width,color_height,texture_format,texture_size,texture_width,color_target_variants,depth_target_variants,texture_source_variants,tile0_source_variants,tile1_source_variants,color_image_sample,depth_image_sample,texture_image_sample,tile0_address_sample,tile1_address_sample,tile0_tmem,tile1_tmem,uses_texture,uses_shade,texrect,depth_compare,depth_update\n";

        std::vector<const GlobalRecord*> records;
        records.reserve(globalRecords.size());
        for (const auto& pair : globalRecords)
            records.push_back(&pair.second);
        std::sort(records.begin(), records.end(), [](const GlobalRecord* left, const GlobalRecord* right) {
            return left->elementId < right->elementId;
        });

        for (const GlobalRecord* record : records) {
            const auto classification = globalClass(*record);
            const double validCount = static_cast<double>(std::max<std::uint64_t>(1, record->validBoundsDraws));
            const float validRatio = record->draws > 0 ? static_cast<float>(record->validBoundsDraws) / static_cast<float>(record->draws) : 0.0f;
            const float averageArea = record->validBoundsDraws > 0 ? static_cast<float>(record->areaSum / validCount) : 0.0f;
            const float averageOrder = record->framesSeen > 0 ? static_cast<float>(record->lateOrderSum / record->framesSeen) : 0.0f;
            const float avgMinX = record->validBoundsDraws > 0 ? static_cast<float>(record->minXSum / validCount) : 0.0f;
            const float avgMinY = record->validBoundsDraws > 0 ? static_cast<float>(record->minYSum / validCount) : 0.0f;
            const float avgMaxX = record->validBoundsDraws > 0 ? static_cast<float>(record->maxXSum / validCount) : 0.0f;
            const float avgMaxY = record->validBoundsDraws > 0 ? static_cast<float>(record->maxYSum / validCount) : 0.0f;
            const float avgCentreX = record->validBoundsDraws > 0 ? static_cast<float>(record->centreXSum / validCount) : 0.5f;
            const float avgCentreY = record->validBoundsDraws > 0 ? static_cast<float>(record->centreYSum / validCount) : 0.5f;
            const float avgWidth = record->validBoundsDraws > 0 ? static_cast<float>(record->widthSum / validCount) : 0.0f;
            const float avgHeight = record->validBoundsDraws > 0 ? static_cast<float>(record->heightSum / validCount) : 0.0f;
            const float positionVariance = std::sqrt(safeVariance(record->centreXSum, record->centreXSquares, record->validBoundsDraws) +
                                                     safeVariance(record->centreYSum, record->centreYSquares, record->validBoundsDraws));
            const float sizeVariance = std::sqrt(safeVariance(record->widthSum, record->widthSquares, record->validBoundsDraws) +
                                                 safeVariance(record->heightSum, record->heightSquares, record->validBoundsDraws));

            stream << "0.7A.7,";
            stream << std::hex << std::setfill('0') << std::setw(16) << record->elementId << ','
                   << std::setw(16) << record->pipelineId << ','
                   << std::setw(16) << record->materialId << ','
                   << std::setw(16) << record->rawSignatureSample << std::dec << ','
                   << className(classification.first) << ','
                   << std::fixed << std::setprecision(4) << classification.second << ','
                   << primitiveName(record->state.kind) << ','
                   << targetRoleName(record->state.targetRole) << ','
                   << record->framesSeen << ','
                   << record->draws << ','
                   << record->vertices << ','
                   << validRatio << ','
                   << averageArea << ','
                   << record->maxArea << ','
                   << averageOrder << ','
                   << avgMinX << ',' << avgMinY << ',' << avgMaxX << ',' << avgMaxY << ','
                   << avgCentreX << ',' << avgCentreY << ',' << positionVariance << ','
                   << avgWidth << ',' << avgHeight << ',' << sizeVariance << ','
                   << "0x" << std::hex << std::setw(16) << record->state.combinerMux << std::dec << ','
                   << "0x" << std::hex << std::setw(16) << record->state.otherMode << std::dec << ','
                   << "0x" << std::hex << std::setw(8) << record->state.geometryMode << std::dec << ','
                   << record->state.colourImageFormat << ','
                   << record->state.colourImageSize << ','
                   << record->state.colourImageWidth << ','
                   << record->state.colourImageHeight << ','
                   << record->state.textureImageFormat << ','
                   << record->state.textureImageSize << ','
                   << record->state.textureImageWidth << ','
                   << record->colourTargets.size() << ','
                   << record->depthTargets.size() << ','
                   << record->textureSources.size() << ','
                   << record->tile0Sources.size() << ','
                   << record->tile1Sources.size() << ','
                   << "0x" << std::hex << std::setw(8) << record->state.colourImageAddress << std::dec << ','
                   << "0x" << std::hex << std::setw(8) << record->state.depthImageAddress << std::dec << ','
                   << "0x" << std::hex << std::setw(8) << record->state.textureImageAddress << std::dec << ','
                   << "0x" << std::hex << std::setw(8) << record->state.tiles[0].address << std::dec << ','
                   << "0x" << std::hex << std::setw(8) << record->state.tiles[1].address << std::dec << ','
                   << record->state.tiles[0].tmem << ','
                   << record->state.tiles[1].tmem << ','
                   << static_cast<unsigned int>(record->state.usesTexture) << ','
                   << static_cast<unsigned int>(record->state.usesShade) << ','
                   << static_cast<unsigned int>(record->state.texrect) << ','
                   << static_cast<unsigned int>(record->state.depthCompare) << ','
                   << static_cast<unsigned int>(record->state.depthUpdate) << '\n';
        }

            }, path, error);
        if (!saved) {
            LOG(LOG_WARNING, "RMG XR Element Capture: report not saved (%d).", error.value());
            return;
        }
        LOG(LOG_MINIMAL, "RMG XR Element Capture 0.7A.7: saved %u stable elements to %s",
            static_cast<unsigned int>(globalRecords.size()), path.u8string().c_str());
    }
};

ElementTracker& ElementTracker::get()
{
    static ElementTracker tracker;
    return tracker;
}

ElementTracker::ElementTracker()
    : m_impl(new Impl())
{
}

ElementTracker::~ElementTracker()
{
    delete m_impl;
}

void ElementTracker::beginSession()
{
    m_impl->enabled = m_impl->readEnabled();
    m_impl->reset();
    m_impl->loadProfile();
    m_impl->enabled = m_impl->enabled || (m_impl->profileEnabled && std::any_of(m_impl->overrides.begin(),m_impl->overrides.end(),[](const auto&pair){return hunter_profile::ActiveSkip(pair.second,true,false)|| (pair.second.enabled&&manual_draw::ManualClass(pair.second.mode));}));
    m_impl->sessionActive = m_impl->enabled;
    if (m_impl->enabled) {
        LOG(LOG_MINIMAL,
            "RMG XR Hunter 1.06C: shared profile draft, atomic complete preview, stable-key frozen list; same-tick native draws, no display-list replay.");
        m_impl->rebuildHunterCandidates(false);
    }
    m_impl->publishHunterSnapshot();
}

void ElementTracker::endSession()
{
    if (!m_impl->sessionActive)
        return;
    if (!m_impl->frameRecords.empty() || m_impl->trace.Active())
        endFrame();
    LOG(m_impl->renderThreadProbeFailures == 0U ? LOG_MINIMAL : LOG_WARNING,
        "RMG XR Render-Thread Bridge 0.7A.8-R2: session summary probes=%llu pass=%u fail=%u (depth-mask round-trip; no draw)",
        static_cast<unsigned long long>(m_impl->renderThreadProbeSequence),
        m_impl->renderThreadProbeSuccesses,
        m_impl->renderThreadProbeFailures);
    m_impl->logSummary();
    m_impl->writeCsv();
    m_impl->sessionActive = false;
    m_impl->hunterEnabled = false;
    m_impl->hunterIsolate = false;
    m_impl->hunterHideSelected = false;
    {
        std::lock_guard<std::mutex> lock(m_impl->hunterBridgeMutex);
        m_impl->publishedOverlayFrame.valid = 0;
        m_impl->publishedOverlayFrame.texture = 0;
        m_impl->publishedOverlayFrame.width = 0;
        m_impl->publishedOverlayFrame.height = 0;
    }
    m_impl->destroyOverlayTarget();
    m_impl->publishHunterSnapshot();
}

void ElementTracker::endFrame()
{
    perf::Scope inspectorTiming(perf::Bucket::InspectorFrame);
    if (!m_impl->enabled || !m_impl->sessionActive)
        return;

    m_impl->finishTrace();
    m_impl->mergeFrame();
    // Publish before the desktop swap. VidExt calls OpenXR immediately after
    // DisplayWindow::endFrame, while this shared texture is still valid.
    m_impl->publishOverlaySnapshot();
    ++m_impl->frameIndex;
    if (m_impl->frameIndex == 1U)
        m_impl->runRenderThreadBridgeProbe("first-presented-frame");
    else if (m_impl->frameIndex == 300U)
        m_impl->runRenderThreadBridgeProbe("five-second-stability-check");
    else if (m_impl->frameIndex == 600U)
        m_impl->runRenderThreadBridgeProbe("ten-second-stability-check");
    const bool hunterChanged = m_impl->processBridgeCommands();
    m_impl->processHunterHotkeys();
    const auto now = std::chrono::steady_clock::now();
    m_impl->updateHunterFlash(now);
    const char*autoReady=std::getenv("RMG_XR_CAPTURE_AUTO_READY");
    const bool splitMode=autoReady&&autoReady[0]=='2';
    const bool ready=rmgxr::telephoto::ground.ReadyForDiagnostics();
    const bool world=rmgxr::overlay::gSharedPhase.world;
    const bool capture=splitMode?m_impl->autoCapture.ObserveSplit(true,ready,world,m_impl->readyFrameHasHud):
        m_impl->autoCapture.Observe(autoReady&&autoReady[0]=='1',ready,world&&m_impl->readyFrameHasHud);
    if(capture){
        m_impl->traceSearch.Reset();m_impl->traceBurst.Arm(64);m_impl->traceRequested=true;
        LOG(LOG_MINIMAL,"0.94I.1 automatic lean raster burst armed: split=%u after 60 ready world/HUD updates",unsigned(splitMode));
    }
    m_impl->readyFrameHasHud=false;
    if(m_impl->traceBurst.Active())m_impl->traceRequested=true;
    if(m_impl->traceRequested){m_impl->trace.Begin(m_impl->frameIndex);m_impl->traceRequested=false;}
    const bool publishCandidates = hunterChanged ||
        now - m_impl->lastCandidateSnapshot >= std::chrono::milliseconds(250);
    if (publishCandidates)
        m_impl->lastCandidateSnapshot = now;
    m_impl->publishHunterSnapshot(publishCandidates);
    if (m_impl->frameIndex == kSummaryFirstFrame ||
        (m_impl->frameIndex > kSummaryFirstFrame && (m_impl->frameIndex % kSummaryInterval) == 0)) {
        m_impl->logSummary();
    }
    m_impl->frameRecords.clear();
    m_impl->drawIndex = 0;
    m_impl->overlayFrameHasDraws = false;
    m_impl->overlayRouteParametersSet = false;
    m_impl->overlayNeedsClear = true;
    m_impl->pendingDrawRoute = RMGXR_HUNTER_DRAW_DEFAULT;
}

RMGXRHunterDrawRoute ElementTracker::recordTriangles(const graphics::Context::DrawTriangleParameters& params)
{
    inspector::currentTint = 0;
    perf::Scope inspectorTiming(perf::Bucket::InspectorDraw);
    inspector::CancelRoute();manual_draw::Cancel();
    if (!m_impl->enabled || !m_impl->sessionActive || params.vertices == nullptr || params.verticesCount == 0)
        return RMGXR_HUNTER_DRAW_DEFAULT;

    Bounds bounds;
    for (std::uint32_t index = 0; index < params.verticesCount; ++index)
        bounds.addClip(params.vertices[index].x, params.vertices[index].y, params.vertices[index].w);

    if(m_impl->trace.Active()&&!m_impl->fullTriangleTrace())++m_impl->burstTriangles;
    SignatureState state = captureState(PrimitiveKind::Triangles, params.combiner, false,m_impl->trace.Active());
    state.preclipRoute=params.rmgxrRoute;state.xrFlags=params.rmgxrPresentedBitmap?64U:0U;
    inspector::TriangleEvidence evidence;
    if(m_impl->trace.Active()&&m_impl->fullTriangleTrace())evidence=inspector::TriangleEvidence::Read(params,&gSP.matrix.projection[0][0]);
    return m_impl->addRecord(state, bounds, params.elements != nullptr ? params.elementsCount : params.verticesCount,
        m_impl->trace.Active()?&evidence:nullptr,nullptr,m_impl->trace.Active()?&params:nullptr);
}

RMGXRHunterDrawRoute ElementTracker::recordRects(const graphics::Context::DrawRectParameters& params)
{
    inspector::currentTint = 0;
    perf::Scope inspectorTiming(perf::Bucket::InspectorDraw);
    inspector::CancelRoute();manual_draw::Cancel();
    if (params.vertices == nullptr || params.verticesCount == 0)
        return RMGXR_HUNTER_DRAW_DEFAULT;
    const PrimitiveKind kind = params.texrect ? PrimitiveKind::TexRect : PrimitiveKind::Rect;
    if (!m_impl->enabled || !m_impl->sessionActive) {
        // The saved pipeline is an untextured rectangle. With the inspector
        // off there is no need to collect any other geometry or draw history.
        if (paper_tabletop::camera.active && kind == PrimitiveKind::Rect &&
            hidePaperPanel(makePipelineId(captureState(kind, params.combiner, false))))
            return manual_draw::Route(false, true);
        return RMGXR_HUNTER_DRAW_DEFAULT;
    }

    if(params.rmgxrHud&&!params.rmgxrBackdrop)m_impl->readyFrameHasHud=true;
    const Bounds bounds = rectBounds(params.vertices, params.verticesCount);
    SignatureState state = captureState(kind, params.combiner, params.texrect,m_impl->trace.Active());
    state.rasterCommand=params.rmgxrRasterCommand.copy?params.rmgxrRasterCommand:raster_panorama::drawTile.command;
    state.rasterRect={params.vertices[0].x,params.vertices[0].y,params.vertices[params.verticesCount-1].x,params.vertices[params.verticesCount-1].y};
    state.xrFlags=(params.rmgxrLateRasterBackdrop?128U:0U)|(params.rmgxrSampledPanelUi?64U:0U)|(params.rmgxrCpuPresentation?32U:0U)|(params.rmgxrCopyPass?1U:0U)|(params.rmgxrHud?2U:0U)|
        (params.rmgxrBackdrop?4U:0U)|(params.rmgxrRasterWorld?8U:0U)|(params.rmgxrVeil?16U:0U);
    return m_impl->addRecord(state, bounds, params.verticesCount, nullptr, params.verticesCount==4?params.vertices:nullptr);
}

RMGXRHunterDrawRoute ElementTracker::recordLine(float /*width*/, const SPVertex* vertices)
{
    inspector::currentTint = 0;
    perf::Scope inspectorTiming(perf::Bucket::InspectorDraw);
    inspector::CancelRoute();manual_draw::Cancel();
    if (!m_impl->enabled || !m_impl->sessionActive || vertices == nullptr)
        return RMGXR_HUNTER_DRAW_DEFAULT;

    Bounds bounds;
    bounds.addClip(vertices[0].x, vertices[0].y, vertices[0].w);
    bounds.addClip(vertices[1].x, vertices[1].y, vertices[1].w);
    const SignatureState state = captureState(PrimitiveKind::Line, nullptr, false);
    return m_impl->addRecord(state, bounds, 2);
}

bool ElementTracker::beginMirroredDraw(RMGXRHunterDrawRoute route)
{
    return m_impl->beginMirroredDraw(route);
}

void ElementTracker::endMirroredDraw()
{
    m_impl->endMirroredDraw();
}

int ElementTracker::getHunterState(RMGXRHunterState* state) const
{
    return m_impl->copyPublishedState(state);
}

int ElementTracker::getHunterCandidate(std::uint32_t index, RMGXRHunterCandidate* candidate) const
{
    return m_impl->copyPublishedCandidate(index, candidate);
}

int ElementTracker::getOverlayFrame(RMGXRHunterOverlayFrame* frame) const
{
    return m_impl->copyPublishedOverlayFrame(frame);
}

int ElementTracker::previewHunterProfile(const char* game,const char* csv,std::uint32_t bytes,std::uint32_t dirty){
    if(!game||!csv||bytes==0||bytes>4*1024*1024||dirty>1)return 0;
    std::size_t length=0;while(length<64&&game[length])++length;if(length==0||length==64)return 0;
    std::string document(csv,bytes);hunter_profile::Profile parsed;std::string reason;std::istringstream input(document);
    if(!hunter_profile::Read(input,parsed,reason))return 0;
    m_impl->queueProfileDocument(std::string(game,length),std::move(document),dirty!=0);return 1;
}
int ElementTracker::sendHunterCommand(std::uint32_t command, std::uint64_t value)
{
    if (command > RMGXR_HUNTER_COMMAND_SET_PREVIEW_EFFECT)
        return 0;
    m_impl->queueHunterCommand(command, value);
    return 1;
}

int CopyPublishedMaskElementCount(std::uint32_t* count)
{
    if (count == nullptr)
        return 0;
    std::lock_guard<std::mutex> lock(gHunterMaskFeedMutex);
    *count = static_cast<std::uint32_t>(gPublishedHunterMaskElements.size());
    return 1;
}

int CopyPublishedMaskElement(std::uint32_t index, RMGXRHunterMaskElement* element)
{
    if (element == nullptr || element->structSize < sizeof(RMGXRHunterMaskElement))
        return 0;
    std::lock_guard<std::mutex> lock(gHunterMaskFeedMutex);
    if (index >= gPublishedHunterMaskElements.size())
        return 0;
    *element = gPublishedHunterMaskElements[index];
    return 1;
}

} // namespace rmgxr

RMGXR_HUNTER_EXPORT int RMGXR_HUNTER_CALL RMGXR_Hunter_GetState(RMGXRHunterState* state)
{
    return rmgxr::ElementTracker::get().getHunterState(state);
}

RMGXR_HUNTER_EXPORT int RMGXR_HUNTER_CALL RMGXR_Hunter_GetCandidate(std::uint32_t index, RMGXRHunterCandidate* candidate)
{
    return rmgxr::ElementTracker::get().getHunterCandidate(index, candidate);
}

RMGXR_HUNTER_EXPORT int RMGXR_HUNTER_CALL RMGXR_Hunter_GetOverlayFrame(RMGXRHunterOverlayFrame* frame)
{
    return rmgxr::ElementTracker::get().getOverlayFrame(frame);
}

RMGXR_HUNTER_EXPORT int RMGXR_HUNTER_CALL RMGXR_Hunter_GetMaskElementCount(std::uint32_t* count)
{
    return rmgxr::CopyPublishedMaskElementCount(count);
}

RMGXR_HUNTER_EXPORT int RMGXR_HUNTER_CALL RMGXR_Hunter_GetMaskElement(std::uint32_t index, RMGXRHunterMaskElement* element)
{
    return rmgxr::CopyPublishedMaskElement(index, element);
}

RMGXR_HUNTER_EXPORT int RMGXR_HUNTER_CALL RMGXR_Hunter_PreviewProfile(const char*game,const char*csv,std::uint32_t bytes,std::uint32_t dirty){return rmgxr::ElementTracker::get().previewHunterProfile(game,csv,bytes,dirty);}

RMGXR_HUNTER_EXPORT int RMGXR_HUNTER_CALL RMGXR_Hunter_Command(std::uint32_t command, std::uint64_t value)
{
    return rmgxr::ElementTracker::get().sendHunterCommand(command, value);
}
