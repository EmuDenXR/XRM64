#pragma once
namespace rmgxr::hud_blend {
// One-cycle source blender (IN*ZERO + IN*ONE) writes incoming RGB
// independently of combiner alpha. Alpha compare/coverage can still mask
// pixels, so only this exact unmasked copy proves opaque UI coverage.
constexpr bool SourceColorCopy(unsigned cycle,unsigned alphaCompare,bool cvgXAlpha,bool alphaCvgSel,
 unsigned p,unsigned a,unsigned m,unsigned b){
 return cycle==0&&alphaCompare==0&&!cvgXAlpha&&!alphaCvgSel&&p==0&&a==3&&m==0&&b==2;
}
// Depth-writing UI models can explicitly select raster coverage as alpha.
// Keep that post-coverage alpha; raw combiner alpha may intentionally be zero.
// Masked/cvg-times-alpha and ordinary flat sprites retain natural alpha.
constexpr bool SourceCoverageAlpha(unsigned cycle,unsigned alphaCompare,bool cvgXAlpha,bool alphaCvgSel,bool depthCompare,bool depthUpdate){
 return cycle<=1&&alphaCompare==0&&!cvgXAlpha&&alphaCvgSel&&depthCompare&&depthUpdate;
}
// Unmasked RGBA16 raster dots use coverage, not their unused texture alpha.
// This is an opacity rule for already-classified UI, never a location classifier.
constexpr bool RasterDotCoverage(unsigned cycle,unsigned alphaCompare,bool cvgXAlpha,bool alphaCvgSel,
 bool depthCompare,bool depthUpdate,unsigned format,unsigned size,float width,float height,
 unsigned p,unsigned a,unsigned m,unsigned b){
 return cycle==0&&alphaCompare==0&&!cvgXAlpha&&alphaCvgSel&&!depthCompare&&!depthUpdate&&
  format==0&&size==2&&width>0&&height>0&&width<=4&&height<=4&&p==0&&a==0&&m==1&&b==1;
}
// Exact GL color identity: zero source plus unchanged destination RGBA.
// Keep equations explicit: subtract and min/max are not this proof.
constexpr bool ColorIdentity(bool enabled,unsigned srcRGB,unsigned dstRGB,
 unsigned srcAlpha,unsigned dstAlpha,unsigned eqRGB,unsigned eqAlpha){
 return enabled&&srcRGB==0&&dstRGB==1&&srcAlpha==0&&dstAlpha==1&&
  eqRGB==0x8006U&&eqAlpha==0x8006U;
}
}
