#include "RMGXRScreenDepthGeometry.h"
#include "RMGXRTooiePuzzle.h"
#include "RMGXRSplitRasterBaseGpu.h"
#include "RMGXRStereoWindow.h"
#include "RMGXRFramebufferRestore.h"
#include "RMGXRBanjoDraw.h"
#include "RMGXRHudSourceOwner.h"
#include "RMGXRViewportDepth.h"
#include "RMGXRCameraOriginImage.h"
#include "RMGXRSampledPanelUi.h"
#include "RMGXRPrimitiveClipDepth.h"
#pragma once
#include "../../RMGXRInspectorDiagnostics.h"
#include "RMGXRCoplanarLayers.h"
#include "RMGXROrthographicFaces.h"
#include "RMGXRPresentedBitmap.h"
#include "RMGXRMixedReality.h"
#include "RMGXRSceneCameraLock.h"
#include "RMGXRDK64CameraLoop.h"
#include <cstdlib>
#include "RMGXRDisplayListCamera.h"
#include "RMGXRPaperDialogue.h"
#include "RMGXRPaperRoomSky.h"
#include "RMGXRPaperActors.h"
#include "RMGXRPaperTabletopHide.h"
#include "RMGXRFrameEnvironment.h"
#include "RMGXRRasterPanorama.h"
#include "RMGXRFlatRepeat.h"
#include "RMGXRBackdropScreen.h"
#include "RMGXRTelephotoFit.h"
#include "RMGXRVisitedBoard.h"
#include "RMGXRSourceCompletion.h"
#include "RMGXREyeRasterState.h"
#include "RMGXRNativeEyeCull.h"
#include "Textures.h"
#include "FrameBuffer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>

#include <Log.h>
#include "RMGXRDepthVolume.h"
#include "RMGXROffsetSky.h"
#include "RMGXRWorldLensScale.h"
#include "RMGXRGameCameraZoom.h"
#include "RMGXRSourceBand.h"
#include "RMGXRCoordinateBanks.h"
#include "RMGXREncodedUnitBanks.h"
#include "GLFunctions.h"
#include "RMGXRScreenDepthProbe.h"
#include "RMGXRScreenDepthSurface.h"
#include "RMGXRPrimitiveSurface.h"
#include "RMGXRPrimitiveRasterAnchor.h"
#include "RMGXRSourceDepthMask.h"
#include "NativeCachedColorDepthApi.hpp"
#include "DepthBuffer.h"
#include "NativeDepthVolumeApi.hpp"
#include "RMGXRDirectEyeAPI.h"
#include "RMGXRInspectorRoutes.h"
#include "RMGXRUniformLocations.h"
#include "RMGXRPerfTiming.h"
#include "RMGXRDirectRasterMapping.h"
#include <VI.h>
#include <gSP.h>
#include <Config.h>
#include "RMGXRNativeCameraMath.h"
#include "RMGXRHudInterleave.h"
#include "RMGXRHudBlendPolicy.h"
#include "RMGXRMixedRasterSky.h"
#include "RMGXRBillboardMath.h"
#include "RMGXRSparseMotion.h"
#include "RMGXRSparseSphere.h"
#include "RMGXRNativeOverlayPolicy.h"
#include <N64.h>
#include "RMGXRNativeSkyMath.h"
#include "RMGXRTiledPanorama.h"

#include "RMGXRGameCameraPolicy.h"
#include "RMGXRForcedProjection.h"
#include "RMGXRBackdropMath.h"
#include "RMGXREnvironmentMesh.h"
#include "RMGXRFarCanvas.h"
#include "RMGXRProjectiveSky.h"
#include "RMGXRSourceSurround.h"
#include "RMGXRScreenGeometryMath.h"
#include "RMGXRScreenAttachments.h"
#include "RMGXRWorldAimSurface.h"
#include "RMGXRStageRasterOverlay.h"
#include "Graphics/Context.h"
#include "RMGXRDeferredRasterClear.h"

#include <RSP.h>
#include <GBI.h>
#include <cstdio>


namespace rmgxr::native_stereo_probe {
inline depth_volume::NativeApi gDepthVolumeApi;
inline depth_volume::StencilVolume<depth_volume::NativeApi> gDepthVolumeGpu;
inline depth_volume::Pair gDepthVolumePair;
inline unsigned gDepthVolumeCull=0;
inline bool DepthVolumesEnabled(){
 static const bool enabled=[] {const char*p=std::getenv("RMG_XR_EXPERIMENTAL_DEPTH_VOLUMES");return p&&p[0]=='1';}();
 static unsigned notes=0;if(notes++==0)LOG(LOG_MINIMAL,"0.99B.1 VOLUME-ENABLE requested=%u blend-api=%u attachment-api=%u",unsigned(enabled),unsigned(ptrBlendEquationSeparate!=nullptr),unsigned(ptrGetFramebufferAttachmentParameteriv!=nullptr));
 return enabled&&ptrBlendEquationSeparate&&ptrGetFramebufferAttachmentParameteriv;
}
template<class P>inline depth_volume::Tag DepthVolumeTag(const P&p){
 const bool enabled=DepthVolumesEnabled();const bool eligible=enabled&&!RSP.LLE&&p.combiner&&!p.combiner->usesTexture()&&gDP.otherMode.depthCompare&&!gDP.otherMode.depthUpdate;
 const auto tag=depth_volume::Describe(p,eligible);
 if(gDP.colorImage.address==gDP.depthImageAddress&&p.vertices&&p.verticesCount>=3&&gDP.otherMode.depthCompare&&!gDP.otherMode.depthUpdate){static unsigned notes=0;if(notes++<8)LOG(LOG_MINIMAL,"0.99B.1 VOLUME-TAG eligible=%u key=%llu refs=%u texture=%u lle=%u alpha=%.6f modify=%x",unsigned(eligible),(unsigned long long)tag.key,p.elements?p.elementsCount:p.verticesCount,unsigned(gSP.texture.on),unsigned(RSP.LLE),p.vertices[0].a,p.vertices[0].modify);}
 return tag;
}
namespace panorama=::rmgxr::panorama;namespace two_d=::rmgxr::two_d;
inline GLint UniformLocation(GLuint program,uniform_locations::Slot slot){
 return uniform_locations::Local().Get(program,slot,[](unsigned id,const char*name){return glGetUniformLocation(id,name);});
}
inline void SetIntegerUniform(GLuint program,uniform_locations::Slot slot,int value){
 uniform_locations::Local().SetInteger(program,slot,value,[](unsigned id,const char*name){return glGetUniformLocation(id,name);},[](int location,int v){glUniform1i(location,v);});
}
inline void SetFloat3Uniform(GLuint program,uniform_locations::Slot slot,const float*value){
 uniform_locations::Local().SetFloat3(program,slot,value,[](unsigned id,const char*name){return glGetUniformLocation(id,name);},[](int location,const float*v){glUniform3fv(location,1,v);});
}




constexpr const char* kMarker =
    "RMG XR 0.11A.1 Stable Published Eye Frames active: triple-buffered 1600x1200 left/right raster banks are published only at GLideN64 frame boundaries; OpenXR never samples the bank currently being drawn.";

inline std::uint32_t kEyeWidth = 1600U;
inline std::uint32_t kEyeHeight = 1200U;
constexpr std::uint32_t kBankCount = 3U;
constexpr std::uint32_t kApiVersion = 0x00110A01U;

struct EyeFrame
{
    std::uint32_t version = kApiVersion;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::uint32_t framebuffer = 0;
    std::uint32_t colorTexture = 0;
    std::uint32_t depthTexture = 0;
    std::uint64_t frameSerial = 0;
};

using EyeHandlePair = std::array<GLuint, 2>;

inline std::array<EyeHandlePair, kBankCount> gEyeFramebuffers{};
inline std::array<EyeHandlePair, kBankCount> gEyeColorTextures{};
inline std::array<EyeHandlePair, kBankCount> gEyeDepthTextures{};
inline std::array<std::uint64_t, kBankCount> gBankSerials{0, 0, 0};

inline RMGXRBeginDirectEye gBeginDirectEye = nullptr;
inline void* gDirectUser = nullptr;
inline void* gSourceCompletionUser=nullptr;
inline int(*gCompleteSourceFrame)(void*)=nullptr;
inline ::rmgxr::source_completion::Policy gSourceCompletion;
inline bool gDeferSourcePresent=false;
inline void PublishFrame(bool force=false,const FrameBuffer* presented=nullptr);

inline bool gExternalTargets = false;
inline bool gMrMetadataPending=true;
inline ::rmgxr::camera_lock::Tracker gSceneCameraLock;
inline ::rmgxr::dk64_camera_loop::Detector gDK64Loop;
inline unsigned gMixedRealityMode=0,gMixedRealityHideBackdrop=mixed_reality::HideMrBackdrop;
inline void ApplyBackdropPolicy(const RMGXRDirectEyeFrame& frame){
    const unsigned mode=mixed_reality::ClampMode(frame.mixedRealityMode);
    const unsigned flags=frame.mixedRealityHideBackdrop;
    if(mode!=gMixedRealityMode || flags!=gMixedRealityHideBackdrop){
        LOG(LOG_MINIMAL,"XR backdrop mode=%u visibility flags=%u hide sky=%u",
            mode,flags,unsigned(mixed_reality::Hide(mode,flags)));
        gMixedRealityMode=mode;
        gMixedRealityHideBackdrop=flags;
    }
}
inline std::uint32_t gMixedRealityKeyRgb=mixed_reality::DefaultKeyRgb;
inline bool SourceCompletionEnabled(){
 return gCompleteSourceFrame&&gExternalTargets&&gMixedRealityMode==0;
}
inline std::uint64_t gDirectSerial = 0, gDirectPairs = 0;
inline std::array<std::array<GLfloat,16>,2> gDirectProjection{};
inline float gManualPlaneDistance=2.5f,gManualPlaneWidth=2.f,gManualGameUnits=100.f;
inline std::array<float,3> gHeadPositionGame{};
inline GLuint gHudFramebuffer=0;
inline unsigned gHudWidth=0,gHudHeight=0;
inline std::uint64_t gDirectHudDraws=0;
inline paper_dialogue::Frame gPaperDialogue;
inline paper_tabletop::RoomSky gPaperSky;
inline camera::Matrix gPaperSkyAdjustment{};
inline void FinishPaperStage(){
    gPaperSky.measureEntrance=false;
    if(!gPaperSky.Finish())return;
    if(!gPaperSky.locked){
        if(gPaperSky.previewEntrance)gSceneCameraLock.PreviewField(gPaperSky.sampledView);
        return;
    }
    const auto& view=gPaperSky.lockedView;
    gSceneCameraLock.PlaceLockedField(view);
    LOG(LOG_MINIMAL,"Paper Mario Tabletop field centred origin=(%.2f %.2f %.2f) sky=(%.2f %.2f %.2f) half-width=%.2f",
        view[12],view[13],view[14],gPaperSky.anchor[12],gPaperSky.anchor[13],gPaperSky.anchor[14],gPaperSky.halfWidth);
}
inline paper_dialogue::Speaker gPaperSpeaker;
inline bool gNativeCamera = false;
inline std::array<camera::Matrix,2> gNativeClipFromGameView{};
inline bool DirectEnabled() {
    const char* p = rmgxr::frame_environment::Get(rmgxr::frame_environment::Key::DIRECT_EYES);
    return p && p[0] == '1';
}
inline bool gTargetsReady = false;
inline bool gClearPending = true;
inline bool gFrameHasDraws = false;
inline ::rmgxr::source_surround::Tracker gSourceSurround;
inline bool gPureRasterMenu=false,gPresentedResidentTitleCard=false,gPresentedPaperStart=false;
inline bool gPresentedPaperPause=false;
inline mixed_reality::RasterMenu gMrRasterMenu;
inline bool gSeenStereoGeometryThisFrame = false;
inline bool gPublishedValid = false;
inline std::uint32_t gRenderBank = 0U;
inline std::uint32_t gPublishedBank = 0U;
inline std::uint64_t gPublishedSerial = 0;
inline std::uint64_t gLastConsumedSerial = 0;


inline bool Enabled()
{

    const char* value = rmgxr::frame_environment::Get(rmgxr::frame_environment::Key::NATIVE_SBS_PROBE);
    const bool enabled = value != nullptr && value[0] != '\0' && value[0] != '0';
    static bool logged = false;
    if (enabled && !logged) {
        LOG(LOG_MINIMAL, "%s", DirectEnabled() ?
            "RMG XR 0.95B direct stereo; measured scene surface/focus trials available; no retained callback replay." : kMarker);
        LOG(LOG_MINIMAL,"0.95B SCENE-PLACEMENT enabled=%u source-epochs=%u",unsigned(::rmgxr::telephoto::SceneSurfaceEnabled()),unsigned(::rmgxr::source_epoch::Enabled()));
        const char*flatTrial=std::getenv("RMG_XR_EXPERIMENTAL_FLAT_REPEAT");
        LOG(LOG_MINIMAL,"0.93A flat repeat trial enabled=%u",unsigned(flatTrial&&flatTrial[0]=='1'));
        const char*cloudTrial=std::getenv("RMG_XR_EXPERIMENTAL_CLOUD_OVERSCAN");
        LOG(LOG_MINIMAL,"RMG XR 0.89D cloud overscan trial enabled=%u",unsigned(cloudTrial&&cloudTrial[0]=='1'));
        const char*cloudControl=std::getenv("RMG_XR_EXPERIMENTAL_CLOUD_NO_REPEAT");
        LOG(LOG_MINIMAL,"RMG XR 0.89D source cloud control enabled=%u",unsigned(cloudControl&&cloudControl[0]=='1'));
        logged = true;
    }
    return enabled;
}

inline float Strength()
{
    float value = 0.045f;
    if (const char* text = rmgxr::frame_environment::Get(rmgxr::frame_environment::Key::NATIVE_STEREO_STRENGTH)) {
        char* end = nullptr;
        const float parsed = std::strtof(text, &end);
        if (end != text && std::isfinite(parsed))
            value = parsed;
    }
    return std::clamp(value, 0.0f, 0.20f);
}

inline float VisibleFraction()
{
    // Standard N64 320-wide VI content occupies half of GLideN64's legacy
    // 640-unit clip domain. 0.11A expands that interval to a complete eye.
    // Hi-res 640-wide titles can override this to 1.0 from the launcher.
    float value = 0.5f;
    if (const char* text = rmgxr::frame_environment::Get(rmgxr::frame_environment::Key::NATIVE_VISIBLE_FRACTION)) {
        char* end = nullptr;
        const float parsed = std::strtof(text, &end);
        if (end != text && std::isfinite(parsed))
            value = parsed;
    }
    return std::clamp(value, 0.25f, 1.0f);
}

inline void DestroyStableClouds();
inline void DestroyRasterPanorama();
inline void DestroyFlatRepeat();
inline void ResetVisitedBoard();

inline void DestroySharedPanorama();
inline void DestroySkySurround();
inline void DestroyEnvironmentCanvas();
inline void DestroyProjectiveSky();
inline void DestroyCylindricalCap();
inline void DestroyModelCard();
inline void ResetCylindricalCapFrame();


inline void ResetSharedLens();
inline void DestroySparseField();
inline void DestroyHudInterleave();
inline void DestroySplitBase();
inline ::rmgxr::screen_depth::Scene gScreenDepthScene;
inline ::rmgxr::primitive_raster::Anchor gPrimitiveRasterAnchor;
inline bool gPrimitiveRasterDraw=false;inline std::array<camera::Matrix,2>gPrimitiveRasterClip{};
struct PrimitiveRasterScope {bool previous;std::array<camera::Matrix,2>clip;PrimitiveRasterScope(bool active,const std::array<camera::Matrix,2>&value):previous(gPrimitiveRasterDraw),clip(gPrimitiveRasterClip){gPrimitiveRasterDraw=active;if(active)gPrimitiveRasterClip=value;}~PrimitiveRasterScope(){gPrimitiveRasterDraw=previous;gPrimitiveRasterClip=clip;}};
inline bool gPrimitiveSurfaceDraw=false;
struct PrimitiveSurfaceScope {bool previous;explicit PrimitiveSurfaceScope(bool active):previous(gPrimitiveSurfaceDraw){gPrimitiveSurfaceDraw=active;}~PrimitiveSurfaceScope(){gPrimitiveSurfaceDraw=previous;}};
inline bool gScreenDepthDraw=false,gScreenDepthOriginalW=false;
struct ScreenDepthScope {bool previous,previousW;explicit ScreenDepthScope(bool active,bool originalW=false):previous(gScreenDepthDraw),previousW(gScreenDepthOriginalW){gScreenDepthDraw=active;gScreenDepthOriginalW=active&&originalW;}~ScreenDepthScope(){gScreenDepthDraw=previous;gScreenDepthOriginalW=previousW;}};
inline void ResetHudSourceOwner();
inline void DestroySilhouetteMasks();
inline void DestroySourceBandCapture();
inline screen_attachment::WorldSurfaceBank gWorldAimSurface;
inline ::rmgxr::source_band::Band gSourceBand;
inline uint64_t gSourceBandPainted=0,gAutoMenuSerial=0;inline unsigned gAutoMenuColor=0;
inline screen_attachment::StageOverlay gStageOverlay;
inline const graphics::Context::DrawTriangleParameters* gStageOverlayParams=nullptr;
struct StageObserverScope {const graphics::Context::DrawTriangleParameters*previous;explicit StageObserverScope(const graphics::Context::DrawTriangleParameters&p):previous(gStageOverlayParams){gStageOverlayParams=&p;}~StageObserverScope(){gStageOverlayParams=previous;}};
inline screen_attachment::Actors gScreenActors;
inline screen_attachment::ShadowPair gScreenShadow;
inline screen_attachment::OpticalRun gOpticalRun;
inline uint64_t SharedRomKey();
inline void ReportRoomLock(const camera::Matrix& view){
    gPaperSky.Lock(view);
    auto& room=paper_tabletop::camera.room;
    LOG(LOG_MINIMAL,"Paper Mario Hybrid locked area=%d map=%d entry=%d samples=%u view=(%.3f %.3f %.3f) origin=(%.2f %.2f %.2f) scripted=%d",
        room.area,room.map,room.entry,room.samples,view[2],view[6],view[10],view[12],view[13],view[14],int(room.scripted));
}
inline void ApplySceneCameraPolicy(unsigned mode){
    const auto rom=SharedRomKey();
    static const bool dk64Fix=[](){const auto* value=std::getenv("XRM64_DK64_CAMERA_LOOP_FIX");return !value||value[0]!='0';}();
    gDK64Loop.Policy(rom,mode,dk64Fix);
    if(paper_tabletop::camera.Select(mode,rom)){
        gSceneCameraLock.Reset();gPaperSky={};
        LOG(LOG_MINIMAL,"Paper Mario Tabletop black panel auto-hide %s (pipeline %016llx)",
            paper_tabletop::camera.active?"on":"off",
            static_cast<unsigned long long>(paper_tabletop::CameraPolicy::BlackPanel));
    }
    const bool tabletop=paper_tabletop::camera.active;
    const paper_dialogue::Memory ram{RDRAM,RDRAMSize+1U};
    auto& room=paper_tabletop::camera.room;
    if(tabletop)paper_tabletop::camera.carrier.Update(ram);
    if(paper_tabletop::camera.hybrid&&room.Update(ram)){
        gSceneCameraLock.Reset();gPaperSky={};
        // A map transition has a complete incoming stage before the game
        // hands back control. Measure one original pass without borrowing
        // fresh eye textures. The runtime keeps the preceding complete pair.
        gPaperSky.previewEntrance=room.phase==paper_tabletop::RoomCamera::Phase::Arriving;
        gPaperSky.measureEntrance=gPaperSky.previewEntrance&&gMixedRealityMode==1;
        LOG(LOG_MINIMAL,"Paper Mario Hybrid framing area=%d map=%d entry=%d door=%d cutaway=%d",
            room.area,room.map,room.entry,int(room.doorPan),int(room.cutaway));
    }
    const bool dialogue=(mode==1||mode==camera_lock::FollowYaw)&&camera_lock::MarioDialogue(rom,RDRAM,RDRAMSize+1u);
    const auto focus=mode==camera_lock::FollowYaw?camera_lock::ReadMarioFocus(rom,RDRAM,RDRAMSize+1u):camera_lock::MarioFocus{};
    // Paper Mario supplies its own detector. Other games need only the
    // accepted source camera. Policy is also called for metadata, never
    // advance shot timers here.
    const auto previousTable=gSceneCameraLock.TableMode();
    gSceneCameraLock.Policy(tabletop?paper_tabletop::CameraLock(mode):mode,rom,dialogue,focus);
    if(previousTable!=gSceneCameraLock.TableMode())
        LOG(LOG_MINIMAL,"Tabletop camera mode=%u rom=%016llx",gSceneCameraLock.TableMode(),static_cast<unsigned long long>(rom));
    gSceneCameraLock.SetBattleScene(tabletop&&paper_dialogue::BattleScene(ram),paper_tabletop::BattleView);
    camera::Matrix held;
    if(paper_tabletop::camera.hybrid&&room.HoldOnInput()&&gSceneCameraLock.HoldLastView(held)){
        room.phase=paper_tabletop::RoomCamera::Phase::Locked;
        ReportRoomLock(held);
        FinishPaperStage();
    }
}
inline ::rmgxr::deferred_clear::Pending gPreparationClear;
inline ::rmgxr::deferred_clear::Key PreparationClearKey(){return {SharedRomKey(),gDP.colorImage.address,gDP.depthImageAddress,VI.width,VI.height};}
inline bool ShouldDeferRasterClear(){return Enabled()&&DirectEnabled()&&!manual_draw::current.active&&gFrameHasDraws&&gDirectHudDraws==0&&overlay::gSharedPhase.PreparationRasterTarget(overlay::DmaMenuScope());}
inline bool gScreenAttachmentDraw=false,gScreenAttachmentLight=false,gScreenAttachmentCursor=false;
inline const screen_attachment::LightQuad* gRoomLightQuad=nullptr;
inline std::array<camera::Matrix,2>gScreenAttachmentClip{};
struct GlowEntry {GLuint object=0;std::uint64_t crc=0;unsigned w=0,h=0;screen_attachment::Glow shape=screen_attachment::Glow::None,aim=screen_attachment::Glow::None;};
inline std::array<GlowEntry,128>gGlowCache{};inline unsigned gGlowCacheNext=0;
inline screen_attachment::View ScreenAttachmentView(){
 screen_attachment::View v;v.frame=gDirectSerial;v.colour=gDP.colorImage.address;v.depth=gDP.depthImageAddress;
 std::copy_n(&gSP.matrix.projection[0][0],16,v.projection.begin());std::copy_n(gSP.viewport.vscale,3,v.viewport.begin());std::copy_n(gSP.viewport.vtrans,3,v.viewport.begin()+3);return v;
}
inline void DestroyCachedColorDepth();
#include "NativeCompatibility.inl"

#include "NativeEnvironmentMesh.inl"

#include "RMGXRInstancedEyes.inl"
inline void DestroyTargets()
{
    stereo_draw::state.resolve=nullptr;
    stereo_draw::state.Boundary();
#ifdef OS_WINDOWS
    instanced::targets.release();
    instanced::demand={};
#endif
    gSourceCompletion.Reset();gDeferSourcePresent=false;
    gPreparationClear.Reset();
    gSourceBand={};gSourceBandPainted=gAutoMenuSerial=0;gAutoMenuColor=0;
    ResetHudSourceOwner();DestroySourceBandCapture();DestroySilhouetteMasks();gStageOverlay.Reset();gWorldAimSurface.Reset();gScreenActors.Reset();gScreenShadow.Reset();gOpticalRun.Reset();gGlowCache={};gGlowCacheNext=0;gScreenAttachmentDraw=false;gScreenAttachmentLight=false;gScreenAttachmentCursor=false;
    gScreenDepthScene={};gPrimitiveRasterAnchor={};gPrimitiveRasterDraw=false;DestroyCachedColorDepth();DestroyHudInterleave();DestroySplitBase();DestroyCylindricalCap();DestroyModelCard();
    gDepthVolumeGpu.Destroy(&gDepthVolumeApi);
    gDepthVolumePair.Reset();
    gProjectiveSkyTracker.Reset();gProjectiveSkyDraw=false;DestroyProjectiveSky();
    ::rmgxr::telephoto::framing.Reset();::rmgxr::telephoto::ground.Reset();::rmgxr::telephoto::sceneFocus.Reset();gOffsetSky.Reset();gEnvironmentMeshes.Reset();gCylindricalSky.Reset();ResetCylindricalCapFrame();gEnvironmentDraw=false;gEnvironmentDmaDraw=false;
    ::rmgxr::frame_base::current.Reset();
    frame_environment::Local().Reset();
    ResetVisitedBoard();DestroyFlatRepeat();DestroyRasterPanorama();DestroySharedPanorama();DestroySkySurround();DestroyEnvironmentCanvas();

    gSourceSurround.Reset(); gPureRasterMenu=gPresentedResidentTitleCard=gPresentedPaperStart=gPresentedPaperPause=false;gMrRasterMenu={};overlay::gRetainedMenu.Reset();overlay::gRasterTextMenu.Reset();
    overlay::FinishScreenObjectFrame();overlay::gSharedPhase.Reset();::rmgxr::frame_base::current.Reset();ResetSharedLens();camera::gForcedProjection.EndFrame();

    ResetCompatibility();
    for (std::uint32_t bank = 0; !gExternalTargets && bank < kBankCount; ++bank) {
        if (gEyeColorTextures[bank][0] != 0 || gEyeColorTextures[bank][1] != 0)
            glDeleteTextures(2, gEyeColorTextures[bank].data());
        if (gEyeDepthTextures[bank][0] != 0 || gEyeDepthTextures[bank][1] != 0)
            glDeleteTextures(2, gEyeDepthTextures[bank].data());
        if (gEyeFramebuffers[bank][0] != 0 || gEyeFramebuffers[bank][1] != 0)
            glDeleteFramebuffers(2, gEyeFramebuffers[bank].data());
    }

    gSceneCameraLock.Reset();gDK64Loop.Reset();paper_tabletop::camera={};gExternalTargets = false;gMrMetadataPending=true;gMixedRealityMode=0;gMixedRealityHideBackdrop=mixed_reality::HideMrBackdrop;
    gMixedRealityKeyRgb=mixed_reality::DefaultKeyRgb;
    gNativeCamera = false; gNativeClipFromGameView = {};
    ::rmgxr::backdrop_screen::current={};
    ::rmgxr::source_epoch::current.Reset();
    gDirectHudDraws=0;gHudFramebuffer=0;gHudWidth=gHudHeight=0;gHeadPositionGame={};
    gDirectSerial = gDirectPairs = 0;
    gPaperDialogue={};gPaperSpeaker={};gPaperSky={};gPaperSkyAdjustment={};
    kEyeWidth = 1600; kEyeHeight = 1200;
    gEyeFramebuffers = {};
    gEyeColorTextures = {};
    gEyeDepthTextures = {};
    gBankSerials = {0, 0, 0};
    gTargetsReady = false;
    gClearPending = true;
    gFrameHasDraws = false;
    gSeenStereoGeometryThisFrame = false;
    gPublishedValid = false;
    gRenderBank = 0U;
    gPublishedBank = 0U;
    gPublishedSerial = 0;
    gLastConsumedSerial = 0;
}

#include "NativeSourceEpochHud.inl"

inline bool EnsureTargets(bool hud=false)
{
    perf::Scope targetTiming(perf::Bucket::TargetBridge);
    if (!Enabled())
        return false;
    if (DirectEnabled()) {
        if(gPaperSky.measureEntrance)return false;
        // Consecutive requests of the same kind may borrow a successful
        // acquisition within this task. Recheck the HUD source epoch even
        // then: a new source can replace the UI within the same host frame.
        if (stereo_draw::state.targets && !hud) return true;
        if (hud && stereo_draw::state.hudTarget && !inspector::CurrentRoute()) {
            ResetSourceEpochHud();
            return true;
        }
        stereo_draw::state.targets = false;
        stereo_draw::state.hudTarget = false;
        // A host callback may change bindings without going through our wrappers.
        stereo_draw::state.gl.End();
        RMGXRDirectEyeFrame frame; frame.requestHud=hud?1:0;
        // No sidecar allocation or draw when runtime ownership is unavailable.
        if (!gBeginDirectEye || !gBeginDirectEye(gDirectUser, &frame) ||
            frame.version != RMGXR_DIRECT_EYE_ABI ||
            (hud ? !frame.hudFramebuffer || !frame.hudWidth || !frame.hudHeight : !frame.framebuffer[0] || !frame.framebuffer[1] || !frame.width || !frame.height))
            return false;
        if (frame.serial != gDirectSerial) {
            gDirectSerial = frame.serial;
            ::rmgxr::source_epoch::current.Runtime(frame.serial);
#ifdef OS_WINDOWS
            instanced::demand.mixedScene=gDirectPairs>=64;
#endif
            gDirectPairs = 0; gDirectHudDraws=0;
            gClearPending = true;
            gSeenStereoGeometryThisFrame = false;
        }
        for (unsigned eye=0;eye<2;++eye)
            std::copy(frame.clipFromPlane[eye],frame.clipFromPlane[eye]+16,gDirectProjection[eye].begin());
        ApplySceneCameraPolicy(frame.gameCameraLock);ApplyBackdropPolicy(frame);
        gMixedRealityKeyRgb=frame.mixedRealityKeyRgb;
        gManualPlaneDistance=frame.manualPlaneDistance;gManualPlaneWidth=frame.manualPlaneWidth;gManualGameUnits=frame.manualGameUnitsPerMetre;
        ::rmgxr::backdrop_screen::Set(frame.backgroundScreen!=0,frame.clipFromBackground,frame.backgroundCopies,frame.backgroundParallax,frame.backgroundAngularScaleX,frame.backgroundAngularScaleY);
        std::copy(frame.headPositionGame,frame.headPositionGame+3,gHeadPositionGame.begin());
        if(hud){
            gHudFramebuffer=frame.hudFramebuffer;
            gHudWidth=frame.hudWidth;
            gHudHeight=frame.hudHeight;
            stereo_draw::state.hudTarget=stereo_draw::state.cacheBindings && frame.nativeCamera &&
                !frame.mixedRealityMode && frame.serial && !stereo_window::Enabled() &&
                !inspector::CurrentRoute();
            ResetSourceEpochHud();
            return true;
        }
        gNativeCamera = frame.nativeCamera != 0;
        if (gNativeCamera) for(unsigned eye=0;eye<2;++eye)
            std::copy(frame.clipFromGameView[eye],frame.clipFromGameView[eye]+16,gNativeClipFromGameView[eye].begin());
        gExternalTargets = true;
        gTargetsReady = true;
        kEyeWidth = frame.width; kEyeHeight = frame.height;
        gRenderBank = 0;
        gEyeFramebuffers[0] = {frame.framebuffer[0], frame.framebuffer[1]};
#ifdef OS_WINDOWS
        // Record even a host-only first acquisition. A later graphics
        // task must not switch to uninitialised layers mid-frame.
        instanced::Acquire(stereo_draw::state.checkEyesFirst && gNativeCamera &&
            gMixedRealityMode==0 && !stereo_window::Enabled() && !inspector::CurrentRoute(),
            gEyeFramebuffers[0]);
        // A two-pass chain uses the same physical draw/read binding checks.
        // Track it from acquisition, including frames before layer promotion.
        if (stereo_draw::state.cacheBindings && gNativeCamera && gMixedRealityMode==0 &&
            !stereo_window::Enabled() && !inspector::CurrentRoute())
            stereo_draw::state.gl.Begin();
#endif
        stereo_draw::state.targets = stereo_draw::state.active && gNativeCamera && !inspector::CurrentRoute();
        return true;
    }
    if (gTargetsReady)
        return true;

    GLint maxTextureSize = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTextureSize);
    if (maxTextureSize < static_cast<GLint>(std::max(kEyeWidth, kEyeHeight))) {
        LOG(LOG_ERROR,
            "RMG XR 0.11A.1: 1600x1200 native eye targets exceed GL_MAX_TEXTURE_SIZE=%d.",
            maxTextureSize);
        return false;
    }

    GLint previousReadFramebuffer = 0;
    GLint previousDrawFramebuffer = 0;
    GLint previousTexture = 0;
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &previousReadFramebuffer);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previousDrawFramebuffer);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);

    bool complete = true;
    for (std::uint32_t bank = 0; bank < kBankCount && complete; ++bank) {
        glGenFramebuffers(2, gEyeFramebuffers[bank].data());
        glGenTextures(2, gEyeColorTextures[bank].data());
        glGenTextures(2, gEyeDepthTextures[bank].data());

        for (std::uint32_t eye = 0; eye < 2; ++eye) {
            glBindTexture(GL_TEXTURE_2D, gEyeColorTextures[bank][eye]);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8,
                         static_cast<GLsizei>(kEyeWidth), static_cast<GLsizei>(kEyeHeight),
                         0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

            glBindTexture(GL_TEXTURE_2D, gEyeDepthTextures[bank][eye]);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH24_STENCIL8,
                         static_cast<GLsizei>(kEyeWidth), static_cast<GLsizei>(kEyeHeight),
                         0, GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8, nullptr);

            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, gEyeFramebuffers[bank][eye]);
            glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                                   GL_TEXTURE_2D, gEyeColorTextures[bank][eye], 0);
            glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT,
                                   GL_TEXTURE_2D, gEyeDepthTextures[bank][eye], 0);
            const GLenum drawBuffer = GL_COLOR_ATTACHMENT0;
            glDrawBuffers(1, &drawBuffer);
            if (glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
                complete = false;
                break;
            }
        }
    }

    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture));
    glBindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<GLuint>(previousReadFramebuffer));
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<GLuint>(previousDrawFramebuffer));

    if (!complete) {
        LOG(LOG_ERROR, "RMG XR 0.11A.1: triple-buffered raster eye framebuffer creation failed.");
        DestroyTargets();
        return false;
    }

    gTargetsReady = true;
    gRenderBank = 0U;
    gPublishedBank = 0U;
    gPublishedValid = false;
    gClearPending = true;
    LOG(LOG_MINIMAL,
        "RMG XR 0.11A.1: created %u raster banks, each with LEFT=%ux%u RIGHT=%ux%u color + DEPTH24_STENCIL8.",
        kBankCount, kEyeWidth, kEyeHeight, kEyeWidth, kEyeHeight);
    return true;
}

inline bool AcquireWritableRenderBank()
{
    if (!gTargetsReady)
        return false;

    // Never render into the currently published bank. A previously published
    // bank is reusable only after OpenXR explicitly marks that serial consumed.
    for (std::uint32_t offset = 0; offset < kBankCount; ++offset) {
        const std::uint32_t candidate = (gRenderBank + offset) % kBankCount;
        if (gPublishedValid && candidate == gPublishedBank)
            continue;

        const std::uint64_t serial = gBankSerials[candidate];
        if (serial == 0 || serial <= gLastConsumedSerial) {
            gRenderBank = candidate;
            return true;
        }
    }

    static bool starvationLogged = false;
    if (!starvationLogged) {
        LOG(LOG_WARNING,
            "RMG XR 0.11A.1: all raster banks are still in use by OpenXR; dropping a sidecar frame instead of overwriting a published eye texture.");
        starvationLogged = true;
    }
    return false;
}

inline unsigned LayeredClearTarget() {
#ifdef OS_WINDOWS
    const auto& layered=instanced::targets;
    if (layered.active && layered.serial==gDirectSerial &&
        gEyeFramebuffers[gRenderBank][0]==layered.fb[0] &&
        gEyeFramebuffers[gRenderBank][1]==layered.fb[1]) return layered.fb[2];
#endif
    return 0;
}
#include "NativeEyeClear.inl"
#include "NativeSkyState.inl"
#include "NativeModelBackdrop.inl"
#include "NativeSharedPanorama.inl"




inline bool SetStereoPass(GLint program, float eyeSign, bool stereoGeometry,
                          bool expandVisibleDomain)
{
    // External direct projections never use the legacy SBS disparity/domain
    // uniforms. Keep its enable flag zero; leave unused scalar values alone.
    if(gExternalTargets){SetIntegerUniform(program,uniform_locations::Slot::NativeSbsEnabled,0);return true;}
    const GLint enabledLocation = UniformLocation(program,uniform_locations::Slot::NativeSbsEnabled);
    const GLint eyeLocation = UniformLocation(program,uniform_locations::Slot::EyeSign);
    const GLint strengthLocation = UniformLocation(program,uniform_locations::Slot::StereoStrength);
    const GLint visibleFractionLocation = UniformLocation(program,uniform_locations::Slot::VisibleFraction);

    if (enabledLocation < 0 || eyeLocation < 0 || strengthLocation < 0 ||
        visibleFractionLocation < 0) {
        static bool warningLogged = false;
        if (!warningLogged) {
            LOG(LOG_WARNING,
                "RMG XR 0.11A: native raster uniforms missing from the active GLideN64 shader. The affected draw will remain mono/unexpanded in the eye sidecars.");
            warningLogged = true;
        }
        return false;
    }

    SetIntegerUniform(program,uniform_locations::Slot::NativeSbsEnabled,(expandVisibleDomain && !gExternalTargets) ? 1 : 0);
    glUniform1f(eyeLocation, eyeSign);
    glUniform1f(strengthLocation, stereoGeometry ? Strength() : 0.0f);
    glUniform1f(visibleFractionLocation, VisibleFraction());
    return true;
}

inline bool DirectProjectionReady(GLint program) {
    if (!gExternalTargets) return true;
    const GLint enabled = UniformLocation(program,uniform_locations::Slot::DirectProjectionEnabled);
    const GLint matrix = UniformLocation(program,uniform_locations::Slot::DirectClipFromPlane);
    const GLint sourceLocation = UniformLocation(program,uniform_locations::Slot::DirectSourceToNdc);
    if (enabled < 0 || matrix < 0 || sourceLocation < 0) {
        static bool logged=false;
        if (!logged) { LOG(LOG_ERROR,"0.12A.1 direct projection uniforms missing; refusing unaligned eye draws."); logged=true; }
        return false;
    }
    return true;
}
#include "NativeSourceDepthClear.inl"

inline bool SetDirectProjectionPass(GLint program, unsigned eye, const raster_mapping::Transform& source, bool nativeCamera=false,bool combinedNative=false) {
    if(!gExternalTargets)return true;
    // DrawPair has already checked this program before accepting the pair.
    // Native shader output overwrites the plane position using raw attributes.
    // Keep the direct gate enabled, without uploading the unused plane values.
    if(!nativeCamera){
        glUniform4fv(UniformLocation(program,uniform_locations::Slot::DirectClipFromPlane),4,gDirectProjection[eye].data());
        glUniform4fv(UniformLocation(program,uniform_locations::Slot::DirectSourceToNdc),1,source.data());
    }
    SetIntegerUniform(program,uniform_locations::Slot::DirectProjectionEnabled,combinedNative?0:1);
    return true;
}

inline backdrop::LensCache gSharedLens{};
inline camera::UnitWorldLensHistory gWorldLensHistory;
inline void CancelFrameImageBurst();
inline void ResetRetainedMixedSky();
inline void ResetCoordinateBanks();
inline void ResetSharedLens(){ResetCoordinateBanks();CancelFrameImageBurst();ResetRetainedMixedSky();gSharedLens.Reset();gWorldLensHistory.Reset();sampled_panel::producers.Reset();overlay::gSharedCanvas.Reset();DestroyStableClouds();DestroySparseField();}
inline uint64_t SharedRomKey(){return HEADER?(uint64_t(sky::Word(HEADER,0x10))<<32)|sky::Word(HEADER,0x14):0;}
#include "NativeCoplanarLayers.inl"
#include "NativeCoordinateBanks.inl"
inline void ResetCoordinateBanks(){gEncodedUnitBanks.Reset();gCoordinateBanks.Reset();gCoordinateBankScale=1;gCoplanarLayers.Reset();gCoplanarLayerDraw=false;}
inline const bool gMixedRasterLens=[](){::rmgxr::mixed_raster::sourceLens=+[](camera::Matrix&out){return gSharedLens.Get(SharedRomKey(),out);};return true;}();
// Opt-in, bounded decision trace for transient angular/finite sky switching.
// No rendering changes, saved geometry, extra GPU queries or callbacks.
inline void TraceSkyCameraDecision(bool geometry){
 static const bool enabled=[] {const char*p=std::getenv("RMG_XR_SKY_DECISION_TRACE");return p&&p[0]=='1';}();
 if(!enabled||!geometry||gSP.geometryMode!=0||!gSP.texture.on||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate)return;
 static uint64_t last=~uint64_t(0);static unsigned samples=0;
 if(last==gDirectSerial||samples>=1024)return;
 camera::Matrix p{},c{},inv;std::copy(&gSP.matrix.projection[0][0],&gSP.matrix.projection[0][0]+16,p.begin());
 if(std::abs(p[15])<1||!camera::InverseCameraProjection(p.data(),inv,true))return;
 last=gDirectSerial;++samples;std::copy(&gSP.matrix.combined[0][0],&gSP.matrix.combined[0][0]+16,c.begin());
 const auto v=camera::Multiply(inv,c),s=camera::Multiply(inv,p);
 const float centre=std::sqrt(v[12]*v[12]+v[13]*v[13]+v[14]*v[14]),source=std::sqrt(s[12]*s[12]+s[13]*s[13]+s[14]*s[14]);
 const float nearW=-inv[11]+inv[15],nearDistance=std::abs((-inv[10]+inv[14])/nearW);
 LOG(LOG_MINIMAL,"1.01F SKY-DECISION sample=%u serial=%llu angular=%u cancelled=%u centre=%.9g source=%.9g near=%.9g homogeneous=%.9g/%.9g target=%x world=%u",samples,static_cast<unsigned long long>(gDirectSerial),unsigned(gEnvironmentDraw),unsigned(environment_mesh::CameraCancelled(p,c,inv)),centre,source,nearDistance,v[15],s[15],gDP.colorImage.address,unsigned(overlay::gSharedPhase.world),unsigned(overlay::gSharedPhase.screenColorCanvasScope!=0));
 LOG(LOG_MINIMAL,"1.01F SKY-P %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g",p[0],p[1],p[2],p[3],p[4],p[5],p[6],p[7],p[8],p[9],p[10],p[11],p[12],p[13],p[14],p[15]);
 LOG(LOG_MINIMAL,"1.01F SKY-C %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g",c[0],c[1],c[2],c[3],c[4],c[5],c[6],c[7],c[8],c[9],c[10],c[11],c[12],c[13],c[14],c[15]);
}
#include "NativeScreenDepthGeometry.inl"
#include "NativePrimitiveSurface.inl"
#include "NativePrimitiveRaster.inl"
inline ::rmgxr::source_depth_mask::D24Sampling gD24Sampling{};
#include "NativeSourceDepthMask.inl"
#include "NativeScreenAttachments.inl"

inline bool PrepareNativeCamera(GLint program,bool geometry,std::array<camera::Matrix,2>& transforms,const camera::Matrix* billboard=nullptr, bool rasterGeometry=false, bool requireShaderUniforms=true,bool spritePlane=false,bool objectPlane=false) {
    perf::Scope cameraTiming(perf::Bucket::Camera);
    TraceSkyCameraDecision(geometry);
    if (!gExternalTargets || !gNativeCamera || !geometry) return false;
    if (config.effectiveN64DepthCompare() != Config::dcDisable) {
        CompatibilityRejected("N64-depth-mode");
        static bool warned=false;
        if(!warned){LOG(LOG_WARNING,"0.13A native camera requires hardware depth (N64DepthCompare=0); falling back to plane.");warned=true;}
        return false;
    }
    if (requireShaderUniforms && (UniformLocation(program,uniform_locations::Slot::NativeCameraEnabled)<0 ||
        UniformLocation(program,uniform_locations::Slot::NativeClipFromGameClip)<0)){CompatibilityRejected("shader-native-uniform-missing");return false;}
    if(gScreenAttachmentDraw&&rasterGeometry){transforms=gScreenAttachmentClip;return true;}
    if(gPrimitiveRasterDraw&&rasterGeometry&&!billboard&&!spritePlane&&!objectPlane&&!manual_draw::current.active){
        transforms=gPrimitiveRasterClip;static unsigned notes=0;if(notes++<4)LOG(LOG_MINIMAL,"1.13K PRIMITIVE-RASTER-FOCUS: small depth-writing world texrect; same-frame nearby surface focus; approximate sprite distance, original XY retained.");return true;
    }
    if(gScreenDepthDraw){
        if(!gScreenDepthScene.Matches(gDirectSerial,SharedRomKey(),gDP.colorImage.address,gDP.depthImageAddress))return false;
        transforms=gScreenDepthScene.clip;static unsigned notes=0;if(notes++<4)LOG(LOG_MINIMAL,"1.13F SCREEN-DEPTH-QUAD: original raster XY and clip Z/W rebuilt using same-frame target camera; world depth retained");return true;
    }
    if(gCameraBackdropDraw&&!rasterGeometry&&!billboard&&!manual_draw::current.active){
        camera::Matrix inverse;if(!camera::InversePerspective(&gSP.matrix.projection[0][0],inverse))return false;
        for(unsigned eye=0;eye<2;++eye){camera::Matrix plane;
            if(::rmgxr::backdrop_screen::current.enabled)plane=::rmgxr::backdrop_screen::current.clip[eye];
            else if(!backdrop::RotationOnly(inverse,gNativeClipFromGameView[eye],plane))return false;
            transforms[eye]=::rmgxr::camera_backdrop::Plane(plane);
        }
        return true;
    }
    if(config.nativeHardwareDepth&&config.frameBufferEmulation.N64DepthCompare!=Config::dcDisable){
        static unsigned reports=0;if(reports++<3)LOG(LOG_MINIMAL,
            "0.58A VR-DEPTH requested=%u effective=%u; saved configuration retained, renderer reload selects backend",
            config.frameBufferEmulation.N64DepthCompare,config.effectiveN64DepthCompare());
    }
    auto&orthographic=overlay::gSharedPhase.orthographicWorld;
    if(!gEnvironmentDraw&&!rasterGeometry&&!billboard&&!manual_draw::current.active&&orthographic.Matches(&gSP.matrix.projection[0][0],gDP.colorImage.address)){
        if(!orthographic.observed||(gSceneCameraLock.Interactive()&&gDP.otherMode.depthCompare&&gDP.otherMode.depthUpdate)){
            gSceneCameraLock.Observe(orthographic.pose.data());orthographic.observed=true;
        }
        const auto inverse=(orthographic.shadow||orthographic.decal)?camera::Multiply(orthographic.inverse,orthographic.shadowDepth):orthographic.inverse;
        for(unsigned eye=0;eye<2;++eye)transforms[eye]=camera::Multiply(camera::Multiply(gNativeClipFromGameView[eye],gSceneCameraLock.Correction()),inverse);
        static unsigned notes=0;if(notes++<6)LOG(LOG_MINIMAL,"1.21B ORTHOGRAPHIC-WORLD: depth-tested rigid tilted camera; true native geometry, source unchanged");return true;
    }
    camera::Matrix inverse{};
    bool recoveredForcedMatrix=false;
    if(gEnvironmentDraw&&gEnvironmentDmaDraw)inverse=gEnvironmentDmaInverse;
    else if (!camera_policy::Inverse(&gSP.matrix.projection[0][0],inverse)){
        const char*generic=frame_environment::Get(frame_environment::Key::GENERIC_PROJECTION);
        const bool recovered=generic&&generic[0]=='1'&&!rasterGeometry&&!RSP.LLE&&gSP.matrix.modelViewi<32U&&
            (gSP.matrix.rmgxrDmaMatrix[gSP.matrix.modelViewi]?
             camera::gForcedProjection.ResolveDmaDraw(&gSP.matrix.projection[0][0],&gSP.matrix.combined[0][0],
                &gSP.matrix.modelView[gSP.matrix.modelViewi][0][0],true,(gSP.changed&CHANGED_MATRIX)!=0,
                (uint64_t(gDP.colorImage.address)<<32)|gDP.colorImage.width,inverse,
                gSP.matrix.billboard&&gSP.matrix.rmgxrDmaAnchorValid,gSP.matrix.rmgxrDmaAnchorZ,gSP.matrix.rmgxrDmaAnchorW):
             camera::gForcedProjection.Resolve(&gSP.matrix.projection[0][0],&gSP.matrix.combined[0][0],
                &gSP.matrix.modelView[gSP.matrix.modelViewi][0][0],gSP.matrix.rmgxrForcedCombined,
                (gSP.changed&CHANGED_MATRIX)!=0,(uint64_t(gDP.colorImage.address)<<32)|gDP.colorImage.width,inverse));
        if(!recovered){CompatibilityRejected("projection-unresolved");return false;}
        recoveredForcedMatrix=gSP.matrix.rmgxrForcedCombined&&!gSP.matrix.rmgxrDmaMatrix[gSP.matrix.modelViewi];
    }
    if(gDP.otherMode._u64==tooie_puzzle::HandMode && !gEnvironmentDraw && !rasterGeometry &&
       !billboard && !RSP.LLE && !manual_draw::current.active && gDP.colorImage.width==VI.width &&
       gDP.colorImage.address!=gDP.depthImageAddress &&
       tooie_puzzle::NormalizeHand(SharedRomKey(),RDRAM,RDRAMSize,inverse)){
        for(unsigned eye=0;eye<2;++eye){
            const auto view=camera::Multiply(gNativeClipFromGameView[eye],gSceneCameraLock.Correction());
            transforms[eye]=camera::Multiply(view,inverse);
            tooie_puzzle::Foreground(transforms[eye]);
        }
        return true;
    }
    if(overlay::SharedCandidate()&&!gEnvironmentDraw&&!rasterGeometry&&!billboard&&
       gDP.colorImage.address!=gDP.depthImageAddress&&gDP.colorImage.width==VI.width){
        camera::Matrix corrected;
        if(gWorldLensHistory.Normalize(SharedRomKey(),VI.width,VI.height,inverse,corrected)){
            inverse=corrected;static unsigned notes=0;if(notes++<6)LOG(LOG_MINIMAL,"1.02C WORLD-LENS-SCALE matched recent unit world lens; object-bank scale removed, source unchanged");
        }else gWorldLensHistory.Observe(SharedRomKey(),VI.width,VI.height,inverse);
    }
    if(!gEnvironmentDraw&&!rasterGeometry&&!billboard&&!manual_draw::current.active&&gCoordinateBankScale!=1){
        coordinate_banks::ScaleView(inverse,gCoordinateBankScale);inspector::RouteReason(inspector::Reason::CoordinateBank);static unsigned notes=0;if(notes++<8)LOG(LOG_MINIMAL,"1.13Y COORDINATE-BANK units=%.6g; same-frame anchor and proportional camera motion; source unchanged",gCoordinateBankScale);
    }
    if(!gEnvironmentDraw&&!rasterGeometry&&!billboard&&!manual_draw::current.active&&!RSP.LLE&&overlay::SharedCandidate()&&gDP.colorImage.width==VI.width&&gDP.colorImage.address!=gDP.depthImageAddress){
        if(gEncodedUnitBanks.Normalize(CoordinateBankKey(),gDirectSerial,&gSP.matrix.projection[0][0],inverse)){static unsigned notes=0;if(notes++<6)LOG(LOG_MINIMAL,"1.22N ENCODED-UNIT-BANK: matching camera basis/proportional translation and clip range; normalized native units, source unchanged");}
    }
    float cameraZoom=1;
    const char*zoomProfile=frame_environment::Get(frame_environment::Key::GAME_CAMERA_ZOOM);
    if(zoomProfile&&zoomProfile[0]=='1'&&!rasterGeometry&&!manual_draw::current.active&&
       gDP.colorImage.width==VI.width&&gDP.colorImage.address!=gDP.depthImageAddress&&
       std::abs(gSP.viewport.vscale[0]*2-VI.width)<=1&&std::abs(gSP.viewport.vscale[1]*2-two_d::LogicalHeight(VI.height))<=4&&
       std::abs(gSP.viewport.vtrans[0]-gSP.viewport.vscale[0])<=1&&std::abs(gSP.viewport.vtrans[1]-gSP.viewport.vscale[1])<=1){
        if(camera_zoom::OpticalScale(&gSP.matrix.projection[0][0],VI.width,two_d::LogicalHeight(VI.height),cameraZoom)){
            static unsigned notes=0;if(notes++<4)LOG(LOG_MINIMAL,"1.23M GAME-CAMERA-ZOOM: source optical magnification preserved; headset pose/IPD and HUD unchanged");
        }
    }
    if(overlay::SharedCandidate())gSharedLens.Observe(SharedRomKey(),inverse);

    if(rasterGeometry){camera::Matrix raster{};if(!(spritePlane?screen_geometry::RasterPlaneAtDepth(gSP.viewport.vscale,gSP.viewport.vtrans,overlay::gSharedPhase.spriteCanvasZ/overlay::gSharedPhase.spriteCanvasW,raster):objectPlane?screen_geometry::RasterPlaneAtDepth(gSP.viewport.vscale,gSP.viewport.vtrans,overlay::gSharedPhase.screenObjects.depth,raster):screen_geometry::RasterToClip(gSP.viewport.vscale,gSP.viewport.vtrans,raster))){CompatibilityRejected("invalid-raster-viewport");return false;}inverse=camera::Multiply(inverse,raster);}
    ::rmgxr::telephoto::Plan telephotoFit;bool fitCamera=false;
    if(!gEnvironmentDraw&&!rasterGeometry&&(::rmgxr::telephoto::RuntimeFocus()>0||::rmgxr::telephoto::SceneSurfaceEnabled())){
        camera::Matrix viewport;
        if(::rmgxr::telephoto::ViewportInverse(gSP.viewport.vscale,gSP.viewport.vtrans,VI.width,::rmgxr::two_d::LogicalHeight(VI.height),viewport)){
            const auto rasterLens=camera::Multiply(inverse,viewport);
            fitCamera=::rmgxr::telephoto::CameraPlan(inverse,rasterLens,telephotoFit);
            if(fitCamera||(::rmgxr::telephoto::SceneSurfaceEnabled()&&::rmgxr::telephoto::PerspectiveSurfaceLens(rasterLens)))::rmgxr::telephoto::framing.Observe(inverse,rasterLens);
        }
    }
    if(!gEnvironmentDraw&&!rasterGeometry)::rmgxr::telephoto::diagnostics.Camera(fitCamera,gSP.viewport.vscale[0],gSP.viewport.vtrans[0]);
    if(!gEnvironmentDraw&&!rasterGeometry&&!fitCamera){
        const auto offset=raster_mapping::FullViewportOffset(gSP.viewport.vscale,gSP.viewport.vtrans,VI.width,VI.height);
        if(offset[0]!=0||offset[1]!=0){
            camera::Matrix placement{};placement[0]=placement[5]=placement[10]=placement[15]=1;
            placement[12]=offset[0];placement[13]=offset[1];
            inverse=camera::Multiply(inverse,placement);
        }
    }
    if(gSceneCameraLock.Enabled()&&!gEnvironmentDraw&&!rasterGeometry&&!billboard&&!fitCamera&&gDP.colorImage.width==VI.width&&gDP.colorImage.address!=gDP.depthImageAddress){
        camera::Matrix cameraView;
        if(gSceneCameraLock.Interactive()&&!manual_draw::current.active&&!RSP.LLE&&gSP.matrix.modelViewi<32){
            const auto bank=gSP.matrix.modelViewi;
            const float* p=&gSP.matrix.projection[0][0];
            const float* combined=&gSP.matrix.combined[0][0];
            const float* root=&gSP.matrix.modelView[0][0][0];
            const float* draw=&gSP.matrix.modelView[bank][0][0];
            const bool depth=gDP.otherMode.depthCompare&&gDP.otherMode.depthUpdate;
            const bool forward=p[11]>0&&p[3]==0&&p[7]==0&&p[15]==0&&p[12]==0&&p[13]==0;
            if(gStageOverlayParams&&(gDP.otherMode.depthCompare||recoveredForcedMatrix||p[15]!=0))
                gSceneCameraLock.ObserveDepth(*gStageOverlayParams,inverse);
            if(gSP.matrix.rmgxrDmaMatrix[bank]){
                // Only the actual parent bank after an exact recombination.
                // Child products and future banks are not camera sources.
                if(bank==0&&std::equal(root,root+16,combined)&&
                   camera_lock::BakedView(combined,cameraView,true))
                    gSceneCameraLock.ObserveLens(cameraView);
            }else if(recoveredForcedMatrix){
                if(camera_lock::ForcedView(combined,cameraView))
                    gSceneCameraLock.ObserveLens(cameraView,true);
            }else if(!forward&&camera_lock::BakedView(p,cameraView)){
                const bool local=std::abs(std::hypot(p[3],p[7],p[11])-1.f)>.005f;
                gSceneCameraLock.ObserveLens(cameraView,false,local);
            }else if(!gSP.matrix.rmgxrForcedCombined){
                if(!bank&&p[11]<0&&gDP.otherMode.depthCompare&&!gDP.otherMode.depthUpdate)
                    gSceneCameraLock.ObserveSurface(draw);
                gSceneCameraLock.ObserveModel(root,draw,bank!=0,forward,depth);
            }
        }else if(recoveredForcedMatrix){
            if(!manual_draw::current.active&&::rmgxr::camera_lock::ForcedView(&gSP.matrix.combined[0][0],cameraView))
                gSceneCameraLock.Observe(cameraView.data());
        }else if(::rmgxr::camera_lock::ProjectionView(&gSP.matrix.projection[0][0],cameraView)){
            gSceneCameraLock.Observe(cameraView.data());
            if(paper_tabletop::camera.hybrid&&(paper_tabletop::camera.room.world||
               paper_tabletop::camera.room.phase==paper_tabletop::RoomCamera::Phase::Arriving)&&
               gStageOverlayParams&&gSP.matrix.modelViewi==0&&gDP.otherMode.depthCompare&&
               gDP.otherMode.depthUpdate&&!manual_draw::current.active&&!RSP.LLE)
                gPaperSky.Observe(*gStageOverlayParams,&gSP.matrix.projection[0][0],cameraView);
        }else if(gSP.matrix.modelViewi==0&&!gSP.matrix.rmgxrForcedCombined&&!gSP.matrix.rmgxrDmaMatrix[0]){
            if(gSceneCameraLock.WantsDisplayListView()){
                const auto address=camera_lock::displayListCamera.TakeView(RDRAM,RDRAMSize+1u);
                if(address){
                    float view[4][4];
                    RSP_LoadMatrix(view,address);
                    gSceneCameraLock.ObserveDisplayListView(&view[0][0]);
                }
            }
            gSceneCameraLock.Observe(&gSP.matrix.modelView[0][0][0]);
        }
    }
    const float* dkProjection=&gSP.matrix.projection[0][0];
    if(gDK64Loop.Enabled()&&!gEnvironmentDraw&&!rasterGeometry&&!billboard&&!fitCamera&&!manual_draw::current.active&&!RSP.LLE&&!gSP.matrix.rmgxrForcedCombined&&gDP.colorImage.width==VI.width&&gDP.colorImage.address!=gDP.depthImageAddress&&gDP.otherMode.depthCompare&&gDP.otherMode.depthUpdate){
        const bool before=gDK64Loop.Locked();gDK64Loop.Observe(dkProjection,gSceneCameraLock.Correction());
        if(before!=gDK64Loop.Locked())LOG(LOG_MINIMAL,"DK64 exact recurring camera: %s",gDK64Loop.Locked()?"stabilized":"released");
    }
    const auto dkCorrection=gDK64Loop.CorrectionFor(dkProjection,gSceneCameraLock.Correction());
    if(gEnvironmentDraw&&gFiniteSkyDraw&&!rasterGeometry&&!billboard&&!manual_draw::current.active&&
       requireShaderUniforms&&UniformLocation(program,uniform_locations::Slot::PrimitiveClipDepth)>=0){
        for(unsigned eye=0;eye<2;++eye){
            const auto view=camera_zoom::View(camera::Multiply(gNativeClipFromGameView[eye],dkCorrection),cameraZoom);
            if(!environment_mesh::FiniteSky(inverse,&gSP.matrix.combined[0][0],view,transforms[eye]))return false;
        }
        return true;
    }
    if(stereo_draw::state.matrices && !gEnvironmentDraw && !rasterGeometry && !billboard &&
       !manual_draw::current.active && !fitCamera && cameraZoom==1.f){
        static thread_local camera_policy::WorldPairCache worldPair;
        worldPair.Apply(gNativeClipFromGameView,dkCorrection,inverse,transforms);
    }else for(unsigned eye=0;eye<2;++eye){
        if(gEnvironmentDraw&&!rasterGeometry&&!billboard&&!(gManualGameUnits>0&&manual_draw::current.active&&manual_draw::current.rule.mode==RMGXR_HUNTER_RENDER_MANUAL_WORLD)){if(!::rmgxr::environment_mesh::RotationOnly(inverse,camera_zoom::View(gNativeClipFromGameView[eye],cameraZoom),transforms[eye]))return false;}
        else {
            camera::Matrix view=camera_zoom::View(camera::Multiply(gNativeClipFromGameView[eye],dkCorrection),cameraZoom);
            if(fitCamera){
                view=::rmgxr::telephoto::ShiftView(view,telephotoFit);
                static unsigned notes=0;if(eye==0&&notes++<8)LOG(LOG_MINIMAL,"0.93J TELEPHOTO-VIEWPORT scale=[%.3f %.3f] centre=[%.3f %.3f] shift=[%.3f %.3f %.3f]",gSP.viewport.vscale[0],gSP.viewport.vscale[1],gSP.viewport.vtrans[0],gSP.viewport.vtrans[1],telephotoFit.shiftX,telephotoFit.shiftY,telephotoFit.shift);
            }
            if(gManualGameUnits>0&&manual_draw::current.active&&manual_draw::current.rule.mode==RMGXR_HUNTER_RENDER_MANUAL_WORLD){
                const auto tune=manual_draw::WorldTransform(manual_draw::current.rule,gManualGameUnits);
                view=camera::Multiply(view,tune);
            }
            transforms[eye]=camera::Multiply(view,billboard?camera::Multiply(*billboard,inverse):inverse);
        }
    }
    if(!gEnvironmentDraw&&!rasterGeometry&&!billboard&&!manual_draw::current.active&&gDP.colorImage.width==VI.width&&gDP.colorImage.address!=gDP.depthImageAddress){
        if(std::abs(gSP.viewport.vscale[0]*2-VI.width)<=1&&std::abs(gSP.viewport.vscale[1]*2-two_d::LogicalHeight(VI.height))<=4&&
           std::abs(gSP.viewport.vtrans[0]-gSP.viewport.vscale[0])<=1&&std::abs(gSP.viewport.vtrans[1]-gSP.viewport.vscale[1])<=1)
            gScreenDepthScene={true,gDirectSerial,SharedRomKey(),gDP.colorImage.address,gDP.depthImageAddress,transforms,inverse};
    }
    if(gEnvironmentDraw){static unsigned logs=0;if(logs++<6)LOG(LOG_MINIMAL,"0.78D CAMERA-CENTERED-ENVIRONMENT rotation only; no head/IPD translation; source unchanged");}
    return true;
}
inline bool SetNativeCameraPass(GLint program,unsigned eye,bool active,const std::array<camera::Matrix,2>& transforms,bool physicalGeometry,bool layered){
    const GLint location=UniformLocation(program,uniform_locations::Slot::NativeCameraEnabled);
    if(location<0)return false;
    static const bool pairRequested=[](){const char*p=std::getenv("RMG_XR_NATIVE_PAIR_MATRICES");return !p||p[0]!='0';}();
    const bool paired=pairRequested&&active&&physicalGeometry&&!gEnvironmentDraw&&!gScreenDepthDraw&&
        !gScreenAttachmentDraw&&!gCameraBackdropDraw&&!gPrimitiveRasterDraw&&!gPrimitiveSurfaceDraw&&!gCoplanarLayerDraw&&
        !manual_draw::current.active&&!RSP.LLE&&!gSP.matrix.rmgxrForcedCombined&&
        uniform_locations::Local().TryNativePair(program,transforms[0].data(),transforms[1].data(),
        [](unsigned id,const char*name){return glGetUniformLocation(id,name);},
        [](int at,const float*value){glUniform4fv(at,8,value);});
    if(active&&!paired)glUniform4fv(UniformLocation(program,uniform_locations::Slot::NativeClipFromGameClip),4,transforms[eye].data());
    if(paired){static unsigned notes=0;if(notes++<4)LOG(LOG_MINIMAL,"1.22G NATIVE-COMBINED program=%d; one native gate selects exact eye matrix + native depth; legacy/special/source path retained",program);}
    auto depth=gSP.matrix.modelViewi<32?rmgxr::primitive_clip_depth::Recover(&gSP.matrix.projection[0][0],&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0],
        active&&physicalGeometry&&!RSP.LLE&&!gSP.matrix.rmgxrForcedCombined&&!gEnvironmentDraw&&gDP.otherMode.depthSource==G_ZS_PRIM):std::array<float,3>{};
    if(depth[2]&&gScreenDepthDraw&&gScreenDepthOriginalW)depth[2]=2; // Screen-edited XY, original geometric clip W.
    const GLint primitiveDepth=UniformLocation(program,uniform_locations::Slot::PrimitiveClipDepth);
    if(primitiveDepth>=0){
        // FiniteSky consumes (clip X, clip Y, 1, clip W). Only the native
        // triangle pass replaces Z. The desktop keeps the game's vertices.
        constexpr GLfloat unitZ[]{0,1,1};
        const bool finite=active&&physicalGeometry&&gEnvironmentDraw&&gFiniteSkyDraw&&!manual_draw::current.active;
        SetFloat3Uniform(program,uniform_locations::Slot::PrimitiveClipDepth,finite?unitZ:depth.data());
    }
    if(depth[2]==2){static unsigned screenNotes=0;if(screenNotes++<4)LOG(LOG_MINIMAL,"1.13K SCREEN-GEOMETRIC-W: screen XY retained; original W reconstructs geometric Z; primitive raster depth excluded.");}
    if(depth[2]){static unsigned reports=0;if(reports++<3)LOG(LOG_MINIMAL,"1.13I PRIMITIVE-CLIP-DEPTH: geometric Z restored including tested/writing native primitives; source raster Z unchanged");}
    const GLint screen=active&&gScreenDepthDraw?UniformLocation(program,uniform_locations::Slot::ScreenXYClip):-1;
    if(active&&gScreenDepthDraw&&screen>=0){std::array<float,4>viewport{};::rmgxr::screen_depth::Viewport(gSP.viewport.vscale,gSP.viewport.vtrans,viewport);glUniform4fv(screen,1,viewport.data());}
    SetIntegerUniform(program,uniform_locations::Slot::NativeCameraEnabled,
        uniform_locations::NativeCameraSelector(active,paired,eye,layered));
    return paired;
}

inline void ResetStereoPass(GLint program)
{
    if (program <= 0)
        return;
    const auto resetZeros=[&](std::initializer_list<uniform_locations::Slot>zeroFlags){return uniform_locations::Local().TryResetZeros(program,zeroFlags,
        [](unsigned id,const char*name){return glGetUniformLocation(id,name);},[](int at,int value){glUniform1i(at,value);});};
    if(!resetZeros({uniform_locations::Slot::CloudEnabled,uniform_locations::Slot::GradientEnabled,uniform_locations::Slot::BackdropEdges,uniform_locations::Slot::ScreenDepth})){
    const GLint cloudFlag=UniformLocation(program,uniform_locations::Slot::CloudEnabled);if(cloudFlag>=0)SetIntegerUniform(program,uniform_locations::Slot::CloudEnabled,0);
    const GLint gradientFlag=UniformLocation(program,uniform_locations::Slot::GradientEnabled);if(gradientFlag>=0)SetIntegerUniform(program,uniform_locations::Slot::GradientEnabled,0);
    const GLint backdropEdge=UniformLocation(program,uniform_locations::Slot::BackdropEdges);if(backdropEdge>=0)SetIntegerUniform(program,uniform_locations::Slot::BackdropEdges,0);
    SetIntegerUniform(program,uniform_locations::Slot::ScreenDepth,0);
    }
    const GLint screenXY=gScreenDepthDraw?UniformLocation(program,uniform_locations::Slot::ScreenXYClip):-1;if(screenXY>=0){const GLfloat zero[4]={};glUniform4fv(screenXY,1,zero);}
    const GLint primitiveDepth=UniformLocation(program,uniform_locations::Slot::PrimitiveClipDepth);if(primitiveDepth>=0){const GLfloat zero[3]={};SetFloat3Uniform(program,uniform_locations::Slot::PrimitiveClipDepth,zero);}
    if(!resetZeros({uniform_locations::Slot::NativeCameraEnabled,uniform_locations::Slot::DirectProjectionEnabled,uniform_locations::Slot::NativeSbsEnabled})){
    const GLint cameraLocation=UniformLocation(program,uniform_locations::Slot::NativeCameraEnabled);
    if(cameraLocation>=0)SetIntegerUniform(program,uniform_locations::Slot::NativeCameraEnabled,0);
    const GLint directLocation = UniformLocation(program,uniform_locations::Slot::DirectProjectionEnabled);
    if (directLocation >= 0) SetIntegerUniform(program,uniform_locations::Slot::DirectProjectionEnabled,0);
    SetIntegerUniform(program,uniform_locations::Slot::NativeSbsEnabled,0);
    }
}

#include "NativeModelMask.inl"
inline void ApplyEyeScissor(const GLint viewport[4], const GLint scissor[4])
{
    const double invWidth = 1.0 / static_cast<double>(std::max(1, viewport[2]));
    const double invHeight = 1.0 / static_cast<double>(std::max(1, viewport[3]));
    const double nx = static_cast<double>(scissor[0] - viewport[0]) * invWidth;
    const double ny = static_cast<double>(scissor[1] - viewport[1]) * invHeight;
    const double nw = static_cast<double>(scissor[2]) * invWidth;
    const double nh = static_cast<double>(scissor[3]) * invHeight;

    const GLint x = static_cast<GLint>(std::lround(nx * static_cast<double>(kEyeWidth)));
    const GLint y = static_cast<GLint>(std::lround(ny * static_cast<double>(kEyeHeight)));
    const GLint w = std::max(0, static_cast<GLint>(std::lround(nw * static_cast<double>(kEyeWidth))));
    const GLint h = std::max(0, static_cast<GLint>(std::lround(nh * static_cast<double>(kEyeHeight))));
    glScissor(x, y, w, h);
}

#include "BillboardDetect.inl"
inline bool SourceEpochSupported(){return IS_GL_FUNCTION_VALID(ColorMaski);}
#include "NativeSourceEpoch.inl"
inline bool PaperLockedWorldTarget(){
    return gSceneCameraLock.Enabled() && gNativeCamera && !stereo_window::Enabled() &&
        SharedRomKey()==paper_dialogue::UsRom && VI.width==320 && two_d::LogicalHeight(VI.height)==240 &&
        gDP.colorImage.width==VI.width && gDP.colorImage.address!=gDP.depthImageAddress &&
        !manual_draw::current.active;
}
inline bool PaperOffstageActor(){
    if(!paper_tabletop::camera.active || gSP.matrix.modelViewi!=1 || !PaperLockedWorldTarget())return false;
    const paper_dialogue::Memory ram{RDRAM,RDRAMSize+1U};
    constexpr auto playerY=paper_dialogue::PlayerStatus+0x2c;
    const auto& carrier=paper_tabletop::camera.carrier;
    const bool world=ram.Half(paper_dialogue::CurrentGameMode)==paper_tabletop::RoomCamera::World;
    if(!ram.Contains(playerY,4) || (!world && !carrier.present))return false;
    const auto* combiner=CombinerInfo::get().getCurrent();
    const float* translation=gSP.matrix.modelView[1][3];
    return combiner && paper_tabletop::OffstageActor(gDP.otherMode._u64,combiner->getKey().getMux(),
        gSP.geometryMode,world ? translation[1]-ram.Float(playerY) : 0.f,
        ::rmgxr::eye_cull::current,&carrier,translation);
}
inline void ObservePaperDialogueHud(const std::array<float,4>& source){
    if(!PaperLockedWorldTarget())return;
    const auto mode=gDP.otherMode._u64;
    gPaperDialogue.Scope(gDirectSerial,gDP.colorImage.address);
    const auto* combiner=CombinerInfo::get().getCurrent();
    if(!gPaperDialogue.Hud(mode,combiner?combiner->getKey().getMux():0)||!gStageOverlayParams)return;
    const auto& p=*gStageOverlayParams;
    const unsigned count=p.elements?p.elementsCount:p.verticesCount;
    if(!p.vertices||count>48||
       (p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return;
    for(unsigned n=0;n<count;++n){
        const unsigned i=!p.elements?n:unsigned(p.elementsType)==0x1401U?
            static_cast<const std::uint8_t*>(p.elements)[n]:static_cast<const std::uint16_t*>(p.elements)[n];
        if(i>=p.verticesCount)continue;
        const auto& v=p.vertices[i];
        if(v.modify)continue;
        const auto& vp=gSP.viewport;
        gPaperDialogue.ClipVertex(mode,v.x,v.y,v.w,
            {vp.vscale[0],vp.vscale[1],vp.vtrans[0],vp.vtrans[1]},SCREEN_SIZE_DIM*.5f,source);
    }
}
#include "NativeHudDraw.inl"
#include "NativeEyeVeil.inl"




#include "NativeStableClouds.inl"
inline void DrawSparseInstances(unsigned count){glDrawArrays(GL_TRIANGLE_STRIP,0,4,count);}
#include "NativeSparseField.inl"
inline const bool gSparseFieldRegistered=[](){::rmgxr::sparse_sky::queue=QueueSparseField;return true;}();
#include "NativeCachedColorDepth.inl"
#include "NativeSharedBackdrop.inl"
#include "NativeHudInterleave.inl"
#include "NativeSplitRasterBase.inl"
#include "NativeEnvironmentCanvas.inl"
#include "NativeRoomLightDraw.inl"
#include "NativeHudPixelProbe.inl"
#include "NativeCapturePixels.inl"
#include "NativeFrameImageBurst.inl"
#include "NativeProjectiveSky.inl"
#include "NativeCylindricalCap.inl"
#include "NativeRasterPanorama.inl"
#include "NativeFlatRepeat.inl"
#include "NativeVisitedBoard.inl"
#include "NativeHunterDraw.inl"
template<class Params>inline bool PresentedBitmap(const Params&p){if(!p.rmgxrPresentedBitmap)return false;GLint source=0;glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&source);const bool valid=::rmgxr::presented_bitmap::Bound(p.rmgxrPresentationFbo,unsigned(source));if(valid){static unsigned notes=0;if(notes++<4)LOG(LOG_MINIMAL,"1.11K PROJECTION-CAMERA-LOCK / 1.11J CONTROLS-RESET / 1.11I MR-CAMERA-STATE / 1.11H WORLD-PLACEMENT-INPUT / 1.11G FIXED-CAMERA-INPUT / 1.11F SCENE-CAMERA-LOCK / 1.11E MR-SKY-SUPPRESSION / 1.11D MR-RASTER-MENU / 1.11A MR-VD-WORLD / 1.10D HUD-MODEL-COVERAGE / 1.10C CYLINDRICAL-ZENITH / 1.09H CYLINDRICAL-SKY-CLIP-INVARIANT / 1.09G CYLINDRICAL-SKY / 1.09F SECONDARY-SCENE-CLIP-INVARIANT / 1.09E SECONDARY-SCENE-OWNERSHIP / 1.09D AFFINE-PIXEL-MENU-MODELS / 1.09C ORDER-INDEPENDENT-RASTER-IMAGE / 1.09B LATE-RASTER-BEHIND-WORLD / 1.08N SCALED-PANEL-UI / 1.08M SOLID-PANEL-MENU / 1.08L SAMPLED-PANEL-UI / 1.08K RETAINED-UI-CANVAS / 1.08I CPU-ORTHO-CANVAS / 1.08H SOURCE-WRITER-GUARD / 1.08G CPU-RASTER-WRITERS / 1.08F CPU-CANVAS-AUDIT / 1.08E CPU-RASTER-MENU / 1.08B SOURCE-COPY-HUD validated current main FBO=%u; stale RDP width ignored only for this complete image",unsigned(source));}return valid;}



// fullscreenRect should be true only for already-NDC rectangles that cover
// most of the screen. A late fullscreen rectangle is usually a final
// presentation/post-process pass. Mirroring that after stereo geometry would
// paint a flat copy over the native eye buffers, so 0.11A deliberately leaves
// it on the normal desktop path only. An early fullscreen rectangle is kept as
// a legitimate background clear/backdrop.
#include "NativeCpuCanvas.inl"
inline void ProbeScreenDepth(GLint program,unsigned eye,const camera::Matrix&expected){
#if defined(OS_WINDOWS)
 if((!gScreenDepthDraw&&!gPrimitiveSurfaceDraw)||!inspector::CurrentRoute())return;
 struct Budget{GLint program=0;unsigned count=0;};static std::array<Budget,4>budgets{};Budget*budget=nullptr;
 for(auto&entry:budgets)if(entry.program==program){budget=&entry;break;}
 if(!budget)for(auto&entry:budgets)if(!entry.program){entry.program=program;budget=&entry;break;}
 if(!budget||budget->count>=2)return;++budget->count;
 const auto uniform=reinterpret_cast<PFNGLGETUNIFORMFVPROC>(wglGetProcAddress("glGetUniformfv"));
 const auto integer=reinterpret_cast<PFNGLGETUNIFORMIVPROC>(wglGetProcAddress("glGetUniformiv"));
 const auto attribLocation=reinterpret_cast<PFNGLGETATTRIBLOCATIONPROC>(wglGetProcAddress("glGetAttribLocation"));
 const auto attrib=reinterpret_cast<PFNGLGETVERTEXATTRIBIVPROC>(wglGetProcAddress("glGetVertexAttribiv"));
 const bool uniformRead=wglGetCurrentContext()!=nullptr&&uniform&&integer&&attribLocation&&attrib;
 const GLint xyLocation=UniformLocation(program,uniform_locations::Slot::ScreenXYClip),matrixLocation=UniformLocation(program,uniform_locations::Slot::NativeClipFromGameClip);
 GLfloat xy[4]{};camera::Matrix actual=expected;GLint native=-1,depthMode=-1,current=0,depthFunc=0,front=0,cull=0,modifyEnabled=-1;GLfloat range[2]{};
 std::array<float,4>uploaded{};::rmgxr::screen_depth::Viewport(gSP.viewport.vscale,gSP.viewport.vtrans,uploaded);if(gScreenDepthDraw&&xyLocation>=0)std::copy(uploaded.begin(),uploaded.end(),xy);
 if(uniformRead&&xyLocation>=0)uniform(program,xyLocation,xy);
 const GLint nativeLocation=UniformLocation(program,uniform_locations::Slot::NativeCameraEnabled),screenLocation=UniformLocation(program,uniform_locations::Slot::ScreenDepth);
 if(uniformRead){if(nativeLocation>=0)integer(program,nativeLocation,&native);if(screenLocation>=0)integer(program,screenLocation,&depthMode);}
 if(uniformRead){const GLint actualLocation=native>=4?glGetUniformLocation(program,native==4?"uRMGXRNativeClipPair[0]":"uRMGXRNativeClipPair[4]"):matrixLocation;if(actualLocation>=0)for(unsigned c=0;c<4;++c)uniform(program,actualLocation+c,actual.data()+c*4);}
 glGetIntegerv(GL_CURRENT_PROGRAM,&current);glGetIntegerv(GL_DEPTH_FUNC,&depthFunc);glGetFloatv(GL_DEPTH_RANGE,range);glGetIntegerv(GL_FRONT_FACE,&front);glGetIntegerv(GL_CULL_FACE_MODE,&cull);
 const GLint modifyLocation=uniformRead?attribLocation(program,"aModify"):-1;if(uniformRead&&modifyLocation>=0)attrib(modifyLocation,GL_VERTEX_ATTRIB_ARRAY_ENABLED,&modifyEnabled);
 float delta=uniformRead?0:NAN;if(uniformRead)for(unsigned i=0;i<16;++i)delta=std::max(delta,std::abs(actual[i]-expected[i]));
 GLfloat primitive[3]{};
 if(gPrimitiveSurfaceDraw||(gScreenDepthDraw&&gScreenDepthOriginalW)){const auto value=::rmgxr::primitive_clip_depth::Recover(&gSP.matrix.projection[0][0],&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0],true);std::copy(value.begin(),value.end(),primitive);const GLint location=UniformLocation(program,uniform_locations::Slot::PrimitiveClipDepth);if(uniformRead&&location>=0)uniform(program,location,primitive);}
 std::array<std::array<float,3>,6>ndc{};float minW=1e30f;
 for(unsigned i=0;i<6;++i){const auto&p=::rmgxr::screen_depth::diagnosticPoints[i];float v[]={p.x,p.y,p.z,p.w};if((gPrimitiveSurfaceDraw||(gScreenDepthDraw&&gScreenDepthOriginalW))&&primitive[2]!=0)v[2]=primitive[0]*p.w+primitive[1];if(xy[0]!=0){v[0]=(p.x*xy[0]+xy[2])*p.w;v[1]=(p.y*xy[1]+xy[3])*p.w;}float result[4]{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)result[r]+=actual[c*4+r]*v[c];minW=std::min(minW,result[3]);for(unsigned c=0;c<3;++c)ndc[i][c]=std::abs(result[3])>1e-12f?result[c]/result[3]:NAN;}
 const float area=(ndc[1][0]-ndc[0][0])*(ndc[2][1]-ndc[0][1])-(ndc[1][1]-ndc[0][1])*(ndc[2][0]-ndc[0][0]);
 const float x=(ndc[0][0]+ndc[2][0])*.5f,y=(ndc[0][1]+ndc[2][1])*.5f,z=(ndc[0][2]+ndc[2][2])*.5f;
 float stored=NAN;bool read=false;
 struct Api {void GetIntegerv(GLenum p,GLint*v){glGetIntegerv(p,v);}void BindFramebuffer(GLenum p,GLuint v){glBindFramebuffer(p,v);}void BindBuffer(GLenum p,GLuint v){glBindBuffer(p,v);}void PixelStorei(GLenum p,GLint v){glPixelStorei(p,v);}GLenum CheckFramebufferStatus(GLenum p){return glCheckFramebufferStatus(p);}void ReadPixels(GLint x,GLint y,GLsizei w,GLsizei h,GLenum f,GLenum t,void*p){glReadPixels(x,y,w,h,f,t,p);}}api;
 if(std::isfinite(x)&&std::isfinite(y)&&minW>0&&x>=-1&&x<=1&&y>=-1&&y<=1)read=::rmgxr::screen_depth::ReadDepth(&api,gEyeFramebuffers[gRenderBank][eye],kEyeWidth,kEyeHeight,int((x+1)*.5f*(kEyeWidth-1)),int((y+1)*.5f*(kEyeHeight-1)),stored);
 LOG(LOG_MINIMAL,"1.13K SURFACE-GPU uniformRead=%u program=%d bound=%d eye=%u xyLocation=%d xy=[%.8g %.8g %.8g %.8g] matrixDelta=%.8g native=%d screenDepth=%d modify=%d/%d ndc=[%.8g %.8g %.8g] minW=%.8g area=%.8g cull=%u mode=%d front=%d depth=%u func=%d range=[%.8g %.8g] candidate=%.8g stored=%.8g read=%u",unsigned(uniformRead),program,current,eye,xyLocation,xy[0],xy[1],xy[2],xy[3],delta,native,depthMode,modifyLocation,modifyEnabled,x,y,z,minW,area,unsigned(glIsEnabled(GL_CULL_FACE)),cull,front,unsigned(glIsEnabled(GL_DEPTH_TEST)),depthFunc,range[0],range[1],range[0]+(z+1)*.5f*(range[1]-range[0]),stored,unsigned(read));
#endif
}

#include "NativeStereoWindow.inl"
#include "NativeSilhouetteDepth.inl"
inline void RefreshBackdropState(){
    if(!gMrMetadataPending||!gBeginDirectEye)return;
    stereo_draw::state.hudTarget=false;
    stereo_draw::state.gl.End();
    RMGXRDirectEyeFrame metadata;metadata.requestStateOnly=1;
    if(!gBeginDirectEye(gDirectUser,&metadata)||metadata.version!=RMGXR_DIRECT_EYE_ABI)return;
    ApplySceneCameraPolicy(metadata.gameCameraLock);
    ApplyBackdropPolicy(metadata);
    gMrMetadataPending=false;
}

inline bool PaperSkyCopy(){
    const auto& tile=raster_panorama::drawTile;
    return tile.valid && gDP.otherMode.cycleType==G_CYC_COPY &&
        gDP.textureImage.format==G_IM_FMT_CI && gDP.textureImage.size==G_IM_SIZ_8b &&
        SharedRomKey()==paper_dialogue::UsRom &&
        mixed_reality::PaperSkyStrip(gDP.textureImage.width,tile.pixels);
}

inline bool VerifiedSkyPrefix(bool cpuPresentation,bool sourceImage,bool late,bool backgroundOnly){
    if(cpuPresentation||sourceImage||late||manual_draw::current.active||overlay::gSharedPhase.world||
       gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||gDP.otherMode.cycleType!=G_CYC_COPY||
       gDP.textureImage.format!=G_IM_FMT_CI||gDP.textureImage.size!=G_IM_SIZ_8b)return false;
    // Preserve the game's own first-frame signature. Other titles need an
    // unambiguous background command and a preceding world, never just CI8.
    if(SharedRomKey()==paper_dialogue::UsRom)return PaperSkyCopy();
    if(!overlay::SharedCandidate()||gPureRasterMenu||overlay::gSharedPhase.geometry)return false;
    return mixed_reality::SharedSkyStrip(raster_panorama::drawTile,gRasterPreviousWorld,backgroundOnly,
        VI.width,VI.height,gDP.textureImage.address,gDP.textureImage.width,
        gDP.colorImage.address,gDP.colorImage.size,gDP.depthImageAddress);
}

#include "NativeSourceBand.inl"
#include "NativeLayerColorProbe.inl"
class ScopedHunterTint
{
public:
    explicit ScopedHunterTint(std::uint32_t packed)
    {
        if (packed == 0)
            return;
        GLint program = 0;
        glGetIntegerv(GL_CURRENT_PROGRAM, &program);
        if (program == 0)
            return;
        location = UniformLocation(program, uniform_locations::Slot::HunterTint);
        if (location < 0)
            return;
        const auto rgb = packed - 1;
        glUniform4f(location, float((rgb >> 16) & 255U) / 255.f,
            float((rgb >> 8) & 255U) / 255.f, float(rgb & 255U) / 255.f, 0.85f);
    }

    ~ScopedHunterTint()
    {
        if (location >= 0)
            glUniform4f(location, 0.f, 0.f, 0.f, 0.f);
    }

private:
    GLint location = -1;
};

template <typename DrawFn>
inline void DrawPair(bool stereoGeometry, bool fullscreenRect, DrawFn&& draw, bool ndcGeometry = false, bool copyPass = false, unsigned route = 0, bool hudDraw=false, const camera::Matrix* billboard=nullptr, bool rasterBackdrop=false, bool rasterGeometry=false, bool veilDraw=false, const gradient::Band* gradientBand=nullptr, bool sourceImageBackground=false, bool fullSourceImage=false, bool authoredRasterBackdrop=false,bool cpuPresentation=false,bool objectPlane=false,bool lateRasterBackdrop=false,bool primitiveRect=false,bool authoredFullRect=false,bool preparationClear=false)
{
    frame_environment::Local().Activate();

    auto& batch = stereo_draw::state;
    if (batch.pending && (route!=1 || !stereoGeometry || copyPass || hudDraw || rasterGeometry ||
        billboard || gEnvironmentDraw || primitiveRect || manual_draw::current.active || inspector::CurrentRoute()))
        batch.Flush();
    perf::Scope dispatchTiming(perf::Bucket::Dispatch);
    GLint observedSource=0;
    if(inspector::CurrentRoute())glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&observedSource);
    const auto measuredDraw=[&]{
        const SilhouetteDepthScope silhouetteMask(stereoGeometry&&!rasterGeometry,copyPass);
        perf::Scope callbackTiming(perf::Bucket::Callback);
        const ScopedHunterTint tint(inspector::currentTint);
        draw();
    };
    const auto observedDraw=[&]{inspector::ObserveDraw(measuredDraw,[&]{
        GLint target=0;glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);
        const auto pass=inspector::MatchTarget(unsigned(target),unsigned(observedSource),
            gEyeFramebuffers[gRenderBank][0],gEyeFramebuffers[gRenderBank][1],gHudFramebuffer);
        if(pass==inspector::Pass::Source)CaptureModelSourcePixels(unsigned(target),stereoGeometry&&!rasterGeometry);
        return pass;
    });};

    // Paper Mario clears the four margins separately. Keep those writes on
    // the flat framebuffer used by the desktop and headset screen, without
    // projecting black borders into the tabletop or its HUD.
    if(primitiveRect && manual_draw::current.sourceOnly){
        inspector::RouteReason(inspector::Reason::PaperBorder);
        GLint program=0;
        glGetIntegerv(GL_CURRENT_PROGRAM,&program);
        ResetStereoPass(program);
        observedDraw();
        return;
    }

    if(Enabled()&&DirectEnabled()&&route!=2&&stereoGeometry&&!rasterGeometry&&!copyPass&&!RSP.LLE&&!manual_draw::current.active&&!gEnvironmentDraw&&!gDP.otherMode.depthCompare&&!gDP.otherMode.depthUpdate&&gStageOverlayParams&&model_backdrop::EmptyProjectiveLayer(*gStageOverlayParams)){
        if(route!=1)observedDraw();return;
    }
    if(route!=2&&overlay::SharedCandidate()&&(stereoGeometry||rasterGeometry)&&!hudDraw&&!rasterBackdrop&&!veilDraw&&!gEnvironmentDraw){
        const bool flatCard=stereoGeometry&&!rasterGeometry&&!manual_draw::current.active&&!RSP.LLE&&!gDP.otherMode.depthCompare&&!gDP.otherMode.depthUpdate&&gStageOverlayParams&&overlay::gSharedPhase.rasterCanvas.FlatLayer(gDP.colorImage.address,*gStageOverlayParams);
        if(!flatCard)overlay::gSharedPhase.rasterCanvas.World(gDP.colorImage.address);
    }

    // A proved sampled UI producer stays source-only, even when its width
    // equals the VI width. Never render its private camera into world eyes.
    if(Enabled()&&DirectEnabled()&&!manual_draw::current.active&&overlay::SharedCandidate()&&gDP.colorImage.width==VI.width&&gDP.colorImage.address!=gDP.depthImageAddress&&sampled_panel::producers.MightContain(gDP.colorImage.address)){
        const auto*image=frameBufferList().findBuffer(gDP.colorImage.address);
        if(image&&image->m_height>0&&image->m_height<=two_d::LogicalHeight(VI.height)/2&&image->m_pTexture&&
           sampled_panel::producers.Contains(overlay::ScreenObjectGame(),
            {image->m_startAddress,image->m_endAddress,image->m_width,image->m_height,image->m_size,image->m_isDepthBuffer},u32(image->m_pTexture->name))){
            inspector::RouteReason(inspector::Reason::AuxiliaryTarget);
            if(route!=1){GLint program=0;glGetIntegerv(GL_CURRENT_PROGRAM,&program);ResetStereoPass(program);observedDraw();}return;
        }
    }
    if(preparationClear&&!manual_draw::current.active&&route!=1&&Enabled()&&DirectEnabled()&&
       gPreparationClear.Stage(PreparationClearKey(),{gDP.rectColor.r,gDP.rectColor.g,gDP.rectColor.b,gDP.rectColor.a})){
        inspector::RouteReason(inspector::Reason::PreparationClear);
        static unsigned notes=0;if(notes++<6)LOG(LOG_MINIMAL,"1.13Q PREPARATION-CLEAR source-only color=%u; preserve completed raster scene until this target paints",gDP.colorImage.address);
        observedDraw();return;
    }
    const bool mainMrTarget=gDP.colorImage.width==VI.width&&gDP.colorImage.address!=gDP.depthImageAddress;
    if(Enabled()&&DirectEnabled()&&mainMrTarget&&!copyPass)RefreshBackdropState();
    if(gPaperSky.measureEntrance&&mainMrTarget&&!copyPass){
        if(stereoGeometry&&!rasterGeometry&&!billboard&&!gEnvironmentDraw&&route!=2&&
           gStageOverlayParams&&gSP.matrix.modelViewi==0&&gDP.otherMode.depthCompare&&
           gDP.otherMode.depthUpdate&&!manual_draw::current.active&&!RSP.LLE){
            camera::Matrix view;
            const auto* projection=&gSP.matrix.projection[0][0];
            if(camera_lock::ProjectionView(projection,view)){
                gSceneCameraLock.Observe(view.data());
                gPaperSky.Observe(*gStageOverlayParams,projection,view);
            }
        }
        if(route!=1)observedDraw();
        return;
    }
    // A source-camera window must bypass all native reprojection, cached-eye
    // substitution and panorama/UI routing. Synthetic preclip expansion has
    // no authored source contribution; only the normally clipped pass belongs here.

    if(primitiveRect&&!copyPass&&route==0&&gSourceBandDraw)CaptureSourceBand(draw,ndcGeometry);
    if(DispatchRasterMenu(observedDraw,ndcGeometry,route,copyPass,stereoGeometry&&!hudDraw&&!rasterBackdrop&&!rasterGeometry&&!veilDraw))return;
    if(::rmgxr::stereo_window::Enabled()&&Enabled()&&DirectEnabled()){
        GLint program=0;glGetIntegerv(GL_CURRENT_PROGRAM,&program);
        if(DispatchStereoWindow(program,observedDraw,ndcGeometry,route,mainMrTarget,copyPass,stereoGeometry&&!hudDraw&&!rasterBackdrop&&!rasterGeometry&&!veilDraw))return;
    }
    // A VI can split a verified sky prefix from the world.
    // Keep the flat source draw. Hidden strips alone must not borrow eyes
    // and replace the last complete scene and its pose with a key-only pair.
    const bool skyPrefix=gMixedRealityMode==1&&primitiveRect&&mainMrTarget&&!copyPass&&
        VerifiedSkyPrefix(cpuPresentation,sourceImageBackground,lateRasterBackdrop,
            route==0&&rasterBackdrop&&!hudDraw&&!veilDraw&&!stereoGeometry&&!rasterGeometry&&
            !fullSourceImage&&!authoredFullRect&&!ndcGeometry&&!gScreenAttachmentDraw);
    const bool paperSky=skyPrefix&&SharedRomKey()==paper_dialogue::UsRom;
    if(Enabled()&&DirectEnabled()&&gMixedRealityMode==1)
        gMrRasterMenu.Observe(gDP.colorImage.address,mainMrTarget,copyPass,primitiveRect,authoredFullRect,skyPrefix);
    const bool hiddenSkyPrefix=skyPrefix&&mixed_reality::Hide(gMixedRealityMode,gMixedRealityHideBackdrop);
    const bool mrReady=gMixedRealityMode!=0&&Enabled()&&DirectEnabled()&&mainMrTarget&&!copyPass&&!hiddenSkyPrefix&&EnsureTargets();
    const auto mrSourceOnly=[&]{
        if(overlay::SharedCandidate()){
            const auto sourceRole=two_d::Resolve({route,copyPass,stereoGeometry,rasterGeometry,rasterBackdrop,hudDraw,veilDraw});
            if(gMixedRealityMode==0&&sourceRole==two_d::Role::Background)overlay::gSharedPhase.Backdrop();
            else overlay::gSharedPhase.ObserveHiddenBackdrop(gMixedRealityMode,sourceRole);
        }
        if((mrReady||(gMixedRealityMode==0&&EnsureTargets()))&&ClearTargetsIfNeeded())gFrameHasDraws=true;
        if(route!=1){GLint program=0;glGetIntegerv(GL_CURRENT_PROGRAM,&program);ResetStereoPass(program);observedDraw();}
    };
    const unsigned hideFlags=manual_draw::current.active?0u:gMixedRealityHideBackdrop;
    if(Enabled()&&DirectEnabled()&&mainMrTarget&&!copyPass&&mixed_reality::Skip(gMixedRealityMode,hideFlags,false,gEnvironmentDraw||gEnvironmentRasterCanvasDraw||gProjectiveSkyDraw||::rmgxr::mixed_raster::opaqueCapture,false)){mrSourceOnly();return;}

    if(!copyPass&&!manual_draw::current.active&&Enabled()&&DirectEnabled()&&overlay::ReflectedSceneViewport()){
        inspector::RouteReason(inspector::Reason::Hud);
        static unsigned secondaryNotes=0;if(route!=1&&secondaryNotes++<4)LOG(LOG_MINIMAL,"1.13D SECONDARY-SCENE source+HUD; reflected or clipped positive aperture; viewport=%.3f,%.3f centre=%.3f,%.3f clip=%.3f,%.3f,%.3f,%.3f; primary camera/depth untouched",gSP.viewport.vscale[0],gSP.viewport.vscale[1],gSP.viewport.vtrans[0],gSP.viewport.vtrans[1],float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry));
        scene_viewport::Dispatch(route,[&]{GLint program=0;glGetIntegerv(GL_CURRENT_PROGRAM,&program);
            DrawHud(program,observedDraw,ndcGeometry,0,true,true);
        });
        return;
    }

    if(gCpuCanvasSourceOnly){
        inspector::RouteReason(inspector::Reason::CpuRasterCanvas);
        if(route!=1){GLint sourceProgram=0;glGetIntegerv(GL_CURRENT_PROGRAM,&sourceProgram);ResetStereoPass(sourceProgram);}
        DispatchCpuCanvasSource(route,observedDraw);
        return;
    }
    if(route!=2&&DepthVolumesEnabled()&&depth_volume::current.key&&overlay::SharedCandidate()&&!cpuPresentation){
        const bool producer=gDP.colorImage.address&&gDP.colorImage.address==gDP.depthImageAddress;
        const unsigned cull=gSP.geometryMode&(G_CULL_FRONT|G_CULL_BACK);
        const bool consumer=!producer&&cull&&cull!=gDepthVolumeCull&&gDepthVolumePair.Matches(depth_volume::current,gDirectSerial,SharedRomKey());
        if((producer||consumer)&&cull&&(cull==G_CULL_FRONT||cull==G_CULL_BACK)){
            GLint sourceProgram=0;glGetIntegerv(GL_CURRENT_PROGRAM,&sourceProgram);
            std::array<camera::Matrix,2> transforms{};
            if(EnsureTargets()&&ClearTargetsIfNeeded()&&PrepareNativeCamera(sourceProgram,true,transforms,nullptr,false,false)){
                const bool flip=gSP.viewport.vscale[0]*gSP.viewport.vscale[1]>0;
                static unsigned attempts=0;if(attempts++<6)LOG(LOG_MINIMAL,"0.99B.1 VOLUME-DRAW attempt producer=%u cull=%x",unsigned(producer),cull);
                if(gDepthVolumeGpu.DrawPass(&gDepthVolumeApi,gEyeFramebuffers[gRenderBank],kEyeWidth,kEyeHeight,transforms,producer,flip,depth_volume::current.alpha,observedDraw)){
                    if(producer){gDepthVolumePair.Begin(depth_volume::current,gDirectSerial,SharedRomKey());gDepthVolumeCull=cull;}else gDepthVolumePair.Reset();
                    inspector::RouteReason(inspector::Reason::StereoCallbacks);++gDirectPairs;gFrameHasDraws=true;
                    static unsigned notes=0;if(notes++<6)LOG(LOG_MINIMAL,"0.99C DEPTH-VOLUME stencil %s; matched geometry, eye terrain depth retained",producer?"begin":"finish");
                    if(route!=1)observedDraw();return;
                }
            }
            static unsigned failures=0;if(failures++<6)LOG(LOG_MINIMAL,"0.99B.1 VOLUME-DRAW rejected gpu-reason=%u",gDepthVolumeGpu.failure);
            if(producer)gDepthVolumePair.Reset();
        }
    }
    if(route!=2&&!copyPass)CaptureCachedStereoProducer();
    if((overlay::SharedCandidate()||manual_draw::current.active)&&!cpuPresentation&&two_d::SourceOnlyTarget(VI.width,gDP.colorImage.width,gDP.colorImage.address,gDP.depthImageAddress)){
        inspector::RouteReason(inspector::Reason::AuxiliaryTarget);
        two_d::RouteSourceOnlyTarget(VI.width,gDP.colorImage.width,route,observedDraw,gDP.colorImage.address,gDP.depthImageAddress);
        if(gDP.colorImage.address&&gDP.colorImage.address==gDP.depthImageAddress){static unsigned notes=0;if(notes++<3)LOG(LOG_MINIMAL,"0.98E DEPTH-PRODUCER source-only; color/depth=%x route=%u; no eye color/depth contamination",gDP.colorImage.address,route);}
        return;
    }


    const bool manualWorld=gManualGameUnits>0&&manual_draw::current.active&&manual_draw::current.rule.mode==RMGXR_HUNTER_RENDER_MANUAL_WORLD&&!copyPass&&route!=2;
    if(manualWorld&&primitiveRect&&!ndcGeometry){
        camera::Matrix plane;const auto&rule=manual_draw::current.rule;
        if(screen_geometry::ManualRasterPlane(&gSP.matrix.projection[0][0],rule.distance,rule.scale,gManualGameUnits,plane)){
            plane[12]+=rule.offsetX*gManualGameUnits;
            plane[13]+=rule.offsetY*gManualGameUnits;
            std::array<camera::Matrix,2>clips;for(unsigned eye=0;eye<2;++eye)clips[eye]=camera::Multiply(camera::Multiply(gNativeClipFromGameView[eye],gSceneCameraLock.Correction()),plane);
            GLint program=0;glGetIntegerv(GL_CURRENT_PROGRAM,&program);
            if(DrawHunterPlane(program,observedDraw,false,route,rule,&clips))return;
        }
    }
    if(manual_draw::current.active&&!copyPass&&route!=2&&
       (manual_draw::current.rule.mode==RMGXR_HUNTER_RENDER_MANUAL_HUD||manual_draw::current.rule.mode==RMGXR_HUNTER_RENDER_MANUAL_BACKGROUND)){
        GLint program=0;glGetIntegerv(GL_CURRENT_PROGRAM,&program);
        // World/stereo intent does not change the source shader coordinate domain.
        if(DrawHunterPlane(program,observedDraw,ndcGeometry,route,manual_draw::current.rule))return;
    }
    const TriangleTargetScope triangleTarget(!primitiveRect&&hudDraw&&!copyPass&&route!=2);
    if(gScreenAttachmentDraw&&!manual_draw::current.active&&!copyPass&&route!=2){hudDraw=false;rasterBackdrop=false;sourceImageBackground=false;veilDraw=false;rasterGeometry=true;fullscreenRect=false;}
    const bool spriteWorld=route!=2&&!copyPass&&!stereoGeometry&&hudDraw&&!rasterBackdrop&&!veilDraw&&!sourceImageBackground&&!manual_draw::current.active&&overlay::SpriteWorldRaster();
    if(spriteWorld){hudDraw=false;rasterGeometry=true;}
    if(manualWorld){stereoGeometry=true;hudDraw=false;rasterBackdrop=false;sourceImageBackground=false;veilDraw=false;fullscreenRect=false;}
    if(route!=2&&stereoGeometry&&!hudDraw&&!rasterBackdrop&&!copyPass){
        gSourceSurround.Observe(VI.width,::rmgxr::two_d::LogicalHeight(VI.height),gDP.colorImage.address,gDP.depthImageAddress,
            gSP.viewport.vscale,gSP.viewport.vtrans,{float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)});
    }
    if(route!=2&&stereoGeometry&&!copyPass){overlay::gSharedPhase.geometry=true;overlay::gSharedPhase.encodedMenu.Observe(gSP.matrix.modelViewi<32&&encoded_raster::Camera(&gSP.matrix.projection[0][0],&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0]),gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate);}
    CompatibilityAttempt(copyPass,route);

    if(!::rmgxr::sparse_sky::dispatch.pixel&&(stereoGeometry||rasterGeometry||hudDraw||veilDraw||rasterBackdrop||sourceImageBackground||copyPass))if(!mixed_reality::Hide(gMixedRealityMode,gMixedRealityHideBackdrop)&&gMixedRealityMode!=2)FlushSparseField();
    if(two_d::StartsWorldPass({route,copyPass,stereoGeometry,rasterGeometry,rasterBackdrop,hudDraw,veilDraw},overlay::PixelUI(),gEnvironmentDraw)){if(!overlay::gSharedPhase.world&&!mixed_reality::Hide(gMixedRealityMode,gMixedRealityHideBackdrop))RenderStableClouds();
        overlay::gSharedPhase.WorldScissor(gDP.colorImage.address,{float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)});overlay::gSharedPhase.World();overlay::gSharedPhase.ObserveWorldScope(overlay::DmaMenuScope(),gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate);if(overlay::gSharedPhase.depthWorld&&overlay::gSharedPhase.BeforeTargetDepth(overlay::DmaMenuScope())){static unsigned notes=0;if(notes<4){++notes;LOG(LOG_MINIMAL,"1.13B TARGET-DEPTH-PHASE: native pre-depth stage belongs to current color target; prior target depth cannot classify its backdrop as HUD");}}if(gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate)overlay::gSharedPhase.depthWorld=true;}
    const auto drawOriginal=[&] {if(route!=1)observedDraw();};
    // A proved destination-independent raster environment cannot migrate to
    // final HUD merely because an earlier, other-target draw seeded world.
    if(!manualWorld&&::rmgxr::mixed_raster::opaqueCapture&&route!=2&&Enabled()&&DirectEnabled()){
        GLint program=0;glGetIntegerv(GL_CURRENT_PROGRAM,&program);
        if(EnsureTargets()&&ClearTargetsIfNeeded()&&DrawEnvironmentCanvas(program,observedDraw)){
            CompatibilityNative();inspector::RouteReason(inspector::Reason::StereoCallbacks);gSeenStereoGeometryThisFrame=true;drawOriginal();return;
        }
    }
    const auto role=two_d::Resolve({route,copyPass,stereoGeometry,rasterGeometry,rasterBackdrop,hudDraw,veilDraw});
    if(!manual_draw::current.active&&route!=2&&!copyPass&&(role==two_d::Role::Background||role==two_d::Role::Ui||stereoGeometry||rasterGeometry)&&
       !hiddenSkyPrefix&&gPreparationClear.Matches(PreparationClearKey())&&gDirectHudDraws==0&&EnsureTargets()){
        std::array<float,4>color{};
        if(gPreparationClear.Take(PreparationClearKey(),color)&&::rmgxr::frame_base::current.Queue(gDP.colorImage.address,color)){
            gClearPending=true;ClearTargetsIfNeeded();
            static unsigned notes=0;if(notes++<6)LOG(LOG_MINIMAL,"1.13Q PREPARATION-COMMIT color=%u first visible draw; scalar base/depth initialization only, no source replay",gDP.colorImage.address);
        }
    }
    if(role==two_d::Role::Background&&sourceImageBackground&&!manual_draw::current.active&&Enabled()&&DirectEnabled()){
        GLint sourceProgram=0;glGetIntegerv(GL_CURRENT_PROGRAM,&sourceProgram);
        if(DrawCachedColorDepth(sourceProgram)){inspector::RouteReason(inspector::Reason::CachedDepthImage);drawOriginal();return;}
    }

    // Paper Mario submits the flat sky as pre-world CI8 strips. Filter them
    // before either repeat path or the single-plane fallback can paint eyes.
    // Preserve late overlays, framebuffer images and depth-bearing scenery.
    bool skyStrip=false;
    if(gMixedRealityMode==0&&(hideFlags&mixed_reality::HideNativeSky)&&role==two_d::Role::Background&&
       primitiveRect&&!cpuPresentation&&!sourceImageBackground&&!lateRasterBackdrop&&!overlay::gSharedPhase.world&&
       !gDP.otherMode.depthCompare&&!gDP.otherMode.depthUpdate&&raster_panorama::drawTile.valid){
        const auto& tile=raster_panorama::drawTile;
        skyStrip=(gRasterPreviousWorld&&(flat_repeat::Valid(tile,VI.width,VI.height)||
            raster_panorama::Eligible(tile.command,VI.width,VI.height)))||
            PaperSkyCopy();
    }
    if(Enabled()&&DirectEnabled()&&mainMrTarget&&!copyPass&&mixed_reality::Skip(gMixedRealityMode,hideFlags,role==two_d::Role::Background,gEnvironmentDraw,role==two_d::Role::Veil,skyStrip)){mrSourceOnly();return;}
    ObserveCpuCanvasWorld(role,route);
    if(::rmgxr::telephoto::TraceEnabled()&&role==two_d::Role::Ui)++::rmgxr::telephoto::diagnostics.hudRoutes;
    const char*trace=rmgxr::frame_environment::Get(rmgxr::frame_environment::Key::TRACE_2D);
    if(trace&&trace[0]=='1'){
        static std::array<uint64_t,unsigned(two_d::Role::Count)*unsigned(two_d::UiGate::Count)>counts{};
        static uint64_t rom=0,lastSerial=~uint64_t(0);const uint64_t currentRom=HEADER?(uint64_t(sky::Word(HEADER,0x10))<<32)|sky::Word(HEADER,0x14):0;
        if(rom!=currentRom){rom=currentRom;counts.fill(0);}
        const auto gate=overlay::SharedUiGate();
        auto&count=counts[unsigned(role)*unsigned(two_d::UiGate::Count)+unsigned(gate)];++count;
        if(count<=3||(gDirectSerial%600==0&&lastSerial!=gDirectSerial)){
            lastSerial=gDirectSerial;const auto*p=&gSP.matrix.projection[0][0];
            LOG(LOG_MINIMAL,"0.45A SHARED-2D role=%s genericGate=%s count=%llu serial=%llu route=%u VI=%ux%u target=%u cycle=%u depth=%u/%u ortho=%d geom=%x P=[%.6g %.6g %.6g %.6g %.6g %.6g]",two_d::Name(role),two_d::GateName(gate),static_cast<unsigned long long>(count),static_cast<unsigned long long>(gDirectSerial),route,VI.width,VI.height,gDP.colorImage.width,unsigned(gDP.otherMode.cycleType),unsigned(gDP.otherMode.depthCompare),unsigned(gDP.otherMode.depthUpdate),int(two_d::PixelOrtho(p,VI.width,VI.height)),gSP.geometryMode,p[0],p[5],p[10],p[12],p[13],p[15]);
        }
    }
    // Resolve/copy passes never acquire, clear or draw onto runtime eye targets,
    // even if an upstream descriptor also carries UI evidence.
    if(role==two_d::Role::Resolve){inspector::RouteReason(inspector::Reason::CopyResolve);drawOriginal();return;}

    if(role==two_d::Role::AlreadyDrawn){inspector::RouteReason(inspector::Reason::OriginalAfterPreclip);observedDraw();return;} // Already rendered into both eyes before original CPU clipping.
    if(primitiveRect&&!manual_draw::current.active&&Enabled()&&DirectEnabled()){GLint maskProgram=0;glGetIntegerv(GL_CURRENT_PROGRAM,&maskProgram);if(DrawModelMask(maskProgram,observedDraw,ndcGeometry,route)){inspector::RouteReason(inspector::Reason::StereoCallbacks);return;}}
    if(role==two_d::Role::Background&&Enabled()&&DirectEnabled()){
        GLint program=0;glGetIntegerv(GL_CURRENT_PROGRAM,&program);
        if(overlay::SharedCandidate()){
            inspector::RouteReason(inspector::Reason::SharedBackdrop);overlay::gSharedPhase.Backdrop();
            if(gEnvironmentRasterCanvasDraw&&gNativeCamera&&gExternalTargets&&EnsureTargets()&&ClearTargetsIfNeeded()&&DrawEnvironmentCanvas(program,observedDraw)){CompatibilityNative();gSeenStereoGeometryThisFrame=true;drawOriginal();return;}
            if(::rmgxr::hud_interleave::pixelProbe)::rmgxr::hud_interleave::pixelProbe(0,program,ndcGeometry);
            if(CaptureModelCard(observedDraw,ndcGeometry,route))return;
            // Supply a local override only to the game's sky strips. Preserve
            // the original UVs, scroll, repetition and every other backdrop.
            std::array<camera::Matrix,2> skyClips;
            const std::array<camera::Matrix,2>* sky=nullptr;
            if(paperSky&&mrReady&&gNativeCamera&&gPaperSky.ready&&gPaperSkyAdjustment[15]==1.f){
                const auto plane=gPaperSky.Plane(gPaperSkyAdjustment);
                for(unsigned e=0;e<2;++e)skyClips[e]=camera::Multiply(gNativeClipFromGameView[e],plane);
                sky=&skyClips;
            }
            if(!lateRasterBackdrop&&(DrawFlatRepeat(program,observedDraw,ndcGeometry,route,sky)||(!sky&&DrawRasterPanorama(program,observedDraw,ndcGeometry,route)))){
                drawOriginal();
                if(::rmgxr::hud_interleave::pixelProbe)::rmgxr::hud_interleave::pixelProbe(2,program,ndcGeometry);
                return;
            }
            CaptureVisitedBackdrop(program,observedDraw,ndcGeometry);
            DrawSharedBackdrop(program,observedDraw,ndcGeometry,route,gradientBand,sourceImageBackground,fullSourceImage,authoredRasterBackdrop,cpuPresentation,lateRasterBackdrop,sky);
            if(::rmgxr::hud_interleave::pixelProbe)::rmgxr::hud_interleave::pixelProbe(2,program,ndcGeometry);
            return;
        }
        drawOriginal();return;
    }
    if(role==two_d::Role::Veil&&Enabled()&&DirectEnabled()){inspector::RouteReason(inspector::Reason::Veil);GLint program=0;glGetIntegerv(GL_CURRENT_PROGRAM,&program);DrawEyeVeil(program,observedDraw,ndcGeometry,route);return;}
    const char* worldFlag=rmgxr::frame_environment::Get(rmgxr::frame_environment::Key::NATIVE_WORLD_ONLY);
    const char* cameraFlag=rmgxr::frame_environment::Get(rmgxr::frame_environment::Key::NATIVE_CAMERA);
    const bool worldOnly=DirectEnabled()&&worldFlag&&worldFlag[0]=='1'&&cameraFlag&&cameraFlag[0]=='1';
    const char* hudFlag=rmgxr::frame_environment::Get(rmgxr::frame_environment::Key::NATIVE_HUD);
    if(role==two_d::Role::Ui&&Enabled()&&DirectEnabled()&&hudFlag&&hudFlag[0]=='1'){
        GLint program=0;glGetIntegerv(GL_CURRENT_PROGRAM,&program);



        const bool sourceCopy=overlay::SharedCandidate()&&overlay::GenericUiTarget()&&hud_blend::SourceColorCopy(
            gDP.otherMode.cycleType,gDP.otherMode.alphaCompare,gDP.otherMode.cvgXAlpha,gDP.otherMode.alphaCvgSel,
            gDP.otherMode.c1_m1a,gDP.otherMode.c1_m1b,gDP.otherMode.c1_m2a,gDP.otherMode.c1_m2b);
        inspector::RouteReason(inspector::Reason::Hud);DrawHud(program,observedDraw,ndcGeometry,route,two_d::NaturalAlpha(role),overlay::SharedCandidate()&&(gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate),sourceCopy,primitiveRect&&!copyPass&&!gDP.otherMode.depthCompare&&!gDP.otherMode.depthUpdate&&gSP.matrix.modelViewi<32&&encoded_raster::Camera(&gSP.matrix.projection[0][0],&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0]),!primitiveRect&&(overlay::InsetPixelPanelCamera()||overlay::PlanarMiniMapCamera()));return;
    }
    if(!manualWorld&&gEnvironmentRasterCanvasDraw&&Enabled()&&DirectEnabled()&&gNativeCamera&&gExternalTargets){
        GLint program=0;glGetIntegerv(GL_CURRENT_PROGRAM,&program);
        if(EnsureTargets()&&ClearTargetsIfNeeded()&&(gProjectiveSkyDraw?DrawProjectiveSky(program):DrawEnvironmentCanvas(program,observedDraw))){
            inspector::RouteReason(inspector::Reason::StereoCallbacks);drawOriginal();return;
        }
    }
    if(worldOnly&&!stereoGeometry&&!rasterGeometry){inspector::RouteReason(inspector::Reason::WorldOnlyUnclassified);drawOriginal();return;}
    if (!Enabled()) {
        inspector::RouteReason(inspector::Reason::Disabled);drawOriginal();
        return;
    }

    // While the headset is asleep there is no eye state to save. Asking
    // the driver about each invisible mesh can serialize the GL queue for
    // thousands of queries per frame. Never remember a failed acquisition.
    const bool checkEyesFirst = batch.checkEyesFirst && DirectEnabled() &&
        !config.video.threadedVideo && !stereo_window::Enabled() && !inspector::CurrentRoute();
    if (checkEyesFirst && !EnsureTargets()) {
        inspector::RouteReason(inspector::Reason::TargetsUnavailable);
        drawOriginal();
        return;
    }

    GLint viewport[4] = {0, 0, 0, 0};
    GLint program = 0;
    GLint originalReadFramebuffer = 0;
    GLint originalDrawFramebuffer = 0;
    perf::Scope stateTiming(perf::Bucket::StateSnapshot);
    auto& bindings = batch.gl;
    const auto readBinding = [&](int& field, GLenum key) {
        return bindings.Read(field,[&] { GLint value=0; glGetIntegerv(key,&value); return value; });
    };
    bindings.View(viewport,[](int* v){glGetIntegerv(GL_VIEWPORT,v);});
    program = readBinding(bindings.program, GL_CURRENT_PROGRAM);
    originalReadFramebuffer = readBinding(bindings.read, GL_READ_FRAMEBUFFER_BINDING);
    originalDrawFramebuffer = batch.pending ? GLint(batch.source) :
        readBinding(bindings.draw, GL_DRAW_FRAMEBUFFER_BINDING);
    stateTiming.Stop();

    if (viewport[2] < 1 || viewport[3] < 1 || program <= 0 || (!checkEyesFirst && !EnsureTargets())) {
        inspector::RouteReason(inspector::Reason::TargetsUnavailable);drawOriginal();
        return;
    }

    if (!ClearTargetsIfNeeded()) {
        inspector::RouteReason(inspector::Reason::ClearUnavailable);drawOriginal();
        return;
    }

    perf::Scope projectionTiming(perf::Bucket::ProjectionSetup);
    const GLboolean scissorEnabled = bindings.Read(bindings.scissor,[] { return int(glIsEnabled(GL_SCISSOR_TEST)); });
    const auto source = raster_mapping::SourceToNdc(VI.width,VI.height,ndcGeometry);
    const bool sourceValid = ndcGeometry || (VI.width > 0 && VI.height > 0);
    const bool projectionReady = !gExternalTargets ||
        (sourceValid && DirectProjectionReady(program));
    const bool mirrorToEyes = projectionReady && !(fullscreenRect && gSeenStereoGeometryThisFrame && !rasterGeometry);

    std::array<camera::Matrix,2> nativeTransforms{};
    const bool nativeCamera = mirrorToEyes && PrepareNativeCamera(program,stereoGeometry||rasterGeometry,nativeTransforms,billboard,rasterGeometry,true,spriteWorld,objectPlane);
    projectionTiming.Stop();
    if(nativeCamera&&stereoGeometry&&!rasterGeometry&&!billboard&&!gEnvironmentDraw)DrawSplitBase();
    if(::rmgxr::telephoto::TraceEnabled()&&(stereoGeometry||rasterGeometry)){auto&d=::rmgxr::telephoto::diagnostics;d.nativeOk+=nativeCamera;d.nativeFailed+=!nativeCamera;}
    if(nativeCamera&&stereoGeometry&&!rasterGeometry&&!gEnvironmentDraw&&!mixed_reality::Hide(gMixedRealityMode,gMixedRealityHideBackdrop))PublishSourceBandSky();
    if(nativeCamera)FinalizeVisitedBoard();
    if(nativeCamera&&stereoGeometry&&!rasterGeometry&&!hudDraw&&!gEnvironmentDraw&&gStageOverlayParams)AttachModelCard(*gStageOverlayParams,nativeTransforms);
    if(nativeCamera&&stereoGeometry&&!rasterGeometry&&!billboard&&!gEnvironmentDraw&&!RSP.LLE&&!manual_draw::current.active){
        bool identity=gSP.matrix.modelViewi<32;const float*m=identity?&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0]:nullptr;
        if(identity)for(unsigned i=0;i<16;++i)identity=identity&&std::abs(m[i]-(i%5==0?1.f:0.f))<.00001f;
        const bool stage=identity&&overlay::gSharedPhase.background&&!gDP.otherMode.depthCompare&&!gDP.otherMode.depthUpdate&&gDP.colorImage.width==VI.width&&gDP.colorImage.address!=gDP.depthImageAddress;
        if(gStageOverlayParams)gStageOverlay.Observe(ScreenAttachmentView(),*gStageOverlayParams,nativeTransforms,stage);
    }
    if(nativeCamera&&stereoGeometry&&!rasterGeometry&&!billboard&&!gEnvironmentDraw&&!RSP.LLE&&!manual_draw::current.active&&
       gDP.otherMode.depthCompare&&gDP.otherMode.depthUpdate&&gSP.matrix.modelViewi<32&&gDP.colorImage.width==VI.width){
        if(gStageOverlayParams&&overlay::SharedCandidate()&&gDP.colorImage.address!=gDP.depthImageAddress)gWorldAimSurface.Observe(ScreenAttachmentView(),*gStageOverlayParams,nativeTransforms);
        const float*m=&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0];
        if(std::abs(m[12])+std::abs(m[13])+std::abs(m[14])>1&&std::abs(m[15]-1)<.001f)
            gScreenActors.Observe(ScreenAttachmentView(),&gSP.matrix.combined[3][0],nativeTransforms);
    }
    if(nativeCamera&&gPrimitiveSurfaceDraw&&!gEnvironmentDraw&&!rasterGeometry&&!billboard&&gSP.matrix.modelViewi<32){
        const auto coeff=::rmgxr::primitive_clip_depth::Recover(&gSP.matrix.projection[0][0],&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0],true);
        gPrimitiveRasterAnchor.Observe(gDirectSerial,gDP.colorImage.address,gDP.depthImageAddress,&gSP.matrix.projection[0][0],&gSP.matrix.combined[3][0],gSP.viewport.vscale,gSP.viewport.vtrans,coeff,gDP.primDepth.z,nativeTransforms);
    }
    if(worldOnly&&!nativeCamera){inspector::RouteReason(inspector::Reason::NativeProjectionRejected);ResetStereoPass(program);drawOriginal();return;}
    GLint previousFrontFace = GL_CCW;
    // The ordinary triangle shader maps raw game clip Y using -vscale[1].
    // Native camera bypasses that viewport mapping; compensate its orientation
    // change in the front-face rule, just as the raster plane route does.
    const bool flipWinding = gExternalTargets && (nativeCamera ?
        gSP.viewport.vscale[0] * gSP.viewport.vscale[1] > 0 : source[0]*source[1] < 0);
    if(!projectionReady)inspector::RouteReason(inspector::Reason::ProjectionUnavailable);
    else if(!mirrorToEyes)inspector::RouteReason(inspector::Reason::LateFullscreen);
    if(!mixed_reality::Hide(gMixedRealityMode,gMixedRealityHideBackdrop)&&mirrorToEyes&&nativeCamera&&stereoGeometry&&!rasterGeometry&&!gEnvironmentDraw){auto&held=gRetainedMixedSky;if(held.valid&&held.edgeFill==3&&held.sourceDepth==gDP.depthImageAddress&&gDP.colorImage.width==VI.width){const auto*main=frameBufferList().findBuffer(gDP.colorImage.address);if(main&&main->m_isMainBuffer)held.ObserveTarget(gDP.colorImage.address);}RenderRetainedMixedSkyFromProjection();}
    if(mirrorToEyes&&nativeCamera&&stereoGeometry&&!rasterGeometry&&!gEnvironmentDraw)FlushHudInterleave();
    if(route!=2&&mirrorToEyes&&nativeCamera&&!gEnvironmentDraw)FlushCylindricalCap();
    if(route!=2&&mirrorToEyes&&nativeCamera&&gEnvironmentDraw&&!gScreenAttachmentDraw)QueueCylindricalCap(program);
    const bool canvasRendered=mirrorToEyes&&nativeCamera&&gEnvironmentCanvasDraw&&!rasterGeometry&&!billboard&&DrawEnvironmentCanvas(program,observedDraw);
    if(canvasRendered){CompatibilityNative();inspector::RouteReason(inspector::Reason::StereoCallbacks);gSeenStereoGeometryThisFrame=true;}
    struct PairRasterApi{
        void Viewport(int x,int y,int w,int h){glViewport(x,y,w,h);}
        void ScissorEnabled(bool on){if(on)glEnable(GL_SCISSOR_TEST);else glDisable(GL_SCISSOR_TEST);}
    } pairRasterApi;
    ::rmgxr::eye_raster::NativePair<PairRasterApi> pairRaster(pairRasterApi,viewport,scissorEnabled);
    const bool nativeRasterPair=mirrorToEyes&&!canvasRendered&&nativeCamera;
    // Only projected eyes with scissor enabled change the source box.
    const bool projectEyeScissor = mirrorToEyes && !canvasRendered && !nativeCamera && scissorEnabled;
    GLint scissor[4]{};
    if (projectEyeScissor) glGetIntegerv(GL_SCISSOR_BOX, scissor);
    const bool cullEligible=nativeRasterPair&&stereoGeometry&&!rasterGeometry&&!billboard&&!gEnvironmentDraw&&!gScreenDepthDraw&&!gScreenAttachmentDraw&&!gCameraBackdropDraw&&!gPrimitiveRasterDraw&&!gPrimitiveSurfaceDraw&&!gCoplanarLayerDraw&&!manual_draw::current.active&&!RSP.LLE&&!gSP.matrix.rmgxrForcedCombined&&gDP.otherMode.depthSource==G_ZS_PIXEL;
    const auto eyeVisible=cullEligible&&::rmgxr::eye_cull::Enabled()?::rmgxr::eye_cull::Visible(nativeTransforms):std::array<bool,2>{true,true};
    const bool chain = batch.active && route==1 && cullEligible && gExternalTargets &&
        eyeVisible[0] && eyeVisible[1] && !inspector::CurrentRoute() && !gRoomLightQuad &&
        !gPrimitiveRasterDraw && !gPrimitiveSurfaceDraw && !gCoplanarLayerDraw;
    unsigned lastTarget = 0;
    const bool offstageActor = nativeRasterPair && route==1 && stereoGeometry && !rasterGeometry &&
                               !RSP.LLE && PaperOffstageActor();
    if (offstageActor) {
        inspector::RouteReason(inspector::Reason::PaperOffstageActor);
    } else if (mirrorToEyes&&!canvasRendered) {
        inspector::RouteReason(inspector::Reason::StereoCallbacks);
        if(nativeCamera){CompatibilityNative();}
        // The ordinary native mesh path can reject both eyes after all
        // camera, sky and HUD observers ran. Keep source and frame accounting
        // below, but never enter temporary GL state for an empty eye pair.
        if (!eyeVisible[0] && !eyeVisible[1]) {
            inspector::RouteReason(inspector::Reason::EyeFrustumCull);
            inspector::RouteReason(inspector::Reason::EyeFrustumCull);
        } else {
            if (flipWinding) {
                // The temporary front-face reversal is restored within this pair.
                previousFrontFace = readBinding(bindings.front, GL_FRONT_FACE);
                glFrontFace(previousFrontFace == GL_CW ? GL_CCW : GL_CW);
            }
            {
            struct SurfaceApi {
                void GetIntegerv(GLenum p,GLint*v){glGetIntegerv(p,v);}
                void DepthFunc(GLenum v){glDepthFunc(v);}
                void DepthMask(GLboolean v){glDepthMask(v);}
                void GetFloatv(GLenum p,GLfloat*v){glGetFloatv(p,v);}
                GLboolean IsEnabled(GLenum p){return glIsEnabled(p);}
                void Enable(GLenum p){glEnable(p);}
                void Disable(GLenum p){glDisable(p);}
                void PolygonOffset(float f,float u){glPolygonOffset(f,u);}
                void DepthRange(float n,float f){glDepthRangef(n,f);}
            } surfaceApi;
            const bool orthoFaces=nativeCamera&&!rasterGeometry&&!billboard&&!gEnvironmentDraw&&!gScreenDepthDraw&&!gPrimitiveSurfaceDraw&&!gPrimitiveRasterDraw&&!manual_draw::current.active&&gSP.texture.on&&gDP.otherMode.depthCompare&&gDP.otherMode.depthUpdate&&gDP.otherMode.depthSource==G_ZS_PIXEL&&overlay::gSharedPhase.orthographicWorld.Matches(&gSP.matrix.projection[0][0],gDP.colorImage.address);
            const ::rmgxr::orthographic_scene::FaceScope<SurfaceApi> faceScope(&surfaceApi,orthoFaces);
            const ScreenAttachmentDepth attachmentDepth(nativeCamera&&gScreenAttachmentDraw,gRoomLightQuad!=nullptr||gTriangleTargetDraw);
            const ScreenCursorBlend cursorBlend(program,nativeCamera&&gScreenAttachmentCursor);
            SourceDepthMaskApi sourceMaskApi;float sourceScaleX=0,sourceScaleY=0;GLint sourceFunction=0;
            GLuint sourceDepth=0;
            if(nativeCamera&&gPrimitiveRasterDraw&&primitiveRect&&glIsEnabled(GL_DEPTH_TEST)){sourceDepth=RasterSourceDepth(sourceScaleX,sourceScaleY);glGetIntegerv(GL_DEPTH_FUNC,&sourceFunction);}
            std::array<GLint,4> sourceLocations{-1,-1,-1,-1};
            if(sourceDepth)sourceLocations={UniformLocation(program,uniform_locations::Slot::SourceDepthMask),UniformLocation(program,uniform_locations::Slot::SourceDepthImage),UniformLocation(program,uniform_locations::Slot::SourceDepthScale),UniformLocation(program,uniform_locations::Slot::SourceDepthCompare)};
            const ::rmgxr::source_depth_mask::Scope<SourceDepthMaskApi> sourceMask(&sourceMaskApi,sourceLocations,sourceDepth,sourceScaleX,sourceScaleY,gDP.primDepth.z,GLenum(sourceFunction),gD24Sampling);
            if(nativeCamera&&gPrimitiveRasterDraw&&primitiveRect){static unsigned reports=0;if(reports++<6)LOG(LOG_MINIMAL,"1.13L SOURCE-SPRITE-OCCLUSION active=%u texture=%u function=%u scale=[%.6g %.6g] primitive=%.9g; original target depth sampled only into eyes",unsigned(sourceMask.Active()),sourceDepth,unsigned(sourceFunction),sourceScaleX,sourceScaleY,gDP.primDepth.z);}
            const screen_depth::SurfaceOverlay<SurfaceApi> surfaceOverlay(&surfaceApi,
                nativeCamera,gScreenDepthDraw,gDP.otherMode.depthSource==G_ZS_PRIM);
            const bool surfaceBias=nativeCamera&&(gPrimitiveSurfaceDraw||gCoplanarLayerDraw||overlay::gSharedPhase.orthographicWorld.shadow||overlay::gSharedPhase.orthographicWorld.decal)&&!gEnvironmentDraw&&!rasterGeometry&&!billboard;
            const ::rmgxr::primitive_surface::DepthBias<SurfaceApi> primitiveBias(&surfaceApi,surfaceBias);
            if(surfaceBias&&gPrimitiveSurfaceDraw){static unsigned reports=0;if(reports++<4)LOG(LOG_MINIMAL,"1.13J PRIMITIVE-SURFACE: reconstructed planar ground quad; bounded polygon offset, no depth writes; source state restored.");}
            if(surfaceBias&&gCoplanarLayerDraw){static unsigned notes=0;if(notes++<6)LOG(LOG_MINIMAL,"1.14E SOURCE-DEPTH-LAYER: same-camera overlapping world faces with authored closer Z mapping; bounded eye-only bias; source unchanged");}
            if(nativeCamera&&gScreenDepthDraw&&gDP.otherMode.depthSource==G_ZS_PRIM){
                static unsigned reports=0;if(reports++<4)LOG(LOG_MINIMAL,"1.13H SCREEN-DEPTH-SURFACE: native primitive-depth quad; on-top visibility trial; eye depth writes disabled; desktop unchanged.");
            }
            // If the last pair finished on the right eye, start there. Each
            // eye still receives the exact same batches in original order.
            bool instance=false;
#ifdef OS_WINDOWS
            // A divided viewport depth range can differ between eyes. Use
            // the ordinary passes for it, for diagnostics and for clipped eyes.
            const bool compatible=chain && batch.checkEyesFirst && instanced::indexed &&
                gSP.viewport.vtrans[2]<=gSP.viewport.vscale[2] &&
                UniformLocation(program,uniform_locations::Slot::LayerBase)>=0;
            if (compatible && (instanced::targets.active || (!gMixedRealityMode && !stereo_window::Enabled())))
                instanced::demand.Mesh();
            instance=compatible && instanced::targets.active;
#endif
            const bool reverse = !instance && chain && batch.Reuse(gEyeFramebuffers[gRenderBank][1]);
            bool pairedFirst = false;
            for (std::uint32_t pass = 0; pass < 2; ++pass) {
                const unsigned eye = reverse ? 1u - pass : pass;
                if(!eyeVisible[eye]){inspector::RouteReason(inspector::Reason::EyeFrustumCull);continue;}
                perf::Scope eyeSetupTiming(perf::Bucket::EyeSetup);
                lastTarget = gEyeFramebuffers[gRenderBank][eye];
#ifdef OS_WINDOWS
                if (pass==0 && instance) lastTarget=instanced::targets.fb[2];
#endif
                if (!batch.Select(lastTarget))
                    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, lastTarget);
                const ::rmgxr::viewport_depth::Scope<SurfaceApi> viewportDepth(&surfaceApi,
                    nativeCamera&&stereoGeometry&&!rasterGeometry&&!billboard&&!gEnvironmentDraw&&!gScreenDepthDraw&&!manual_draw::current.active&&gDP.otherMode.depthSource==G_ZS_PIXEL&&(gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate),
                    gSP.viewport.vscale[2],gSP.viewport.vtrans[2],&gSP.matrix.projection[0][0],gNativeClipFromGameView[eye].data());
                if(nativeRasterPair)pairRaster.Eye(kEyeWidth,kEyeHeight);
                else glViewport(0,0,static_cast<GLsizei>(kEyeWidth),static_cast<GLsizei>(kEyeHeight));
                if (nativeCamera) {
                    // NativePair disables once; the source scissor box stays untouched.
                } else if (projectEyeScissor) {
                    glEnable(GL_SCISSOR_TEST);
                    if (gExternalTargets) {
                        const auto projected = raster_mapping::ProjectScissor(viewport,scissor,source,
                            gDirectProjection[eye].data(),kEyeWidth,kEyeHeight);
                        glScissor(projected[0],projected[1],projected[2],projected[3]);
                    } else ApplyEyeScissor(viewport, scissor);
                } else {
                    glDisable(GL_SCISSOR_TEST);
                }

                // Native/pixel-domain world/HUD draws are expanded from the
                // standard 320/640 visible interval into a complete eye. Already
                // full-screen NDC presentation rectangles are left untouched.
                // Paired native programs already hold both matrices. Within
                // this ordinary mesh draw only the eye selector changes.
                // A right-only draw still performs the entire setup.
                if (pass == 1 && pairedFirst) {
                    SetIntegerUniform(program, uniform_locations::Slot::NativeCameraEnabled, 4 + int(eye));
                } else {
                    SetStereoPass(program, eye == 0 ? -1.0f : 1.0f,
                                  stereoGeometry, !fullscreenRect);
                    const bool paired = SetNativeCameraPass(program, eye, nativeCamera, nativeTransforms,
                        stereoGeometry && !rasterGeometry && !billboard, instance && pass==0);
                    SetDirectProjectionPass(program, eye, source, nativeCamera, paired);
                    pairedFirst = pass == 0 && paired && cullEligible && !inspector::CurrentRoute();
                    // All native eye geometry shares HMD window depth.
                    SetIntegerUniform(program,uniform_locations::Slot::ScreenDepth,nativeCamera&&!paired?1:0);
                }
#ifdef OS_WINDOWS
                if (pass==0 && instance && !pairedFirst) {
                    lastTarget=gEyeFramebuffers[gRenderBank][eye];
                    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,lastTarget);
                }
#endif
                inspector::RouteCamera(eye,nativeCamera,nativeTransforms[eye],gDirectSerial,gDP.colorImage.address);
                if(nativeCamera)ProbeScreenDepth(program,eye,nativeTransforms[eye]);
                eyeSetupTiming.Stop();
                if(nativeCamera&&stereoGeometry&&!primitiveRect)ProbeLayerColor(program,eye,false);
#ifdef OS_WINDOWS
                instanced::issuing=instance && pass==0 && pairedFirst;
#endif
                {perf::Scope eyeTiming(perf::Bucket::EyeCallbacks);if(!gRoomLightQuad||!DrawRoomLightMask())observedDraw();}
#ifdef OS_WINDOWS
                if (instanced::issuing) {
                    instanced::issuing=false;
                    break;
                }
#endif
                if(nativeCamera&&stereoGeometry&&!primitiveRect)ProbeLayerColor(program,eye,true);
            }
            } // Restore depth function/write mask before subsequent and source draws.
            if (flipWinding) glFrontFace(previousFrontFace);
        }
        if(nativeCamera&&billboard){static unsigned n=0;if(++n<=3||n%1000==0)LOG(LOG_MINIMAL,"0.15A WORLD-BILLBOARD draw=%u; shared origin and head-facing orientation",n);}
        if (nativeCamera) {
            static std::uint64_t nativeDraws=0;++nativeDraws;
            if(nativeDraws<=3 || nativeDraws%3000==0)
                LOG(LOG_MINIMAL,"0.13A NATIVE-6DOF draw=%llu serial=%llu: recovered game view; same-tick eye pair; desktop original.",
                    static_cast<unsigned long long>(nativeDraws),static_cast<unsigned long long>(gDirectSerial));
        }
        if(nativeCamera&&stereoGeometry&&!rasterGeometry&&!billboard&&!gEnvironmentDraw){
            ObserveCachedProducer(nativeTransforms);
            if(SourceCompletionEnabled()&&gDP.colorImage.width==VI.width)gSourceCompletion.World(gDP.colorImage.address);
        }
        if (gExternalTargets) ++gDirectPairs;
        gFrameHasDraws = true;
        if (stereoGeometry||rasterGeometry)
            gSeenStereoGeometryThisFrame = true;
    }

    // Restore the exact GLideN64 target/state and execute the original draw
    // once, without stereo modification. The desktop is therefore a normal
    // single game image and is no longer an SBS transport for XR.
    perf::Scope restoreTiming(perf::Bucket::StateRestore);
    ResetStereoPass(program);
    if (eyeVisible[0] || eyeVisible[1]) {
        struct RestoreTargetApi{void Bind(GLenum target,GLuint value){glBindFramebuffer(target,value);}}restoreTargetApi;
        GLint actual=0;
        if (chain && lastTarget) actual = readBinding(bindings.draw, GL_DRAW_FRAMEBUFFER_BINDING);
        if (chain && lastTarget && GLuint(actual)==lastTarget) {
            const GLint read = readBinding(bindings.read, GL_READ_FRAMEBUFFER_BINDING);
            if (read!=originalReadFramebuffer)
                glBindFramebuffer(GL_READ_FRAMEBUFFER,GLuint(originalReadFramebuffer));
            batch.Defer(GLuint(originalDrawFramebuffer),lastTarget,
                [](unsigned target){glBindFramebuffer(GL_DRAW_FRAMEBUFFER,target);});
        } else {
            const bool combinedRestore=::rmgxr::framebuffer_restore::Pair(restoreTargetApi,
                static_cast<GLuint>(originalReadFramebuffer),static_cast<GLuint>(originalDrawFramebuffer));
            if(perf::Auto().sample){if(combinedRestore)++perf::Auto().combinedRestores;else ++perf::Auto().separateRestores;}
        }
        if(nativeRasterPair)pairRaster.Restore();
        else{
            glViewport(viewport[0],viewport[1],viewport[2],viewport[3]);
            if (projectEyeScissor) glScissor(scissor[0],scissor[1],scissor[2],scissor[3]);
            if(scissorEnabled)glEnable(GL_SCISSOR_TEST);else glDisable(GL_SCISSOR_TEST);
        }
    }
    restoreTiming.Stop();
    drawOriginal();
}

inline void TraceTelephotoFrame(bool sourceDraws){
    using namespace ::rmgxr::telephoto;
    if(!TraceEnabled())return;
    const auto d=diagnostics;diagnostics={};
    static unsigned emptyRun=0,maxEmpty=0,totalEmpty=0;
    if(!sourceDraws){++totalEmpty;maxEmpty=std::max(maxEmpty,++emptyRun);return;}
    const unsigned preceding=emptyRun;emptyRun=0;
    if(!d.backgrounds&&!d.cameraFit&&!d.cameraNoFit&&!d.nativeFailed&&!d.hudRoutes)return;
    static unsigned notes=0,last=~0U,changes=0;
    const unsigned signature=d.Signature()|(d.nativeFailed?64U:0U)|(d.hudRoutes?128U:0U);const bool changed=signature!=last;
    if(notes++<12||gDirectSerial%60==0||(changed&&changes++<256)){
        const auto value=[](float x){return std::abs(x)>=1e8f?0.f:x;};
        LOG(LOG_MINIMAL,"0.94F TELEPHOTO-DECISION serial=%llu bg=%u ground=%u front=%u unfitted=%u framing-miss=%u camera-fit=%u camera-no-fit=%u scale=[%.3f %.3f] centre=[%.3f %.3f] shift=[%.3f %.3f] plane-z=[%.3f %.3f] reason=%s native-ok=%u native-failed=%u hud-routes=%u native-reason=%s preceding-empty=%u max-empty-run=%u empty-total=%u; numeric only",
            static_cast<unsigned long long>(gDirectSerial),d.backgrounds,d.grounded,d.front,d.unfitted,d.framingMiss,d.cameraFit,d.cameraNoFit,value(d.minScale),value(d.maxScale),value(d.minCentre),value(d.maxCentre),value(d.minShift),value(d.maxShift),value(d.minZ),value(d.maxZ),d.reason,d.nativeOk,d.nativeFailed,d.hudRoutes,d.nativeReason,preceding,maxEmpty,totalEmpty);
    }last=signature;
}

inline void PublishFrame(bool force,const FrameBuffer* presented)
{
    stereo_draw::state.Boundary();
    const bool alreadyDeferred=gDeferSourcePresent;
    gDeferSourcePresent=false;
    gPresentedResidentTitleCard=PresentedResidentTitleCard(presented)||(presented&&PaperLogoMode());
    gPresentedPaperStart=presented&&paper_dialogue::StartScreen(SharedRomKey(),{RDRAM,RDRAMSize+1U});
    // Pause tabs, help text and perspective pages must all use one finished
    // source image, even on VI repeats and split-buffer swaps. A forced source
    // completion is not a desktop swap. Keep the world detector independent.
    gPresentedPaperPause=!force&&paper_dialogue::PauseScreen(SharedRomKey(),{RDRAM,RDRAMSize+1U});
    // With the backdrop shown, keep the unfinished eye pair for at most
    // one more VI so the world paints over its own sky. Never defer a menu,
    // an already displayed target, HUD content, or a second boundary.
    if(!force&&!alreadyDeferred&&!gPresentedResidentTitleCard&&!gPresentedPaperStart&&!gPresentedPaperPause&&
       gMixedRealityMode==1&&gCompleteSourceFrame&&gExternalTargets&&gFrameHasDraws&&gDirectPairs&&
       !gDirectHudDraws&&!overlay::gSharedPhase.world&&gMrRasterMenu.skyStrips&&REG.VI_ORIGIN){
        const auto* displayed=frameBufferList().findBuffer(*REG.VI_ORIGIN&0xffffffU);
        if(displayed&&gMrRasterMenu.PendingSky(displayed->m_startAddress)){
            gDeferSourcePresent=true;
            return;
        }
    }
    // A completed card needs the just-rendered desktop image. A pending
    // world buffer can be completed later, after this presentation.
    if(!force&&!gPresentedResidentTitleCard&&!gPresentedPaperStart&&!gPresentedPaperPause&&SourceCompletionEnabled()){
        const unsigned origin=REG.VI_ORIGIN?(*REG.VI_ORIGIN&0xffffffU):0;
        const auto*displayed=REG.VI_ORIGIN?frameBufferList().findBuffer(origin):nullptr;
        gDeferSourcePresent=gSourceCompletion.Defer(displayed!=nullptr,displayed?displayed->m_startAddress:0);
        if(gDeferSourcePresent){
            static unsigned notes=0;if(notes++<16||gDirectSerial%120==0)LOG(LOG_MINIMAL,"1.15R SOURCE-COMPLETE defer serial=%llu owner=%u displayed=%u holds=%u world=%u",static_cast<unsigned long long>(gDirectSerial),gSourceCompletion.owner,displayed->m_startAddress,gSourceCompletion.holds,unsigned(gSourceCompletion.world));
            return;
        }
    }
    gSourceCompletion.Reset();
    gPreparationClear.Advance();
    gMrMetadataPending=true;
#ifdef OS_WINDOWS
    const auto pairsBeforeFinish=gDirectPairs;
    const bool hadCap=gCylinderCapPainted, hadSky=gRetainedMixedSky.painted;
#endif
    FlushCylindricalCap();
    perf::FrameScope frameTiming("plugin",perf::Bucket::Publish);
    frame_environment::EndFrame environmentBoundary;
    const bool sourceDraws=gCompatibilityDraws!=0||gFrameHasDraws||gMrRasterMenu.Seen();
    if(sourceDraws){
        const bool previousRetained=overlay::gRetainedMenu.active;
        overlay::gSharedPhase.retainedMenu=overlay::FinishRetainedMenu(frameBufferList().findBuffer(gDP.colorImage.address),sourceDraws);
        if(previousRetained!=overlay::gRetainedMenu.active)LOG(LOG_MINIMAL,"1.08K RETAINED-MENU active=%u streak=%u ui=%u cells=%u panel=%u world=%u geometry=%u",unsigned(overlay::gRetainedMenu.active),overlay::gRetainedMenu.streak,overlay::gSharedPhase.retainedMenuUi.draws,unsigned(overlay::gSharedPhase.retainedMenuUi.cells.count()),unsigned(overlay::gSharedPhase.retainedMenuUi.panel),unsigned(overlay::gSharedPhase.world),unsigned(overlay::gSharedPhase.geometry));
        const unsigned displayOrigin=REG.VI_ORIGIN?(*REG.VI_ORIGIN&0xffffffU):0;
        const bool cpuDisplay=REG.VI_ORIGIN&&overlay::CompleteCpuRasterDisplay(frameBufferList().findBuffer(displayOrigin),displayOrigin,VI.real_height);
        overlay::gSharedPhase.cpuRasterMenu=cpuDisplay||overlay::CompleteCpuRasterMenu(frameBufferList().findBuffer(gDP.colorImage.address));
        if(cpuDisplay){static unsigned notes=0;if(notes++<4)LOG(LOG_MINIMAL,"1.14J CPU-DISPLAY complete VI-selected CPU surface; no geometry writer; final source RGB");}
        if(overlay::gSharedPhase.cpuRasterMenu){static unsigned notes=0;if(notes++<4)LOG(LOG_MINIMAL,"1.08E CPU-RASTER-MENU complete initialized source surface plus live UI; no geometry writer; final source RGB");}
        const bool previousTextMenu=overlay::gRasterTextMenu.active;
        const bool textMenu=overlay::gRasterTextMenu.EndFrame(sourceDraws,overlay::ScreenObjectGame(),VI.width,two_d::LogicalHeight(VI.height),overlay::gSharedPhase.rasterTextMenu,overlay::gSharedPhase.world||overlay::gSharedPhase.geometry);
        if(previousTextMenu!=textMenu)LOG(LOG_MINIMAL,"1.13S RASTER-TEXT-MENU active=%u streak=%u glyphs=%u images=%u bars=%u writes=%u clear=%u blocked=%u world=%u; final displayed RGB, no per-draw screen assembly",unsigned(textMenu),overlay::gRasterTextMenu.streak,overlay::gSharedPhase.rasterTextMenu.glyphs,overlay::gSharedPhase.rasterTextMenu.images,overlay::gSharedPhase.rasterTextMenu.bars,overlay::gSharedPhase.rasterTextMenu.rasterWrites,unsigned(overlay::gSharedPhase.rasterTextMenu.initialization),unsigned(overlay::gSharedPhase.rasterTextMenu.blocked),unsigned(overlay::gSharedPhase.world||overlay::gSharedPhase.geometry));
        const bool stagedMenu=overlay::SharedCandidate()&&screen_geometry::RetainedRasterStage(&gSP.matrix.projection[0][0],VI.width,VI.height,gDP.colorImage.width,gDP.depthImageAddress,overlay::gSharedPhase.background||overlay::gSharedPhase.explicitUi,overlay::gSharedPhase.geometry);
        if(overlay::gSharedPhase.rasterIntro.Complete()&&!overlay::gSharedPhase.world&&!overlay::gSharedPhase.geometry){static unsigned notes=0;if(notes++<4)LOG(LOG_MINIMAL,
            "1.14X RASTER-INTRO complete image rows=%u covered=%u; inactive RSP, original final RGB on fixed menu screen",
            overlay::gSharedPhase.rasterIntro.draws,unsigned(overlay::gSharedPhase.rasterIntro.lines.count()));}
        const bool assembledMenu=overlay::gSharedPhase.rasterCanvas.Complete(gDP.colorImage.address,VI.width,two_d::LogicalHeight(VI.height))||overlay::gSharedPhase.rasterCanvas.Continue(gDP.colorImage.address,VI.width,two_d::LogicalHeight(VI.height),gPureRasterMenu&&!previousTextMenu);
        const bool completeBitmapMenu=!overlay::gSharedPhase.world&&!overlay::gSharedPhase.geometry&&overlay::gSharedPhase.retainedMenuUi.draws>=16&&overlay::gSharedPhase.retainedMenuUi.cells.count()==192;
        const bool residentMenu=CompleteResidentRaster();
        if(residentMenu&&!gPureRasterMenu){static unsigned notes=0;if(notes++<8)LOG(LOG_MINIMAL,"1.21X RESIDENT-RASTER verified full source clear followed only by original raster writes; retained source RGB menu, color=%u",gDP.colorImage.address);}
        const bool flat=residentMenu||overlay::gSharedPhase.encodedMenu.Complete(overlay::gSharedPhase.depthWorld)||completeBitmapMenu||assembledMenu||(!overlay::gSharedPhase.nativeImageBackground&&(stagedMenu||textMenu||overlay::gSharedPhase.PresentationMenu(gPureRasterMenu&&!previousTextMenu,gMixedRealityMode==1&&gMrRasterMenu.Complete())));
        if(flat!=gPureRasterMenu)LOG(LOG_MINIMAL,"1.12A PURE-RASTER-MENU active=%u clear=%u explicit=%u geometry=%u world=%u colorCanvas=%llu; partial raster updates retain presentation",unsigned(flat),unsigned(overlay::gSharedPhase.canvasClear),unsigned(overlay::gSharedPhase.explicitUi),unsigned(overlay::gSharedPhase.geometry),unsigned(overlay::gSharedPhase.world),static_cast<unsigned long long>(overlay::gSharedPhase.screenColorCanvasScope));
        gPureRasterMenu=flat;
    }
    if(gMixedRealityMode!=2&&!mixed_reality::Hide(gMixedRealityMode,gMixedRealityHideBackdrop)&&!gPureRasterMenu)CompleteDeferredMixedSky(); // Far-depth-only sky completion, never over menus.
    FinishModelCard();
    CaptureFrameImageBoundary(); // Explicit bounded pixel evidence, off in normal playback.
    gDK64Loop.EndFrame(sourceDraws);
    const bool wasLocked=gSceneCameraLock.Locked();
    gSceneCameraLock.EndFrame([](const camera::Matrix& view){
        if(!paper_tabletop::camera.hybrid)return true;
        auto& room=paper_tabletop::camera.room;
        if(!room.Accept(view))return false;
        ReportRoomLock(view);
        return true;
    },sourceDraws);
    if(gSceneCameraLock.TableMode()==tabletop::Hybrid&&wasLocked!=gSceneCameraLock.Locked())
        LOG(LOG_MINIMAL,"Tabletop Interactive %s serial=%llu",gSceneCameraLock.Locked()?"locked":"reframing",static_cast<unsigned long long>(gDirectSerial));
    if(paper_tabletop::camera.hybrid&&(paper_tabletop::camera.room.world||gPaperSky.measureEntrance||
       paper_tabletop::camera.room.phase==paper_tabletop::RoomCamera::Phase::Arriving))FinishPaperStage();
    if(gPureRasterMenu&&!paper_tabletop::camera.active&&!gSceneCameraLock.TableMode())gSceneCameraLock.Reset();
    gMrRasterMenu={};
    gHudSegment.Reset(); // A final raster segment remains ordinary HUD; never carry it into another source frame.
    gWorldLensHistory.EndFrame(sourceDraws);
    gSourceSurround.EndFrame(sourceDraws);
    FinishSparseFieldFrame(sourceDraws);
#ifdef OS_WINDOWS
    // The RSP task may have resolved before a retained sky, model card
    // or sparse field drew its final pixels. Publish those exact layers.
    if (instanced::targets.active && (gDirectPairs!=pairsBeforeFinish ||
        (!hadCap && gCylinderCapPainted) || (!hadSky && gRetainedMixedSky.painted)))
        stereo_draw::state.resolve=[] { instanced::targets.submit(); };
    stereo_draw::state.Boundary();
#endif
    gProjectiveSkyTracker.EndFrame();
    // UI-only frames still contain a current live backdrop. Do not turn the
    // entire scene into a desktop menu or leave its copied background unpublished.
    camera::gForcedProjection.EndFrame();
    if(gCompatibilityDraws){raster_panorama::stream.Finish(overlay::gSharedPhase.world&&gCompatibilityNative!=0,RDRAMSize);gRasterPreviousWorld=overlay::gSharedPhase.world;}
    EndRetainedMixedFrame(sourceDraws,!gPureRasterMenu);
    TraceTelephotoFrame(sourceDraws);::rmgxr::telephoto::ground.EndFrame(sourceDraws);::rmgxr::telephoto::sceneFocus.EndFrame(sourceDraws);PublishCompatibility();gEnvironmentMeshes.Reset();gCylindricalSky.Reset();ResetCylindricalCapFrame();overlay::gSharedCanvas.EndFrame(overlay::gSharedPhase.world);overlay::FinishScreenObjectFrame();overlay::gSharedPhase.Reset();::rmgxr::frame_base::current.Reset();



    if (!Enabled() || !gTargetsReady || !gFrameHasDraws)
        return;

    if (DirectEnabled()) {
        // Both eyes used live original data or owned points from this game
        // frame. No display-list replay, CPU tick advance, or image copy.
        gFrameHasDraws = false;
        gClearPending = true;
        return;
    }
    // Correctness first: complete every sidecar command before making this
    // bank visible to another consumer. Once stable, this can be optimized to
    // explicit sync objects without changing the API.
    glFinish();

    ++gPublishedSerial;
    gBankSerials[gRenderBank] = gPublishedSerial;
    gPublishedBank = gRenderBank;
    gPublishedValid = true;
    gFrameHasDraws = false;
    gSeenStereoGeometryThisFrame = false;
    gClearPending = true;

    // Move the search start away from the newly published bank. The actual
    // writable bank is selected lazily on the first draw of the next frame.
    gRenderBank = (gPublishedBank + 1U) % kBankCount;
}

inline int GetEyeFrame(std::uint32_t eye, EyeFrame* out)
{
    if (out == nullptr || eye >= 2U || !Enabled() || !EnsureTargets() ||
        !gPublishedValid)
        return 0;

    out->version = kApiVersion;
    out->width = kEyeWidth;
    out->height = kEyeHeight;
    out->framebuffer = gEyeFramebuffers[gPublishedBank][eye];
    out->colorTexture = gEyeColorTextures[gPublishedBank][eye];
    out->depthTexture = gEyeDepthTextures[gPublishedBank][eye];
    out->frameSerial = gPublishedSerial;
    return 1;
}

inline void MarkFrameConsumed(std::uint64_t serial)
{
    if (!Enabled() || !gTargetsReady || serial == 0)
        return;
    gLastConsumedSerial = std::max(gLastConsumedSerial, serial);
}

} // namespace rmgxr::native_stereo_probe
