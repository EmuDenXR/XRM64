#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include "RMGXRManualDraw.h"

namespace rmgxr::inspector {
// Optional explicit-capture hook; never armed by ordinary rendering.
inline void (*backgroundPixelProbe)(bool ndc)=nullptr;
enum class Pass : unsigned { Source, LeftEye, RightEye, Hud, Other, Count };
enum class Reason : unsigned {
    HunterSkip, CopyResolve, OriginalAfterPreclip, SharedBackdrop, LegacyBackdrop,
    Veil, Hud, WorldOnlyUnclassified, Disabled, TargetsUnavailable,
    ClearUnavailable, NativeProjectionRejected, StereoCallbacks, ProjectionUnavailable,
    LateFullscreen, BackgroundAfterWorld, BackgroundProjectionUnavailable,
    BackgroundShaderUnavailable, BackgroundTransformUnavailable, HudShaderUnavailable, AuxiliaryTarget, SourceColorIdentity, CpuRasterCanvas, CachedDepthImage, PreparationClear, CoordinateBank, EyeFrustumCull, PaperOffstageActor, PaperBorder, Count
};
enum class Cover : unsigned { Unobserved, Extended, InvalidDomain, SourceScissor, RuntimePlane, ShaderUnavailable, AuthoredRaster, GradientSphere, CylindricalSprites, StableSkySprite, SparseSphere, RasterPanorama, FlatRepeat };
struct RouteOutcome {
    std::uint32_t frame=0, draw=0;
    const char* triangleEvidenceFamily=nullptr; // Static diagnostic name; not a routing override.
    std::array<std::uint32_t,unsigned(Pass::Count)> calls{};
    std::uint32_t reasons=0;
    std::array<Cover,2> cover{};
    struct CameraUpload {
        bool present=false,enabled=false;
        std::uint64_t serial=0;
        std::uint32_t color=0;
        std::array<float,16> matrix{};
    };
    std::optional<std::array<CameraUpload,2>> camera;
};
using OutcomeSink=void(*)(void*,const RouteOutcome&);
struct PendingRoute { void* owner=nullptr;OutcomeSink sink=nullptr;std::uint32_t frame=0,draw=0; };
inline thread_local PendingRoute pendingRoute{};
class RouteScope;
inline thread_local RouteScope* activeRoute=nullptr;
inline void ArmRoute(void* owner,OutcomeSink sink,std::uint32_t frame,std::uint32_t draw){pendingRoute={owner,sink,frame,draw};}
inline void CancelRoute(){pendingRoute={};}
class RouteScope {
    manual_draw::Scope manualRule;
    PendingRoute ticket;
    RouteScope* previous;
    RouteOutcome outcome;
public:
    RouteScope():ticket(pendingRoute),previous(activeRoute){
        pendingRoute={};activeRoute=this;outcome.frame=ticket.frame;outcome.draw=ticket.draw;
    }
    ~RouteScope(){
        activeRoute=previous;
        // Diagnostics must not throw out of a drawer's scope cleanup.
        if(ticket.sink)try{ticket.sink(ticket.owner,outcome);}catch(...){}
    }
    RouteScope(const RouteScope&)=delete;
    RouteScope& operator=(const RouteScope&)=delete;
    bool Active()const{return ticket.sink!=nullptr;}
    std::uint32_t Frame()const{return outcome.frame;}
    std::uint32_t DrawIndex()const{return outcome.draw;}
    void TriangleEvidence(const char* family){outcome.triangleEvidenceFamily=family;}
    void Draw(Pass pass){++outcome.calls[unsigned(pass)];}
    void Why(Reason reason){outcome.reasons|=1U<<unsigned(reason);}
    void Coverage(unsigned eye,Cover value){if(eye<2)outcome.cover[eye]=value;}
    void Camera(unsigned eye,bool enabled,const std::array<float,16>&matrix,std::uint64_t serial,std::uint32_t color){
        if(eye<2){if(!outcome.camera)outcome.camera.emplace();(*outcome.camera)[eye]={true,enabled,serial,color,matrix};}
    }
};
inline RouteScope* CurrentRoute(){return activeRoute&&activeRoute->Active()?activeRoute:nullptr;}
inline void RouteReason(Reason reason){if(auto*s=CurrentRoute())s->Why(reason);}
inline void RouteCover(unsigned eye,Cover cover){if(auto*s=CurrentRoute())s->Coverage(eye,cover);}
inline void RouteCamera(unsigned eye,bool enabled,const std::array<float,16>&matrix,std::uint64_t serial,std::uint32_t color){
    if(auto*s=CurrentRoute())s->Camera(eye,enabled,matrix,serial,color);
}
inline Pass MatchTarget(unsigned target,unsigned source,unsigned left,unsigned right,unsigned hud){
    if(left&&target==left)return Pass::LeftEye;
    if(right&&target==right)return Pass::RightEye;
    if(hud&&target==hud)return Pass::Hud;
    return target==source?Pass::Source:Pass::Other;
}
inline const char* ReasonName(unsigned reason){
    static constexpr const char* names[]={"hunter-skip","copy-resolve","source-after-preclip","shared-backdrop","legacy-backdrop",
        "veil","hud","world-only-unclassified","disabled","targets-unavailable","clear-unavailable",
        "native-projection-rejected","stereo-callbacks","projection-unavailable","late-fullscreen",
        "background-after-world","background-projection-unavailable","background-shader-unavailable",
        "background-transform-unavailable","hud-shader-unavailable","auxiliary-target-source-only","source-color-identity","cpu-raster-canvas-source","cached-color-depth-image","preparation-color-clear-source-only","coordinate-bank-normalized","outside-expanded-eye-frustum","paper-offstage-actor","paper-border-source-only"};
    static_assert(sizeof(names)/sizeof(*names)==unsigned(Reason::Count));
    static_assert(unsigned(Reason::Count)<=32);
    return reason<unsigned(Reason::Count)?names[reason]:"unknown";
}
template<class Draw,class Target>inline void ObserveDraw(Draw&&draw,Target&&target){
    draw();
    // No GL state query, allocation or callback when capture is inactive.
    if(auto*scope=CurrentRoute())scope->Draw(target());
}
}
