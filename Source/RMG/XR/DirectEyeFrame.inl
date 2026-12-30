// Included inside OpenXRContext::Impl. All calls stay on the graphics thread.
RMGXRSetDirectEyeBridge directSetBridge = nullptr;
RMGXRGetDirectEyeStats directGetStats = nullptr;
#include "DirectStereoWindow.inl"
using SetSourceCompletion=void(*)(void*,int(*)(void*));
SetSourceCompletion directSetSourceCompletion=nullptr;
int(*directShouldDeferPresent)()=nullptr;
void(*directAbortSourceCompletion)()=nullptr;
ULONGLONG directSourceHoldStart=0;
static int CompleteSourceThunk(void*user){return static_cast<Impl*>(user)->RenderDirectFrame(true)?1:0;}

XrFrameState directState{XR_TYPE_FRAME_STATE};
std::array<XrView, 2> directViews{XrView{XR_TYPE_VIEW}, XrView{XR_TYPE_VIEW}};
std::array<GLuint, 2> directFbo{}, directDepth{};
std::array<GLuint, 2> directFallbackFbo{};
std::array<::rmgxr::eye_target::Cache,2> directEyeTargetCache;
bool directUsesEyeFboCache=false;
std::array<GLuint, 2> directColorImages{};
std::array<unsigned, 2> directOwnership{}; // 0 free, 1 acquired, 2 waited
std::uint64_t directSerial = 0;
DWORD directThread = 0;
std::array<rmgxr::projection::Matrix,2> directPlaneProjection{},directBackgroundProjection{};
bool directBackgroundFrame=false;unsigned directBackgroundCopies=0;float directBackgroundParallax=1;std::array<float,2> directBackgroundAngularScale{1,1};std::array<float,3> directBackgroundRotation{};
bool directBegun = false, directReady = false, directFatal = false;
bool directViewsValid = false, directLastPairValid = false;
::rmgxr::frame_wait::Pipeline directWaitPipeline;
bool directWaitStopping=false;
rmgxr::cadence::Recorder directCadence;
bool directCadenceEnabled=false,directCadenceForced=false;
bool ObserveCadence()const{return directCadenceEnabled&&directCadence.Active();}
bool directIdleEnabled=false;
double directLastSubmitMs=0;
#ifdef RMG_XR_ASYNC_PRESENTER
double directClockWaitMs=0;
#endif
::rmgxr::frame_wait::Mode DirectWaitMode()const{
    return ::rmgxr::frame_wait::ParseMode(std::getenv("RMG_XR_PIPELINED_WAIT"));
}
bool PipelinedWaitRequested()const{return DirectWaitMode()!=::rmgxr::frame_wait::Mode::Synchronous;}
// Retire a prefetched wait on the GL owner before ending/destroying its session.
bool StopDirectWait(){
#ifdef RMG_XR_ASYNC_PRESENTER
 xrPresenter.Stop();
#endif
 directWaitStopping=true;directWaitPipeline.Stop();
 XrFrameState pending{XR_TYPE_FRAME_STATE};XrResult result=XR_SUCCESS;double ms=0;
 if(!directWaitPipeline.Take(pending,result,ms,false))return true;
 // Drain after stopping the worker, but don't issue begin/end to a stopped,
 // failed or loss-pending session during terminal cleanup.
 if(!::rmgxr::frame_wait::CanSubmitRetirement(session,sessionRunning,directFatal,result))return true;
 if(!DirectCheck(result,"0.74A pending wait retirement"))return false;
 XrFrameBeginInfo begin{XR_TYPE_FRAME_BEGIN_INFO};
 if(!DirectCheck(xrBeginFrame(session,&begin),"0.74A retire begin"))return false;
 XrFrameEndInfo end{XR_TYPE_FRAME_END_INFO};end.displayTime=pending.predictedDisplayTime;end.environmentBlendMode=blendMode;
 return DirectCheck(xrEndFrame(session,&end),"0.74A retire empty end");
}

std::array<XrView,2> directLastViews{XrView{XR_TYPE_VIEW},XrView{XR_TYPE_VIEW}};
std::uint64_t directLastSerial = 0, directFreshFrames = 0, directHeldFrames = 0, directEmptyFrames = 0, directAuxOnlyFrames = 0;

XrPosef nativeAnchor{};
bool nativeAnchorValid = false;
std::array<rmgxr::projection::Matrix,2> directNativeProjection{};
bool directNativeFrame=false;
bool directPaperMarioSupported=false;
unsigned directPaperMarioTabletop=0;
::XR::quest::PaperBattleLayout paperBattle;
::XR::quest::ResizeSizes directSizing;
using PaperBattleQuery=int(*)();
PaperBattleQuery directPaperBattleQuery=nullptr;
using PaperSkySetter=void(*)(const float*);
PaperSkySetter directPaperSkySetter=nullptr;
::XR::quest::ResizeSizes paperSkyBase{};
std::array<float,3> paperSkyRotation{};
bool paperSkyCalibrated=false;
// The Paper Mario sky and speech follow the stage already. Preserve their
// local adjustments as the ordinary room-space panels move with the group.
struct SpeechRatio {
    float width=0,distance=0,ratio=0;
    float Get(const ::XR::quest::ResizeSizes& s) const {
        if(ratio>0&&s.hud==width&&s.hudDistance==distance)return ratio;
        return s.hudDistance>0?s.hud/s.hudDistance:0.f;
    }
};
std::array<SpeechRatio,2> speechRatios{};
struct EditCalibration {
    bool calibrated=false;
    ::XR::quest::ResizeSizes base{};
    std::array<float,3> rotation{};
    SpeechRatio speech{};
} entryCalibration;

void RememberCalibration(bool battle){
    entryCalibration={paperSkyCalibrated,paperSkyBase,paperSkyRotation,speechRatios[battle]};
}
void RestoreCalibration(bool battle){
    speechRatios[battle]=entryCalibration.speech;
    if(battle)return;
    paperSkyCalibrated=entryCalibration.calibrated;
    paperSkyBase=entryCalibration.base;
    paperSkyRotation=entryCalibration.rotation;
}
void LinkPaperLayers(const ::XR::quest::ResizeSizes& a,const ::XR::quest::ResizeSizes& b,bool battle){
    auto& speech=speechRatios[battle];
    speech={b.hud,b.hudDistance,speech.Get(a)};
    if(battle||!paperSkyCalibrated)return;
    const auto& from=a.backgroundControls;
    const auto& to=b.backgroundControls;
    auto& base=paperSkyBase.backgroundControls;
    const float factor=b.world/a.world;
    // Update the neutral values, keeping (panel - neutral) / worldScale
    // and panelSize / neutralSize invariant, including while hidden.
    base.x=to.x-(from.x-base.x)*factor;
    base.y=to.y-(from.y-base.y)*factor;
    base.distance=to.distance-(from.distance-base.distance)*factor;
    paperSkyBase.background=b.background*(paperSkyBase.background/a.background);
    paperSkyBase.height=b.height*(paperSkyBase.height/a.height);
    paperSkyRotation[0]+=to.yaw-from.yaw;
    paperSkyRotation[1]+=to.pitch-from.pitch;
    paperSkyRotation[2]+=to.roll-from.roll;
}
void UpdatePaperSky() {
    if (!directPaperSkySetter) return;
    // Old room-space panel coordinates do not describe a position on the
    // stage. Keep them as the neutral setting for live adjustments.
    if (directPaperMarioTabletop!=rmgxr::paper_tabletop::Hybrid || directBattleScene ||
        directStereoWindow || !directBackgroundFrame || directOptions.backgroundPlacement!=1 ||
        directMrMode!=1 || directMrHide) {
        directPaperSkySetter(nullptr);
        return;
    }
    if (!paperSkyCalibrated) {
        paperSkyBase=directSizing;
        paperSkyRotation=directBackgroundRotation;
        paperSkyCalibrated=true;
    }
    const auto& bg=directSizing.backgroundControls;
    const auto& base=paperSkyBase.backgroundControls;
    XrPosef delta{};
    delta.orientation=rmgxr::projection::WorldRotation(directBackgroundRotation[0]-paperSkyRotation[0],
        directBackgroundRotation[1]-paperSkyRotation[1],directBackgroundRotation[2]-paperSkyRotation[2]);
    const float units=NativeUnitsPerMeter()/directInputWorldScale;
    delta.position={units*(bg.x-base.x),units*(bg.y-base.y),units*(base.distance-bg.distance)};
    auto adjustment=rmgxr::projection::PoseMatrix(delta);
    for (int r=0;r<3;++r) {
        adjustment[r]*=directSizing.background/paperSkyBase.background;
        adjustment[4+r]*=directSizing.height/paperSkyBase.height;
    }
    directPaperSkySetter(adjustment.data());
}
// Sample once, before input. Switching camera or presentation is not a scene change.
bool directBattleScene=false;
::XR::quest::QuickSettings directOptions{};
::XR::quest::QuickSettings SceneOptions()const{
    return directBattleScene && paperBattle.hasOptions ? paperBattle.options : ::XR::quest::LiveQuickSettings();
}
rmgxr::projection::WorldPlacement DirectWorldPlacement()const{
    const auto& s=directSizing;
    return rmgxr::projection::ClampWorld({s.world,s.worldX,s.worldY,s.worldDepth,s.yaw,s.pitch,s.roll});
}
std::array<float,3> directHeadPositionGame{};
bool NativeCameraRequested() const {
    const char* p=std::getenv("RMG_XR_NATIVE_CAMERA");return p && p[0]=='1';
}
float NativeUnitsPerMeter() const {
    const char* p=std::getenv("RMG_XR_UNITS_PER_METER");
    char* end=nullptr;const float value=p ? std::strtof(p,&end) : 100.f;
    return (!p || (end!=p && *end=='\0')) && std::isfinite(value) && value>=1 && value<=10000 ? value : 100.f;
}

#include "DirectHudFrame.inl"
#include "DirectPresentation.inl"
#include "DirectRecenter.inl"

bool DirectRequested() const {
    const char* p = std::getenv("RMG_XR_DIRECT_EYES");
    return standaloneSbs || (IsNativeStereoProjection() && p && p[0] == '1');
}

static int BeginDirectThunk(void* user, RMGXRDirectEyeFrame* frame) {
    return static_cast<Impl*>(user)->BeginDirectFrame(frame) ? 1 : 0;
}

// Cache attachments only. The caller still acquires the image or the
// producer slot on every fresh frame, and clears its pixels as usual.
template<class Attach>
GLuint SelectDirectTarget(::rmgxr::eye_target::Cache& cache,GLuint& fallback,unsigned index,
                          const ::rmgxr::eye_target::ImageKey& key,Attach attach){
    auto destroy=[&](GLuint fbo){gl->glDeleteFramebuffers(1,&fbo);};
    const auto cached=cache.Get(index,key,[&](const auto&){
        GLuint fbo=0;gl->glGenFramebuffers(1,&fbo);
        if(fbo && attach(fbo))return fbo;
        if(fbo)destroy(fbo);
        return GLuint(0);
    },destroy);
    if(cached)return cached;
    if(!fallback)gl->glGenFramebuffers(1,&fallback);
    return fallback && attach(fallback) ? fallback : 0;
}

bool InstallDirectBridge() {
    directCadence.Reset();
    directCadenceEnabled=NativeCameraRequested()&&!standaloneSbs;
    const char* cacheEye=std::getenv("RMG_XR_CACHE_EYE_FBOS");
    directUsesEyeFboCache=!standaloneSbs&&cacheEye&&cacheEye[0]=='1'&&cacheEye[1]=='\0';
#ifdef RMG_XR_ASYNC_PRESENTER
    if(xrPresenter.Enabled()){
        directCadenceEnabled=false;
        // The producer owns a fixed set of immutable mailbox textures.
        // Each slot can keep its FBO until this session is torn down.
        static_assert(::rmgxr::async_xr::Presenter::Mailbox::Count<=::rmgxr::eye_target::Cache::Capacity);
        directUsesEyeFboCache=!cacheEye || cacheEye[0]!='0';
    }
#endif
    if(directUsesEyeFboCache)LogInfo("XRM64 eye target cache: per-image FBO reuse, conservative fallback");
    const char*idle=std::getenv("RMG_XR_COALESCE_IDLE");
    directIdleEnabled=directCadenceEnabled&&(!idle||idle[0]!='0');
    directLastSubmitMs=0;
    auto module = GetModuleHandleW(L"mupen64plus-video-GLideN64.dll");
    if (!module) return false;
    directSetBridge = reinterpret_cast<RMGXRSetDirectEyeBridge>(
        GetProcAddress(module, "RMGXR_NativeStereo_SetDirectEyeBridge"));
    directGetStats = reinterpret_cast<RMGXRGetDirectEyeStats>(
        GetProcAddress(module, "RMGXR_NativeStereo_GetDirectEyeStats"));
    directResetLockedInput=reinterpret_cast<ResetLockedInput>(GetProcAddress(module,"RMGXR_NativeStereo_ResetLockedInput"));
    directLockedInputFrameQuery=reinterpret_cast<LockedInputFrameQuery>(GetProcAddress(module,"RMGXR_NativeStereo_GetLockedInputFrame"));
    directLockedInputQuery=reinterpret_cast<LockedInputQuery>(GetProcAddress(module,"RMGXR_NativeStereo_GetLockedInputYaw"));
    directMenuQuery=reinterpret_cast<DirectMenuQuery>(GetProcAddress(module,"RMGXR_NativeStereo_GetMenuPresentation"));
    directPaperDialogueQuery=reinterpret_cast<PaperDialogueQuery>(GetProcAddress(module,"RMGXR_NativeStereo_GetPaperSpeechAnchor"));
    directPaperSkySetter=reinterpret_cast<PaperSkySetter>(GetProcAddress(module,"RMGXR_NativeStereo_SetPaperSkyAdjustment"));
    directPaperBattleQuery=reinterpret_cast<PaperBattleQuery>(GetProcAddress(module,"RMGXR_NativeStereo_IsPaperBattle"));
    directDesktopGameRectQuery=reinterpret_cast<DirectDesktopGameRectQuery>(
        GetProcAddress(module,"RMGXR_NativeStereo_GetDesktopGameRect"));
    directSurroundQuery=reinterpret_cast<DirectSurroundQuery>(GetProcAddress(module,"RMGXR_NativeStereo_GetSourceSurround"));
    directSetWindowPresentation=reinterpret_cast<SetWindowPresentation>(GetProcAddress(module,"RMGXR_NativeStereo_SetWindowPresentation"));
    SyncStereoWindowPresentation();
    directThread = GetCurrentThreadId();
    if (!directSetBridge || !directGetStats ||
        !directSetBridge(RMGXR_DIRECT_EYE_ABI, this, BeginDirectThunk)) {
        LogError("0.12A direct-eye ABI unavailable; rebuild both RMG and GLideN64.");
        return false;
    }
    const char*completion=std::getenv("RMG_XR_SOURCE_FRAME_COMPLETE");
    if(completion&&completion[0]=='1'&&completion[1]=='\0'&&NativeCameraRequested()&&!standaloneSbs){
        directSetSourceCompletion=reinterpret_cast<SetSourceCompletion>(GetProcAddress(module,"RMGXR_NativeStereo_SetSourceCompletionBridge"));
        directShouldDeferPresent=reinterpret_cast<int(*)()>(GetProcAddress(module,"RMGXR_NativeStereo_ShouldDeferPresent"));
        directAbortSourceCompletion=reinterpret_cast<void(*)()>(GetProcAddress(module,"RMGXR_NativeStereo_AbortSourceCompletion"));
        if(directSetSourceCompletion&&directShouldDeferPresent&&directAbortSourceCompletion){directSetSourceCompletion(this,CompleteSourceThunk);LogInfo("1.15Q source-completion trial ON; bounded hold, original render pose retained");}
        else {directSetSourceCompletion=nullptr;directShouldDeferPresent=nullptr;directAbortSourceCompletion=nullptr;LogError("1.15Q source-completion bridge unavailable; baseline presentation retained");}
    }
#ifdef RMG_XR_ASYNC_PRESENTER
    if(xrPresenter.Enabled())LogInfo("0.74A frame-wait=ASYNC (independent OpenXR presentation thread)");
    else
#endif
    LogInfo(std::string("0.74A frame-wait=")+(PipelinedWaitRequested()?"PIPELINED (worker prefetch, owner begin/end)":"SYNCHRONOUS (baseline)"));
    LogInfo(std::string("1.22E idle-submit coalescing=")+(directIdleEnabled?"ON; image-free VI only; at most one refresh interval/20ms":"OFF"));
    LogInfo("XRM64 0.13A direct bridge installed; native camera="+std::string(NativeCameraRequested()?"ON":"OFF")+"; same-tick eyes; internal copy isolation retained");
    return true;
}

bool DirectCheck(XrResult result, const char* label) {
    if (!Check(result, label)) { directFatal = true; return false; }
    return true;
}

#include "DirectControlsReset.inl"
using LockedInputFrameQuery=int(*)(float*,float*);LockedInputFrameQuery directLockedInputFrameQuery=nullptr;
bool directMario64=false,directWorldRotated=false;
XrPosef directInputWorldAnchor{};float directInputWorldScale=1;
using LockedInputQuery=int(*)(float*);LockedInputQuery directLockedInputQuery=nullptr;
unsigned directCameraLock=0;unsigned directMrMode=0;bool directMrHide=true,directMrBackdrop=false;
std::uint32_t directMrKeyRgb=rmgxr::mixed_reality::DefaultKeyRgb;
#include "DirectMixedReality.inl"

bool BeginDirectFrame(RMGXRDirectEyeFrame* out) {
    if(standaloneSbs)return BeginStandalone(out);
    if ((out && (out->size != sizeof(*out) || out->version != RMGXR_DIRECT_EYE_ABI)) ||
        !initialized || directFatal) return false;
    if (GetCurrentThreadId() != directThread || QOpenGLContext::currentContext() != glContext) {
        LogError("0.12A direct bridge called outside the owning GL thread/context.");
        directFatal = true;
        return false;
    }
    if (!directBegun) {
        directBattleScene=directPaperMarioSupported && directPaperBattleQuery && directPaperBattleQuery()!=0;
        if (!PollEvents()) { directFatal = true; return false; }
        directOptions=SceneOptions();
        SyncStereoWindowPresentation(directOptions.window,directOptions.depth);
        if (!sessionRunning) return false;
#ifdef RMG_XR_ASYNC_PRESENTER
        if(xrPresenter.Enabled()){
            if(!xrPresenter.Prediction(directState)){
                LogError("XR presentation stopped, code="+std::to_string(xrPresenter.Failure()));
                directFatal=true;return false;
            }
        }else
#endif
        {
        XrFrameWaitInfo wait{XR_TYPE_FRAME_WAIT_INFO};
        directState = {XR_TYPE_FRAME_STATE};
        if(ObserveCadence())directCadence.Begin(rmgxr::cadence::Recorder::Now());
#ifdef RMG_XR_ASYNC_PRESENTER
        const double waitStart=rmgxr::cadence::Recorder::Now();
#endif
        if(PipelinedWaitRequested()){
            if(directWaitStopping||!directWaitPipeline.Request(session,xrWaitFrame)){directFatal=true;return false;}
            XrResult result=XR_ERROR_RUNTIME_FAILURE;double workerMs=0;bool taken=false,readyBeforeBlock=false;
            {rmgxr::perf::Scope blocked(rmgxr::perf::Bucket::WaitFrame);taken=directWaitPipeline.Take(directState,result,workerMs,true,&readyBeforeBlock);}
            if(!taken||!DirectCheck(result,"0.74A prefetched xrWaitFrame")){directFatal=true;return false;}
            if(ObserveCadence())directCadence.Prefetched(readyBeforeBlock,workerMs);
            if(rmgxr::perf::Active()){auto&stats=rmgxr::perf::Local();const auto i=unsigned(rmgxr::perf::Bucket::WaitWorker);stats.ms[i]+=workerMs;++stats.calls[i];}
        }else{
        if (!DirectCheck(rmgxr::perf::Measure(rmgxr::perf::Bucket::WaitFrame,[&]{return xrWaitFrame(session, &wait, &directState);}), "0.12A xrWaitFrame")) return false;
        }
        if(ObserveCadence())directCadence.Waited(rmgxr::cadence::Recorder::Now());
#ifdef RMG_XR_ASYNC_PRESENTER
        directClockWaitMs=rmgxr::cadence::Recorder::Now()-waitStart;
#endif
        XrFrameBeginInfo begin{XR_TYPE_FRAME_BEGIN_INFO};
        if (!DirectCheck(xrBeginFrame(session, &begin), "0.12A xrBeginFrame")) return false;
        }
        UpdateControlsFocus(sessionRunning&&sessionState==XR_SESSION_STATE_FOCUSED&&directState.shouldRender);ApplyControlsReset();
        const int cameraMode=directOptions.camera;
        directPaperMarioTabletop=rmgxr::paper_tabletop::Enabled(cameraMode,directPaperMarioSupported)?unsigned(cameraMode):0u;
        const bool wasBattle=paperBattle.active;
        UpdateQuestSizing(directState.predictedDisplayTime,directBattleScene);
        if(wasBattle!=paperBattle.active){
            directLastPairValid=directHudLastValid=directDialogueValid=false;
            directDesktopMirror.Invalidate();
        }
        const unsigned nextMr=unsigned(std::clamp(directOptions.mr,0,2));
        const auto nextKey=g_liveMrKeyRgb.load();
        if(nextMr!=directMrMode||(nextMr&&nextKey!=directMrKeyRgb)){
            directLastPairValid=false;
            directHudLastValid=false;
            directDesktopMirror.Invalidate();
            LogInfo("MR-VD mode="+std::to_string(nextMr)+" key RGB="+std::to_string((nextKey>>16)&255)+
                ","+std::to_string((nextKey>>8)&255)+","+std::to_string(nextKey&255));
        }
        directMrKeyRgb=nextKey;
        directCameraLock=unsigned(rmgxr::paper_tabletop::CameraLock(cameraMode));
        directMrMode=nextMr;directMrHide=directOptions.Hidden();directMrBackdrop=directTitleBackdrop=false;
        directBegun = true;
        directReady = false;
        directViewsValid = false;
        ++directSerial;
        if (!directState.shouldRender) return false;
        XrViewLocateInfo locate{XR_TYPE_VIEW_LOCATE_INFO};
        locate.viewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
        locate.displayTime = directState.predictedDisplayTime;
        locate.space = NativeCameraRequested() ? localSpace : viewSpace;
        XrViewState views{XR_TYPE_VIEW_STATE};
        uint32_t count = 0;
#ifdef RMG_XR_ASYNC_PRESENTER
        // The worker is already consuming its current snapshot. Aim the
        // render pose at the next presentation, without changing end times.
        const auto period=directState.predictedDisplayPeriod;
        if(xrPresenter.Enabled() && period>0 && locate.displayTime<INT64_MAX-period)
            locate.displayTime+=period;
#endif
        auto located=xrLocateViews(session,&locate,&views,2,&count,directViews.data());
#ifdef RMG_XR_ASYNC_PRESENTER
        if(located==XR_ERROR_TIME_INVALID && locate.displayTime!=directState.predictedDisplayTime){
            locate.displayTime=directState.predictedDisplayTime;
            located=xrLocateViews(session,&locate,&views,2,&count,directViews.data());
        }
#endif
        if (!DirectCheck(located,"0.12A xrLocateViews")) return false;
        const auto required = XR_VIEW_STATE_ORIENTATION_VALID_BIT | XR_VIEW_STATE_POSITION_VALID_BIT;
        if (count != 2 || (views.viewStateFlags & required) != required) return false;

        // Keep the plane comfortably bounded while validating binocular fusion.
        const float planeWidth = 2.0f, planeDistance = 2.5f;
        if (!rmgxr::projection::Build(directViews, planeWidth, planeDistance, directPlaneProjection)) {
            LogError("0.12A.1 invalid eye FOV/pose; submitting an empty frame.");
            return false;
        }
        rmgxr::perf::Scope cameraTiming(rmgxr::perf::Bucket::Camera);
        directNativeFrame=NativeCameraRequested();directHeadPositionGame.fill(0);
        if (!directNativeFrame && (directSerial <= 3 || directSerial % 300 == 0))
            LogInfo("0.12A.5 fusion-alignment space=VIEW runtime-fov=on common-plane=2.0x1.5m distance=2.5m camera6dof=off");
        if (directNativeFrame) {
            const float unitsPerMeter=NativeUnitsPerMeter();
            ApplyDirectRecenter();
            if (!nativeAnchorValid) nativeAnchorValid=rmgxr::projection::HeadPose(directViews,nativeAnchor);
            const auto placement=DirectWorldPlacement();
            directWorldRotated=std::abs(placement.yaw)>.001f||std::abs(placement.pitch)>.001f||std::abs(placement.roll)>.001f;
            const auto worldAnchor=rmgxr::projection::PlaceWorld(nativeAnchor,placement);directInputWorldAnchor=worldAnchor;directInputWorldScale=placement.scale;
            if (!nativeAnchorValid || !rmgxr::projection::BuildNative(directViews,worldAnchor,
                     unitsPerMeter,directNativeProjection,placement.scale)) return false;
            const bool stereoWindow=directStereoWindow;
            if(stereoWindow){if(!rmgxr::projection::BuildStereoWindow(directViews,nativeAnchor,placement,directPlaneProjection))return false;}
            else if(!rmgxr::projection::BuildAnchoredPlane(directViews,worldAnchor,planeWidth*placement.scale,planeDistance*placement.scale,directPlaneProjection))return false;
            if (directSerial<=3 || directSerial%300==0)
                LogInfo("0.13A native-camera LOCAL space; game-units/m="+std::to_string(unitsPerMeter)+
                        "; rotation+translation+runtime-IPD active; anchor fixed until XR restart");
            XrPosef head{};
            if(rmgxr::projection::HeadPose(directViews,head)){
                const auto relative=rmgxr::projection::Multiply(rmgxr::projection::InversePose(worldAnchor),rmgxr::projection::PoseMatrix(head));
                for(int i=0;i<3;++i)directHeadPositionGame[i]=relative[12+i]*unitsPerMeter/placement.scale;
            }
        }
        // Snapshot once per source frame: both eyes and all pieces share it.
        // Independent of world scale/offset; follows the same recenter anchor.
        const auto& bg=directSizing.backgroundControls;
        directBackgroundFrame=directNativeFrame&&bg.enabled&&nativeAnchorValid;
        directBackgroundCopies=unsigned(std::clamp(directOptions.copies,0,16));
        directBackgroundParallax=directOptions.parallax;
        directBackgroundAngularScale=::rmgxr::angular_background::Scale(directSizing.background,directSizing.height,bg.distance);
        XrPosef backgroundAnchor=nativeAnchor;
        if(directBackgroundFrame&&directOptions.backgroundPlacement==0)
            directBackgroundFrame=rmgxr::projection::HeadPose(directViews,backgroundAnchor);
        if(directBackgroundFrame)directBackgroundFrame=rmgxr::projection::BuildScreenPlane(directViews,backgroundAnchor,
            directSizing.background,directSizing.height,bg.distance,
            bg.x,bg.y,directBackgroundProjection,
            rmgxr::projection::WorldRotation(directBackgroundRotation[0],directBackgroundRotation[1],directBackgroundRotation[2]));
        UpdatePaperSky();
        directViewsValid = true;
    }
    // A display-only cycle must NOT acquire/release an unwritten image: doing
    // so replaces the most recently released complete pair with empty textures.
    if (!out) return true;
    if (!directViewsValid) return false;
    out->mixedRealityKeyRgb=directMrKeyRgb;
    // Pass the selected policy through both metadata and draw requests.
    // The camera math still uses fixed-pose correction for both Tabletop modes.
    out->gameCameraLock=directNativeFrame&&!directStereoWindow&&directMrMode!=2
        ?unsigned(directOptions.camera):directCameraLock;
    if(out->requestStateOnly){out->serial=directSerial;out->mixedRealityMode=directMrMode;out->mixedRealityHideBackdrop=directMrHide?(directMrMode==1?1u:2u):0u;return true;}
    if (out->requestHud && !BeginDirectHud()) return false;
    if (!directReady && !out->requestHud) {
        GLint savedFbo = 0, savedRb = 0;
        bool restoreDraw=false;
        auto touchDraw=[&](GLuint fbo){
            if(!restoreDraw){
                gl->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&savedFbo);
                restoreDraw=true;
            }
            gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo);
        };
        bool restoreRb=false;
        if (!directDepth[0]) {
            gl->glGetIntegerv(GL_RENDERBUFFER_BINDING,&savedRb);
            restoreRb=true;
            if(!directUsesEyeFboCache)gl->glGenFramebuffers(2, directFbo.data());
            gl->glGenRenderbuffers(2, directDepth.data());
            for (unsigned eye = 0; eye < 2; ++eye) {
                gl->glBindRenderbuffer(GL_RENDERBUFFER, directDepth[eye]);
                gl->glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8,
                                         swapchainWidth, swapchainHeight);
            }
        }
        bool complete = directDepth[0] && directDepth[1] &&
            (directUsesEyeFboCache || (directFbo[0] && directFbo[1]));

        auto attachAndCheck=[&](GLuint fbo,GLuint color,GLuint depth){
            if(!fbo)return false;
            touchDraw(fbo);
            gl->glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,color,0);
            gl->glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,depth);
            const GLenum attachment=GL_COLOR_ATTACHMENT0;
            gl->glDrawBuffers(1,&attachment);
            return gl->glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
        };
        auto selectEye=[&](unsigned eye,unsigned index,GLuint color){
            directColorImages[eye]=color;
            const auto depth=directDepth[eye];
            if(!color)return false;
            if(!directUsesEyeFboCache)return attachAndCheck(directFbo[eye],color,depth);
            const ::rmgxr::eye_target::ImageKey key{color,depth,swapchainWidth,swapchainHeight};
            directFbo[eye]=SelectDirectTarget(directEyeTargetCache[eye],directFallbackFbo[eye],
                index,key,[&](GLuint fbo){return attachAndCheck(fbo,color,depth);});
            return directFbo[eye]!=0;
        };
        for (unsigned eye = 0; complete && eye < 2; ++eye) {
#ifdef RMG_XR_ASYNC_PRESENTER
            if(xrPresenter.Enabled()){
                unsigned slot=0;
                const auto color=xrPresenter.Target(gl,::rmgxr::async_xr::Presenter::World,eye,&slot);
                complete=selectEye(eye,slot,color);
                directOwnership[eye]=complete?2:0;
                continue;
            }
#endif
            uint32_t index = 0;
            XrSwapchainImageAcquireInfo acquire{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
            const double imageStart=ObserveCadence()?rmgxr::cadence::Recorder::Now():0;
            if (!DirectCheck(xrAcquireSwapchainImage(swapchains[eye], &acquire, &index),
                             "0.12A xrAcquireSwapchainImage")) { complete = false; break; }
            directOwnership[eye] = 1;
            XrSwapchainImageWaitInfo imageWait{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
            imageWait.timeout = XR_INFINITE_DURATION;
            XrResult result;
            do { result = rmgxr::perf::Measure(rmgxr::perf::Bucket::WaitImage,[&]{return xrWaitSwapchainImage(swapchains[eye], &imageWait);}); }
            while (result == XR_TIMEOUT_EXPIRED);
            if (!DirectCheck(result, "0.12A xrWaitSwapchainImage")) { complete = false; break; }
            if(ObserveCadence())directCadence.Images(rmgxr::cadence::Recorder::Now()-imageStart);
            directOwnership[eye] = 2;
            if (index >= swapchainImages[eye].size()) { complete = false; break; }
            complete=selectEye(eye,index,swapchainImages[eye][index].image);
        }
        if(restoreRb)gl->glBindRenderbuffer(GL_RENDERBUFFER,savedRb);
        if(restoreDraw)gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,savedFbo);
        if (!complete) {
            LogError("0.12A direct target acquisition/FBO failed; submitting no layer and shutting down.");
            directFatal = true;
            return false;
        }
        directReady = true;
    }
    if (!directReady && !out->requestHud) return false;
    out->framebuffer[0] = directFbo[0]; out->framebuffer[1] = directFbo[1];
    out->width = swapchainWidth; out->height = swapchainHeight;
    out->serial = directSerial;
    for (unsigned eye=0;eye<2;++eye)
        std::copy(directPlaneProjection[eye].begin(),directPlaneProjection[eye].end(),out->clipFromPlane[eye]);
    out->mixedRealityMode=directMrMode;out->mixedRealityHideBackdrop=directMrHide?(directMrMode==1?1u:2u):0u;
    out->backgroundCopies=directBackgroundCopies;out->backgroundParallax=directBackgroundParallax;
    out->backgroundAngularScaleX=directBackgroundAngularScale[0];out->backgroundAngularScaleY=directBackgroundAngularScale[1];
    out->backgroundScreen=directBackgroundFrame?1:0;
    if(directBackgroundFrame)for(unsigned e=0;e<2;++e)std::copy(directBackgroundProjection[e].begin(),directBackgroundProjection[e].end(),out->clipFromBackground[e]);
    out->manualPlaneDistance=2.5f;out->manualPlaneWidth=2.f;out->manualGameUnitsPerMetre=NativeUnitsPerMeter();
        if(directNativeFrame){const auto placement=DirectWorldPlacement();out->manualPlaneDistance*=placement.scale;out->manualPlaneWidth*=placement.scale;out->manualGameUnitsPerMetre/=placement.scale;}
        out->nativeCamera = directNativeFrame ? 1U : 0U;
    if (out->nativeCamera) for(unsigned eye=0;eye<2;++eye)
        std::copy(directNativeProjection[eye].begin(),directNativeProjection[eye].end(),out->clipFromGameView[eye]);
    out->hudFramebuffer=out->requestHud?directHudFbo:0;
    out->hudWidth=hudSwapchainWidth;out->hudHeight=hudSwapchainHeight;
    std::copy(directHeadPositionGame.begin(),directHeadPositionGame.end(),out->headPositionGame);
    return true;
}

bool EndDirectFrame(bool allowLayer) {
    if(standaloneSbs){directBegun=false;return true;}
    if (!directBegun) return !directFatal;
    std::uint64_t serial = 0, pairs = 0, hudDraws=0;
    const bool stats=directGetStats&&directGetStats(&serial,&pairs,&hudDraws)&&serial==directSerial;
    const bool backdrop=directMrBackdrop||directTitleBackdrop;
    bool fresh = allowLayer && directReady && !directFatal && ((!directMenuActive&&stats&&pairs>0)||backdrop);
    const bool acquiredAny = directOwnership[0] != 0 || directOwnership[1] != 0;

    // Current rendering has completed (including a deferred source epoch).
    // Only the wait advances onto the worker. Current release/end remain
    // ordered on the GL owner; no next-frame resources or poses are borrowed.
    const bool queuedBeforeEnd=::rmgxr::frame_wait::ShouldPrefetchBeforeEnd(
        DirectWaitMode(),directBegun,allowLayer,fresh,directState.shouldRender,
        sessionState==XR_SESSION_STATE_FOCUSED,sessionRunning,directWaitStopping)&&
#ifdef RMG_XR_ASYNC_PRESENTER
        !xrPresenter.Enabled()&&
#endif
        directWaitPipeline.Request(session,xrWaitFrame);
    if(queuedBeforeEnd&&ObserveCadence())directCadence.EarlyWaitQueued();
    if(fresh&&directMrMode==1&&!backdrop)FilterDirectKeyEdges();
    if (fresh) RunDirectDiagnostics(pairs);
    // Flush only commands for a newly acquired pair. Repeated submission never
    // samples or writes a texture after it has been released to the runtime.
    const bool hudFresh=allowLayer&&directHudReady&&!directFatal&&(directMenuCopied||directSurroundFresh||(stats&&hudDraws>0));
    if(hudFresh){
        directHudLastMenu=directMenuCopied;
        const bool tabletop=directNativeFrame&&!directStereoWindow&&directMrMode!=2&&
            rmgxr::tabletop::IsTabletop(directOptions.camera);
        directHudLastStartup=directMenuCopied&&
            ((directPresentationMode==RMGXR_MENU_PRESENTATION_OPAQUE_CARD&&(tabletop||directPaperMarioSupported))||
             (directPresentationMode==RMGXR_MENU_PRESENTATION_START_SCREEN&&directPaperMarioSupported));
    }
    // The yaw-follow camera has a moving view of the speaker. Ask for that
    // frame's anchor without switching the game to the fixed tabletop camera.
    const bool yawDialogue=directPaperMarioSupported&&directCameraLock==rmgxr::camera_lock::FollowYaw&&
        directOptions.hudPlacement==1;
    if((directPaperMarioTabletop||yawDialogue)&&directPaperDialogueQuery&&directNativeFrame&&
       !directStereoWindow&&!directMenuActive){
        std::array<float,3> speechView{};
        std::array<float,2> speechTail{};
        const bool anchored=directPaperDialogueQuery(directSerial,speechView.data(),speechTail.data());
        if(hudFresh){
            const float ratio=speechRatios[directBattleScene].Get(directSizing);
            directDialogueValid=directViewsValid&&!directSurroundFresh&&anchored&&ratio>0;
            if(directDialogueValid){
                directDialogueWorld=directInputWorldAnchor;
                directDialogueScale=directInputWorldScale/NativeUnitsPerMeter();
                directDialogueSpeaker=speechView;
                directDialogueTail=speechTail;
                directDialogueWidthToDistance=ratio;
            }
        }else if(fresh||directHudOwnership)directDialogueValid=false;
    }else directDialogueValid=false;
    if(allowLayer&&directState.shouldRender)CaptureDirectDesktop(fresh,hudFresh);
#ifdef RMG_XR_ASYNC_PRESENTER
    if (!xrPresenter.Enabled()) // Publish flushes after inserting the fences.
#endif
        if (acquiredAny || directHudOwnership) gl->glFlush();
    for (unsigned eye = 0; eye < 2; ++eye) {
        if (directOwnership[eye] == 2) {
#ifdef RMG_XR_ASYNC_PRESENTER
            if(xrPresenter.Enabled()){directOwnership[eye]=0;continue;}
#endif
            XrSwapchainImageReleaseInfo release{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
            if (!DirectCheck(xrReleaseSwapchainImage(swapchains[eye], &release),
                             "0.12A.2 xrReleaseSwapchainImage")) fresh = false;
            else directOwnership[eye] = 0;
        } else if (directOwnership[eye] != 0) {
            fresh = false; // Failed wait: never release; shutdown retires image.
        }
    }
    if (fresh && !directFatal) {
        directLastViews = directViews;
        directLastSerial = directSerial;
        directLastPairValid = true;
    } else if (acquiredAny) {
        // Releasing even one failed/empty new eye invalidates the old pair.
        // Never combine an old eye with a newly released but unwritten eye.
        directLastPairValid = false;
    }
    const bool held = !fresh && !acquiredAny && directLastPairValid;
    const bool hudValid=FinishDirectHud(hudFresh,fresh,held,allowLayer);
    const bool valid = (!directMenuActive||backdrop) && allowLayer && !directFatal && directState.shouldRender &&
                       (fresh || held);
    std::array<XrCompositionLayerProjectionView, 2> pv{
        XrCompositionLayerProjectionView{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW},
        XrCompositionLayerProjectionView{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}};
    for (unsigned eye = 0; eye < 2; ++eye) {
        // The old image must keep the EXACT pose/FOV it was rendered with.
        // Updating its metadata to today's head pose would mislabel old pixels.
        pv[eye].pose = directLastViews[eye].pose;
        pv[eye].fov = directLastViews[eye].fov;
        pv[eye].subImage.swapchain = swapchains[eye];
        pv[eye].subImage.imageRect.extent = {
            static_cast<int32_t>(swapchainWidth), static_cast<int32_t>(swapchainHeight)};
    }
    XrCompositionLayerProjection layer{XR_TYPE_COMPOSITION_LAYER_PROJECTION};
    layer.space = NativeCameraRequested() ? localSpace : viewSpace;
    layer.viewCount = 2; layer.views = pv.data();
    const auto* header = reinterpret_cast<const XrCompositionLayerBaseHeader*>(&layer);
    XrCompositionLayerQuad hud{XR_TYPE_COMPOSITION_LAYER_QUAD};
    hud.layerFlags=XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT;hud.space=viewSpace;hud.eyeVisibility=XR_EYE_VISIBILITY_BOTH;
    hud.subImage.swapchain=hudSwapchain;hud.subImage.imageRect.extent={static_cast<int32_t>(hudSwapchainWidth),static_cast<int32_t>(hudSwapchainHeight)};
    if(directHudLastMenu)hud.layerFlags=0; // Menus use opaque final-frame color, irrespective of desktop alpha.
    std::array<const XrCompositionLayerBaseHeader*,3> layers{};uint32_t layerCount=0;
    if(valid)layers[layerCount++]=header;
    const bool showHud=hudValid&&PlaceDirectHud(hud);
    if(showHud)layers[layerCount++]=reinterpret_cast<const XrCompositionLayerBaseHeader*>(&hud);
    XrCompositionLayerQuad resizeQuad{XR_TYPE_COMPOSITION_LAYER_QUAD};
#ifdef RMG_XR_ASYNC_PRESENTER
    const int overlayLevel=std::max(0,GetLivePerformanceOverlay());
    const bool performanceTab=quickMenu.Active() && quickMenu.Page()==::XR::quest::QuickMenu::Performance;
    bool reusePanel=false,updateMeter=false;
    const bool measure=(overlayLevel || performanceTab) && readFrames && allowLayer && !directFatal &&
        directState.shouldRender && sessionState==XR_SESSION_STATE_FOCUSED;
    if(measure){
        rmgxr_frame_stats sample{};
        readFrames(&sample);
        auto& clock=xrPresenter.clock;
        updateMeter=frameMeter.Tick(clock.Now(),sample,valid&&fresh&&!backdrop&&!directMenuActive,
            clock.visibleFrames.load(std::memory_order_relaxed),clock.generatedFrames.load(std::memory_order_relaxed));
        if(updateMeter)uploadedLevel=0;
    }else if((!overlayLevel && !performanceTab) || sessionState!=XR_SESSION_STATE_FOCUSED){
        if(frameMeter.last>=0){frameMeter={};uploadedLevel=0;}
    }
#endif
    bool showPanel=allowLayer&&!directFatal&&directState.shouldRender&&PrepareQuestResizePanel(resizeQuad,layerCount);
#ifdef RMG_XR_ASYNC_PRESENTER
    const bool editing=showPanel && !performanceTab;
    if(measure && overlayLevel && !showPanel)
        showPanel=PreparePerformancePanel(resizeQuad,layerCount,overlayLevel,updateMeter,reusePanel);
#endif
    if(showPanel)layers[layerCount++]=reinterpret_cast<const XrCompositionLayerBaseHeader*>(&resizeQuad);
#ifdef RMG_XR_ASYNC_PRESENTER
    if(xrPresenter.Enabled()){
        directBegun=directReady=directViewsValid=false;
        if(!allowLayer||directFatal)return !directFatal;
        ::rmgxr::async_xr::Layers frame;
        frame.world=valid;frame.space=layer.space;frame.eyes=pv;
        if constexpr (RMGVRFixes::DeveloperInterpolation) {
            frame.motionRequest=CoreLiveInterpolationFPS();
            frame.interpolate=frame.motionRequest!=-2&&valid&&directNativeFrame&&NativeCameraRequested()&&!directStereoWindow&&
                              !directMenuActive&&!directMrMode&&!backdrop&&!editing;
        }
        frame.hud=showHud;frame.ui=hud;
        frame.panel=showPanel;frame.reusePanel=reusePanel;frame.editor=resizeQuad;
        if(!xrPresenter.Publish(frame,fresh,hudFresh)){
            LogError("XR exchange failed, code="+std::to_string(xrPresenter.Failure()));
            directFatal=true;return false;
        }
        return true;
    }
#endif
    XrFrameEndInfo end{XR_TYPE_FRAME_END_INFO};
    end.displayTime = directState.predictedDisplayTime;
    end.environmentBlendMode = blendMode;
    end.layerCount = layerCount;
    end.layers = layerCount ? layers.data() : nullptr;
    if(directSerial<=3 || directSerial%120==0)LogInfo("0.15A HUD-layer="+std::to_string(hudValid)+" draws="+std::to_string(hudDraws)+" total-layers="+std::to_string(layerCount));
    const double cadenceEndStart=ObserveCadence()?rmgxr::cadence::Recorder::Now():0;
    const bool ended = DirectCheck(rmgxr::perf::Measure(rmgxr::perf::Bucket::EndFrame,[&]{return xrEndFrame(session, &end);}), "0.12A.2 xrEndFrame");
#ifdef RMG_XR_ASYNC_PRESENTER
    if(ended){
        if(valid&&fresh)xrPresenter.clock.Produce(false);
        xrPresenter.clock.Submit(double(directState.predictedDisplayPeriod)/1e6,directClockWaitMs,
            rmgxr::cadence::Recorder::Now()-cadenceEndStart,0,valid&&fresh,valid&&held,!layerCount,showHud);
    }
#endif
    if(ended&&ObserveCadence()){
        directCadence.Finish(cadenceEndStart,rmgxr::cadence::Recorder::Now(),
            directState.predictedDisplayTime,directState.predictedDisplayPeriod,
            directState.shouldRender,valid&&fresh,valid&&held,directMenuActive,directCadenceForced,pairs,layerCount);
        if(directCadence.Full())LogInfo(directCadence.Report());
    }
    if (ended) {
        directLastSubmitMs=rmgxr::cadence::Recorder::Now();
        if (valid && fresh) ++directFreshFrames;
        else if (valid && held) ++directHeldFrames;
        else if(layerCount) ++directAuxOnlyFrames; else ++directEmptyFrames;
        if (directSerial <= 3 || directSerial % 120 == 0 || (acquiredAny && !fresh))
            LogInfo("0.12A.2 present=" + std::to_string(directSerial) +
                    " image=" + std::string(valid ? (fresh ? "fresh" : "held") : (layerCount ? "aux-only" : "empty")) +
                    " pair-serial=" + std::to_string(valid ? directLastSerial : 0) +
                    " draw-pairs=" + std::to_string(pairs) +
                    " submitted=" + std::to_string(valid ? 2 : 0) +
                    " totals[fresh=" + std::to_string(directFreshFrames) +
                    " held=" + std::to_string(directHeldFrames) +
                    " empty=" + std::to_string(directEmptyFrames) +
                    " aux-only=" + std::to_string(directAuxOnlyFrames) +
                    " no-projection=" + std::to_string(directEmptyFrames+directAuxOnlyFrames) + "]");
    }
    directBegun = directReady = directViewsValid = false;
    if(!queuedBeforeEnd&&ended&&!directFatal&&sessionRunning&&!directWaitStopping&&PipelinedWaitRequested()){
        if(!directWaitPipeline.Request(session,xrWaitFrame)){directFatal=true;return false;}
    }
    return ended && !directFatal;
}

bool RenderDirectFrame(bool forceSourceComplete=false) {
    if (!initialized) return false;
#ifdef RMG_XR_ASYNC_PRESENTER
    if(!forceSourceComplete&&sessionRunning){
        auto stats=xrPresenter.clock.Sample(xrPresenter.Enabled(),int(directMrMode));
        if(!stats.empty())LogInfo(stats);
    }
#endif
    // Only redundant, image-free VI presents can be coalesced. Never defer a
    // borrowed eye/HUD, source completion, menu, MR, window or sizing update.
    // Poll events even on this path; runtime STOPPING/focus transitions win.
    const bool idleEligible=directIdleEnabled&&!directPaperMarioSupported&&!forceSourceComplete&&!directBegun&&
        !directFatal&&!directWaitStopping&&sessionRunning&&directState.shouldRender&&
        sessionState==XR_SESSION_STATE_FOCUSED&&directLastPairValid&&directNativeFrame&&
        !directStereoWindow&&!directMenuActive&&(!directMenuQuery||directMenuQuery()==0)&&
        directMrMode==0&&g_liveMrMode.load()==0&&!directCameraLock&&g_liveGameCameraLock.load()==0&&questResize.Target()==0&&
        !directSurroundActive&&!directSurroundFresh&&
        directOwnership[0]==0&&directOwnership[1]==0&&directHudOwnership==0&&
        !PipelinedWaitRequested()&&GetCurrentThreadId()==directThread&&QOpenGLContext::currentContext()==glContext;
    float idleAperture[4]{};
    const bool idleSurround=idleEligible&&directSurroundQuery&&directSurroundQuery(idleAperture)!=0;
    if(rmgxr::idle_submission::Coalesce(idleEligible&&!idleSurround,rmgxr::cadence::Recorder::Now(),
            directLastSubmitMs,directState.predictedDisplayPeriod)){
        if(!PollEvents()){directFatal=true;return false;}
        if(sessionRunning&&sessionState==XR_SESSION_STATE_FOCUSED){
            if(ObserveCadence())directCadence.Coalesced();
            // This VI still swaps the desktop buffer. Repaint the last owned
            // mirror even though the headset submission can be coalesced.
            PresentDirectDesktop();
            return true;
        }
    }
    if(!forceSourceComplete&&directBegun&&directShouldDeferPresent&&directShouldDeferPresent()){
        const auto now=GetTickCount64();
        if(!directSourceHoldStart)directSourceHoldStart=now;
        if(now-directSourceHoldStart<100){
            if(ObserveCadence())directCadence.Deferred();
            // Only app-owned completed snapshots are read; the unfinished
            // source/borrowed eye targets remain untouched until completion.
            PresentDirectDesktop();return true;
        }
        if(directAbortSourceCompletion)directAbortSourceCompletion();
        LogInfo("1.15Q source-completion timeout; baseline submission restored");
    }
    directSourceHoldStart=0;
    if (!directBegun && !directFatal) {
        BeginDirectFrame(nullptr); // Timing/composition only; keep last complete released pair.
    }
    const int sourceMode=directMenuQuery?directMenuQuery():0;
    const int presentationMode=directMrMode==2&&sourceMode!=RMGXR_MENU_PRESENTATION_OPAQUE_CARD&&
        sourceMode!=RMGXR_MENU_PRESENTATION_START_SCREEN?1:sourceMode;
    if(presentationMode!=directPresentationMode){
        directPresentationMode=presentationMode;
        LogInfo("0.19A XR presentation="+std::string(presentationMode==2?"COMPATIBILITY SCREEN (no native 6DoF)":presentationMode==RMGXR_MENU_PRESENTATION_OPAQUE_CARD?"OPAQUE TITLE CARD":presentationMode==1?"GAME MENU SCREEN":"NATIVE 6DoF"));
    }
    directMenuActive=presentationMode!=0;
    std::array<float,16> inputCurrent{},inputReference{};std::array<float,4> inputBasis{1,0,0,1};
    const bool inputReady=directNativeFrame&&directViewsValid&&!directMenuActive&&!directStereoWindow&&directMrMode!=2&&
        sessionRunning&&sessionState==XR_SESSION_STATE_FOCUSED&&!directFatal&&directState.shouldRender&&questResize.Target()==0;
    bool fixedInput=false;
    if(inputReady&&directMario64&&!directCameraLock&&directMrMode==1&&directWorldRotated){
        // Follow mode already steers in camera coordinates. Only the placement
        // relative to the headset needs to be undone.
        std::array<float,16> camera{};
        camera[0]=camera[5]=camera[10]=camera[15]=1;
        fixedInput=XR::CameraRelativeTabletopInput(directViews,directInputWorldAnchor,camera,camera,inputBasis);
    }else if(inputReady&&directCameraLock&&directLockedInputFrameQuery&&
             directLockedInputFrameQuery(inputCurrent.data(),inputReference.data())){
        fixedInput=(directMario64||(!directPaperMarioSupported&&rmgxr::tabletop::IsTabletop(directOptions.camera)))
            ? XR::CameraRelativeTabletopInput(directViews,directInputWorldAnchor,inputCurrent,inputReference,inputBasis)
            : XR::FixedWorldInput(directViews,directInputWorldAnchor,directInputWorldScale,NativeUnitsPerMeter(),inputCurrent,inputReference,inputBasis);
    }
    CoreXRInputSetCameraBasis(fixedInput,inputBasis[0],inputBasis[1],inputBasis[2],inputBasis[3]);
    if(directMenuActive)directLastPairValid=false;
    directMenuCopied=directMenuActive&&CopyDirectMenu();
    const bool titleBackdrop=presentationMode==RMGXR_MENU_PRESENTATION_OPAQUE_CARD&&FillDirectTitleBackdrop();
    directSurroundFresh=false;
    if(!directMenuActive)CopyDirectSurround();
    if(directMrMode&&!titleBackdrop){std::uint64_t serial=0,pairs=0,hud=0;const bool scene=directGetStats&&directGetStats(&serial,&pairs,&hud)&&serial==directSerial&&pairs>0;
        // Empty VI callbacks between N64 draws must retain the complete released
        // world pair and its render pose. Acquiring/clearing here would replace
        // that world with a key-only frame at the headset refresh rate.
        // New menu/screen frames and already-borrowed empty targets still need
        // their explicit key backdrop; never write released held textures.
        if(directMenuActive||(!scene&&(directReady||!directLastPairValid)))FillMixedRealityBackdrop();}
    // Close the old frame before polling a STOPPING event at next Begin.
    directCadenceForced=forceSourceComplete;
    const bool ended=EndDirectFrame(true);
    directCadenceForced=false;
    if(!directLastPairValid)directDesktopMirror.ClearWorld();
    if(!directHudLastValid)directDesktopMirror.ClearHud();
    if(!directState.shouldRender)directDesktopMirror.Invalidate();
    if(ended&&!directFatal&&!forceSourceComplete)PresentDirectDesktop();
    return ended;
}

void DestroyDirectBridge() {
    if(directSetSourceCompletion)directSetSourceCompletion(nullptr,nullptr);
    directSetSourceCompletion=nullptr;directShouldDeferPresent=nullptr;directAbortSourceCompletion=nullptr;directSourceHoldStart=0;
    CoreXRInputSetCameraYaw(false,0);directResetLockedInput=nullptr;directControlsFocused=false;directLockedInputQuery=nullptr;directLockedInputFrameQuery=nullptr;
    directWaitStopping=true;
    if (gl && directBegun) EndDirectFrame(false);
    StopDirectWait();
#ifdef RMG_XR_ASYNC_PRESENTER
    const auto sample=xrPresenter.clock.Sample(xrPresenter.Enabled(),int(directMrMode),true);
    if(!sample.empty())LogInfo(sample);
    frameMeter={};uploadedLevel=0;
    xrPresenter.Clear(gl);
#endif
    if(directCadenceEnabled&&directCadence.Pending())LogInfo(directCadence.Report());
    directCadence.Reset();directCadenceEnabled=directCadenceForced=false;
    directIdleEnabled=false;directLastSubmitMs=0;
    DestroyDirectDiagnostics();
    DestroyDirectKeyEdges();
    if(gl)directDesktopMirror.Destroy(gl);
    ResetDirectPresentation();
    ResetDirectRecenter();
    DestroyDirectHud();
    ResetStereoWindowPresentation();
    if (directSetBridge) directSetBridge(RMGXR_DIRECT_EYE_ABI, nullptr, nullptr);
    directSetBridge = nullptr; directGetStats = nullptr;directSetWindowPresentation=nullptr;directStereoWindow=false;
    if (gl) {
        if(directUsesEyeFboCache){
            for(auto& cache:directEyeTargetCache)
                cache.Reset([&](std::uint32_t fbo){const GLuint id=fbo;gl->glDeleteFramebuffers(1,&id);});
            gl->glDeleteFramebuffers(2,directFallbackFbo.data());
        }else gl->glDeleteFramebuffers(2, directFbo.data());
        gl->glDeleteRenderbuffers(2, directDepth.data());
    }
    directEyeTargetCache={};directFallbackFbo={};directUsesEyeFboCache=false;
    directFbo = {}; directDepth = {}; directColorImages = {}; directOwnership = {};
    directBegun = directReady = directFatal = false;
    directSerial = directLastSerial = 0;
    nativeAnchorValid = false; nativeAnchor = {}; directNativeProjection = {};directBackgroundProjection={};directBackgroundFrame=false;directBackgroundCopies=0;directBackgroundParallax=1;directBackgroundRotation={};
    directViewsValid = directLastPairValid = false;
    directFreshFrames = directHeldFrames = directEmptyFrames = directAuxOnlyFrames = 0;
}
