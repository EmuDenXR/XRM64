inline bool gSourceBandDraw=false;
template<class Params>inline void ObserveSourceBand(const Params&p){
 gSourceBandDraw=false;
 if(!Enabled()||!DirectEnabled()||!overlay::SharedCandidate()||overlay::gSharedPhase.world||overlay::gSharedPhase.geometry||manual_draw::current.active||!p.texrect||p.rmgxrCopyPass||!p.vertices||p.verticesCount!=4||gDP.colorImage.width!=VI.width||gDP.colorImage.address==gDP.depthImageAddress||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||gDP.textureImage.format!=G_IM_FMT_CI||gDP.combine.mRGB1!=31||gDP.combine.aRGB1!=1||gDP.combine.mA1!=7||gDP.combine.aA1!=6)return;
 // A COPY strip can inherit a matching combiner from the preceding draw.
 if(VerifiedSkyPrefix(p.rmgxrCpuPresentation,p.rmgxrSourceImageBackground,p.rmgxrLateRasterBackdrop,
     p.rmgxrBackdrop&&!p.rmgxrHud&&!p.rmgxrRasterWorld&&!p.rmgxrVeil&&!p.rmgxrBeginFullImage)){
  RefreshBackdropState();
  if(gMixedRealityMode==1&&mixed_reality::Hide(gMixedRealityMode,gMixedRealityHideBackdrop))return;
 }
 if(!EnsureTargets())return;const auto*v=p.vertices;for(unsigned i=0;i<4;++i)if(!std::isfinite(v[i].x)||!std::isfinite(v[i].y)||!std::isfinite(v[i].s0)||!std::isfinite(v[i].t0)||v[i].w!=1.f)return;
 gSourceBand.Observe(gDirectSerial,gDP.colorImage.address,VI.width,two_d::LogicalHeight(VI.height),{v[0].x,v[0].y,v[3].x,v[3].y},&gSP.matrix.projection[0][0]);
 gSourceBandDraw=gSourceBand.valid;
}
#include "NativeSourceBandCopy.inl"
#include "NativeSourceBandCapture.inl"
#include "NativeSourceBandSky.inl"
#include "NativeRasterMenu.inl"
