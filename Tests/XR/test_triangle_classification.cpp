#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRTriangleClassification.h"
#include "Graphics/Context.h"
#include "fixtures/presentation_icons.h"
#include <cassert>
#include <tuple>
#include <type_traits>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
// Frozen pre-refactor evaluator: compare compatibility flags and all source
// phase flags, including lazy predicates' side effects, on captured evidence.
template<class P> rmgxr::overlay::TriangleClassification Legacy(const P&p,bool lle,bool bitmap){
    rmgxr::overlay::ObserveScreenObjectNative(p);
    const bool rasterWorld=rmgxr::overlay::ScreenObjectWorld(p);
    rmgxr::overlay::ObserveDmaMenuCanvas(p,lle);
    const bool sampledBackdrop=rmgxr::overlay::SampledCopyBackground(p);
    if(sampledBackdrop)rmgxr::overlay::gSharedPhase.nativeImageBackground=true;
    const bool screenBgUi=rmgxr::overlay::ScreenBgImageUI(p);
    if(screenBgUi&&!rmgxr::overlay::gSharedPhase.world)rmgxr::overlay::gSharedPhase.screenImageUiScope=rmgxr::overlay::DmaMenuScope();
    const unsigned depthScreenImage=rmgxr::overlay::LateDepthScreenImage(p);
    const bool filteredOverlay=rmgxr::overlay::FilteredImageOverlay(p);
    const bool screenQuadUi=rmgxr::overlay::ScreenQuadUI(p);
    if(screenQuadUi&&!rmgxr::overlay::gSharedPhase.world)rmgxr::overlay::gSharedPhase.explicitUi=true;
    const bool presentedBitmap=bitmap;
    const bool cameraShadeMask=!lle&&rmgxr::overlay::CameraShadeMask(p);
    const bool pixelSceneLayer=!lle&&rmgxr::overlay::PixelImageSceneLayer(p);
    const bool sourceImageBackground=pixelSceneLayer||sampledBackdrop||depthScreenImage==2||presentedBitmap||(!filteredOverlay&&rmgxr::overlay::SharedImageBackground(p));
    const bool modifiedBackdrop=rmgxr::overlay::ModifiedRasterBackdrop(p,p.rmgxrScreenSpace,lle)||
        rmgxr::overlay::ModifiedXYQuadBackdrop(p,p.rmgxrScreenSpace,lle)||
        rmgxr::overlay::ScrollingRasterBackdrop(p,p.rmgxrScreenSpace,lle);
    const bool sharedBackdrop=!rasterWorld&&!screenBgUi&&(sourceImageBackground||modifiedBackdrop||rmgxr::overlay::SharedBackdropTriangles(p));
    auto gradientBand=rmgxr::overlay::GradientBackdrop(p,sharedBackdrop);
    if(!gradientBand.active)gradientBand=rmgxr::overlay::SkySprite(p,sharedBackdrop);
    const bool rasterBackground=sharedBackdrop;
    const bool hudDraw=!rasterWorld&&!sharedBackdrop&&(screenBgUi||depthScreenImage==1||filteredOverlay||screenQuadUi||rmgxr::overlay::EncodedVectorUI(p,lle)||rmgxr::overlay::ClampedNearModelUI(p,lle)||rmgxr::overlay::PresentationIconUI(p,lle)||rmgxr::overlay::ReliefPanelUI(p,lle)||rmgxr::overlay::HudTriangles(p,lle)||
        rmgxr::overlay::ModifiedRasterUI(p,p.rmgxrScreenSpace,lle)||
        rmgxr::overlay::ModifiedXYQuadUI(p,p.rmgxrScreenSpace,lle)||
        rmgxr::overlay::PretransformedQuadUI(p,p.rmgxrScreenSpace,lle)||
        rmgxr::overlay::OrthoPanelUI(p,p.rmgxrScreenSpace,lle)||
        rmgxr::overlay::HomogeneousOrthoMeshUI(p,p.rmgxrScreenSpace,lle)||
        rmgxr::overlay::DmaRasterUI(p,p.rmgxrScreenSpace,lle));
    rmgxr::overlay::TriangleClassification out;
    out.rasterWorld=rasterWorld;
    out.sampledBackdrop=sampledBackdrop;
    out.screenBgUi=screenBgUi;
    out.filteredOverlay=filteredOverlay;
    out.screenQuadUi=screenQuadUi;
    out.presentedBitmap=presentedBitmap;
    out.cameraShadeMask=cameraShadeMask;
    out.pixelSceneLayer=pixelSceneLayer;
    out.sourceImageBackground=sourceImageBackground;
    out.modifiedBackdrop=modifiedBackdrop;
    out.sharedBackdrop=sharedBackdrop;
    out.rasterBackground=rasterBackground;
    out.hudDraw=hudDraw;
    out.gradientBand=gradientBand;return out;
}
int main(){namespace o=rmgxr::overlay;

 _putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=320;VI.height=220;
 gDP.colorImage.address=8106944;gDP.depthImageAddress=1552064;
 gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=110;
 SPVertex v[9]{};graphics::Context::DrawTriangleParameters p{};p.vertices=v;p.verticesCount=9;unsigned checked=0;
 for(unsigned phase=0;phase<4;++phase)for(bool lle:{false,true})for(bool bitmap:{false,true}){
  decltype(o::gSharedPhase) reference{},actual{};reference.world=actual.world=phase&1;reference.geometry=actual.geometry=phase&2;
  for(const auto&r:presentation_fixture::rows){
   std::copy_n(r.p,16,&gSP.matrix.projection[0][0]);std::copy_n(r.m,16,&gSP.matrix.modelView[0][0][0]);
   gSP.geometryMode=r.geometry;gSP.texture.on=r.texture;gDP.otherMode._u64=r.mode;
   for(unsigned i=0;i<9;++i){v[i].x=r.clip[i][0];v[i].y=r.clip[i][1];v[i].z=r.clip[i][2];v[i].w=r.clip[i][3];v[i].a=1;}
   o::gSharedPhase=reference;const auto before=Legacy(p,lle,bitmap);reference=o::gSharedPhase;
   o::gSharedPhase=actual;unsigned calls=0;
   const auto after=o::ClassifyTriangles(p,lle,[&](const auto&){++calls;return bitmap;});actual=o::gSharedPhase;
   assert(calls==1);
   assert(before.rasterWorld==after.rasterWorld);
   assert(before.sampledBackdrop==after.sampledBackdrop);
   assert(before.screenBgUi==after.screenBgUi);
   assert(before.filteredOverlay==after.filteredOverlay);
   assert(before.screenQuadUi==after.screenQuadUi);
   assert(before.presentedBitmap==after.presentedBitmap);
   assert(before.cameraShadeMask==after.cameraShadeMask);
   assert(before.pixelSceneLayer==after.pixelSceneLayer);
   assert(before.sourceImageBackground==after.sourceImageBackground);
   assert(before.modifiedBackdrop==after.modifiedBackdrop);
   assert(before.sharedBackdrop==after.sharedBackdrop);
   assert(before.rasterBackground==after.rasterBackground);
   assert(before.hudDraw==after.hudDraw);
   assert(before.gradientBand.active==after.gradientBand.active&&before.gradientBand.cloud==after.gradientBand.cloud);
   assert(before.gradientBand.bottom==after.gradientBand.bottom&&before.gradientBand.top==after.gradientBand.top&&before.gradientBand.sprite==after.gradientBand.sprite);
   assert(before.gradientBand.low==after.gradientBand.low&&before.gradientBand.high==after.gradientBand.high&&before.gradientBand.material==after.gradientBand.material&&before.gradientBand.cloudSprites==after.gradientBand.cloudSprites);
   assert(reference.world==actual.world);
   assert(reference.geometry==actual.geometry);
   assert(reference.background==actual.background);
   assert(reference.sky==actual.sky);
   assert(reference.explicitUi==actual.explicitUi);
   assert(reference.nativeImageBackground==actual.nativeImageBackground);
   assert(reference.screenImageUiScope==actual.screenImageUiScope);
   assert(reference.dmaMenuCanvas==actual.dmaMenuCanvas);
   assert(reference.dmaMenuScope==actual.dmaMenuScope);
   assert(reference.dmaStageValid==actual.dmaStageValid);
   assert(reference.dmaStageA==actual.dmaStageA);
   assert(reference.dmaStageB==actual.dmaStageB);
   assert(reference.primitiveUiScope==actual.primitiveUiScope);
   assert(reference.primitiveUiBoundsValid==actual.primitiveUiBoundsValid);
   assert(reference.primitiveUiBounds==actual.primitiveUiBounds);
   assert(reference.pixelImageScope==actual.pixelImageScope);
   assert(reference.instrumentScope==actual.instrumentScope);
   assert(reference.pixelImageProjection==actual.pixelImageProjection);
   assert(reference.pixelImageDepth==actual.pixelImageDepth);
   assert(reference.instrumentProjection==actual.instrumentProjection);
   assert(reference.instrumentModel==actual.instrumentModel);
   assert(reference.instrumentRadius==actual.instrumentRadius);

   assert(after.role==(before.rasterWorld?o::TriangleRole::RasterWorld:before.sharedBackdrop?o::TriangleRole::Background:before.hudDraw?o::TriangleRole::Hud:o::TriangleRole::NativeProjection));
   assert(after.family!=o::TriangleFamily::Unclassified || (!after.hudDraw&&!after.sharedBackdrop&&!after.rasterWorld));
   ++checked;
  }
 }
 std::cout<<checked<<" captured-evidence classification parity checks PASS: all flags, gradient, state effects, LLE, source phase and bitmap admission\n";
}
