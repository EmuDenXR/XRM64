#pragma once
#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRGradientBackdrop.h"

namespace rmgxr::overlay {
// Diagnostics describe evidence, not a game/shader ID. Unclassified retains the
// existing native projection path; it is not proof that the draw is world geometry.
enum class TriangleFamily : unsigned { Unclassified, ScreenObjectWorld, SourceImageBackground, ModifiedBackground, SharedBackground, ScreenImageUi, DepthImageUi, FilteredImageUi, ScreenQuadUi, EncodedVectorUi, ClampedModelUi, PresentationIconUi, ReliefPanelUi, HudTriangles, ModifiedRasterUi, ModifiedQuadUi, PretransformedUi, OrthoPanelUi, HomogeneousUi, DmaRasterUi };
inline const char* TriangleFamilyName(TriangleFamily family){
    switch(family){
    case TriangleFamily::Unclassified:return "Unclassified";
    case TriangleFamily::ScreenObjectWorld:return "ScreenObjectWorld";
    case TriangleFamily::SourceImageBackground:return "SourceImageBackground";
    case TriangleFamily::ModifiedBackground:return "ModifiedBackground";
    case TriangleFamily::SharedBackground:return "SharedBackground";
    case TriangleFamily::ScreenImageUi:return "ScreenImageUi";
    case TriangleFamily::DepthImageUi:return "DepthImageUi";
    case TriangleFamily::FilteredImageUi:return "FilteredImageUi";
    case TriangleFamily::ScreenQuadUi:return "ScreenQuadUi";
    case TriangleFamily::EncodedVectorUi:return "EncodedVectorUi";
    case TriangleFamily::ClampedModelUi:return "ClampedModelUi";
    case TriangleFamily::PresentationIconUi:return "PresentationIconUi";
    case TriangleFamily::ReliefPanelUi:return "ReliefPanelUi";
    case TriangleFamily::HudTriangles:return "HudTriangles";
    case TriangleFamily::ModifiedRasterUi:return "ModifiedRasterUi";
    case TriangleFamily::ModifiedQuadUi:return "ModifiedQuadUi";
    case TriangleFamily::PretransformedUi:return "PretransformedUi";
    case TriangleFamily::OrthoPanelUi:return "OrthoPanelUi";
    case TriangleFamily::HomogeneousUi:return "HomogeneousUi";
    case TriangleFamily::DmaRasterUi:return "DmaRasterUi";
    }
    return "Invalid";
}
enum class TriangleRole : unsigned { NativeProjection, RasterWorld, Background, Hud };
struct TriangleClassification {
    TriangleRole role=TriangleRole::NativeProjection;
    bool rasterWorld=false;
    bool sampledBackdrop=false;
    bool screenBgUi=false;
    bool filteredOverlay=false;
    bool screenQuadUi=false;
    bool presentedBitmap=false;
    bool cameraShadeMask=false;
    bool pixelSceneLayer=false;
    bool sourceImageBackground=false;
    bool modifiedBackdrop=false;
    bool sharedBackdrop=false;
    bool rasterBackground=false;
    bool hudDraw=false;
    gradient::Band gradientBand{};
    TriangleFamily family=TriangleFamily::Unclassified;
};
inline bool MatchTriangleFamily(bool matched,TriangleFamily family,TriangleFamily& selected){
    if(matched)selected=family;
    return matched;
}
// Called once after the source observers, before depth/canvas scopes. Predicates may update source-epoch state: preserve
// both their order and lazy evaluation. No temporal cache or new admission rule.
template<class Params,class PresentedBitmap>
TriangleClassification ClassifyTriangles(const Params&p,bool lle,PresentedBitmap presented){
    TriangleClassification out;
    // Source observations establish the current epoch before any admission.
    ObserveScreenObjectNative(p);
    out.rasterWorld=ScreenObjectWorld(p);
    ObserveDmaMenuCanvas(p,lle);
    out.sampledBackdrop=SampledCopyBackground(p);
    if(out.sampledBackdrop)gSharedPhase.nativeImageBackground=true;
    out.screenBgUi=ScreenBgImageUI(p);
    if(out.screenBgUi&&!gSharedPhase.world)gSharedPhase.screenImageUiScope=DmaMenuScope();
    const unsigned depthScreenImage=LateDepthScreenImage(p);
    out.filteredOverlay=FilteredImageOverlay(p);
    out.screenQuadUi=ScreenQuadUI(p);
    if(out.screenQuadUi&&!gSharedPhase.world)gSharedPhase.explicitUi=true;
    out.presentedBitmap=presented(p);
    out.cameraShadeMask=!lle&&CameraShadeMask(p);
    out.pixelSceneLayer=!lle&&PixelImageSceneLayer(p);
    // Image evidence precedes generic backdrop and HUD families.
    const bool modifiedImageCanvas=ModifiedImageCanvasBackdrop(p,lle);
    out.sourceImageBackground=modifiedImageCanvas||out.pixelSceneLayer||out.sampledBackdrop||depthScreenImage==2||out.presentedBitmap||
        (!lle&&DepthRasterImageBackdrop(p))||(!out.filteredOverlay&&SharedImageBackground(p));
    out.modifiedBackdrop=modifiedImageCanvas||ModifiedRasterBackdrop(p,p.rmgxrScreenSpace,lle)||
        ModifiedXYQuadBackdrop(p,p.rmgxrScreenSpace,lle)||
        ScrollingRasterBackdrop(p,p.rmgxrScreenSpace,lle);
    out.sharedBackdrop=!out.rasterWorld&&!out.screenBgUi&&(out.sourceImageBackground||out.modifiedBackdrop||SharedBackdropTriangles(p));
    out.gradientBand=GradientBackdrop(p,out.sharedBackdrop);
    if(!out.gradientBand.active&&!out.gradientBand.dk64World&&!out.gradientBand.surround)out.gradientBand=SkySprite(p,out.sharedBackdrop);
    out.rasterBackground=out.sharedBackdrop;
    // First matching HUD family wins; later stateful predicates stay unevaluated.
    out.hudDraw=!out.rasterWorld&&!out.sharedBackdrop&&(MatchTriangleFamily(out.screenBgUi,TriangleFamily::ScreenImageUi,out.family)||
        MatchTriangleFamily(depthScreenImage==1,TriangleFamily::DepthImageUi,out.family)||
        MatchTriangleFamily(out.filteredOverlay,TriangleFamily::FilteredImageUi,out.family)||
        MatchTriangleFamily(out.screenQuadUi,TriangleFamily::ScreenQuadUi,out.family)||
        MatchTriangleFamily(TranslatedVectorHud(p,lle)||EncodedVectorUI(p,lle),TriangleFamily::EncodedVectorUi,out.family)||
        MatchTriangleFamily(ClampedNearModelUI(p,lle),TriangleFamily::ClampedModelUi,out.family)||
        MatchTriangleFamily(PresentationIconUI(p,lle),TriangleFamily::PresentationIconUi,out.family)||
        MatchTriangleFamily(ReliefPanelUI(p,lle),TriangleFamily::ReliefPanelUi,out.family)||
        MatchTriangleFamily((!p.rmgxrScreenSpace&&DK64CounterUI(p,lle))||
            KazooieDialoguePanel(p,lle)||TooieTitleEdge(p,lle)||HudTriangles(p,lle),TriangleFamily::HudTriangles,out.family)||
        MatchTriangleFamily(ModifiedRasterUI(p,p.rmgxrScreenSpace,lle),TriangleFamily::ModifiedRasterUi,out.family)||
        MatchTriangleFamily(ModifiedXYQuadUI(p,p.rmgxrScreenSpace,lle),TriangleFamily::ModifiedQuadUi,out.family)||
        MatchTriangleFamily(PretransformedQuadUI(p,p.rmgxrScreenSpace,lle),TriangleFamily::PretransformedUi,out.family)||
        MatchTriangleFamily(InsetPixelPanelUI(p,lle)||OrthoPanelUI(p,p.rmgxrScreenSpace,lle),TriangleFamily::OrthoPanelUi,out.family)||
        MatchTriangleFamily(HomogeneousOrthoMeshUI(p,p.rmgxrScreenSpace,lle),TriangleFamily::HomogeneousUi,out.family)||
        MatchTriangleFamily(DmaRasterUI(p,p.rmgxrScreenSpace,lle),TriangleFamily::DmaRasterUi,out.family));
    // One terminal role. NativeProjection is an unresolved/native geometry path,
    // never a positive claim that a failed UI/background candidate is world.
    out.role=out.rasterWorld?TriangleRole::RasterWorld:out.sharedBackdrop?TriangleRole::Background:
        out.hudDraw?TriangleRole::Hud:TriangleRole::NativeProjection;
    if(out.rasterWorld)out.family=TriangleFamily::ScreenObjectWorld;
    else if(out.sharedBackdrop)out.family=out.sourceImageBackground?TriangleFamily::SourceImageBackground:
        out.modifiedBackdrop?TriangleFamily::ModifiedBackground:TriangleFamily::SharedBackground;
    return out;
}
}
