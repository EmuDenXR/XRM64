template<class Params>inline void ObserveSplitBase(const Params&p){
 auto&pair=overlay::gSharedPhase.splitBase;
 if(p.rmgxrCopyPass||p.rmgxrCpuPresentation)return;
 if(p.texrect){if(!pair.complete)pair.Reset();return;}
 if(overlay::gSharedPhase.world||overlay::gSharedPhase.geometry)return;
 const unsigned w=VI.width,h=two_d::LogicalHeight(VI.height);
 const bool main=gDP.colorImage.width==w&&gDP.colorImage.address!=gDP.depthImageAddress;
 const bool pattern=gDP.colorImage.size==G_IM_SIZ_16b&&(gDP.fillColor.color>>16)!=(gDP.fillColor.color&0xffffU);
 const bool eligible=overlay::SharedCandidate()&&!manual_draw::current.active&&main&&!pattern&&gDP.otherMode.cycleType==G_CYC_FILL&&!gDP.otherMode.depthCompare&&!gDP.otherMode.depthUpdate&&
  (gDP.colorImage.size==G_IM_SIZ_16b||gDP.colorImage.size==G_IM_SIZ_32b)&&p.vertices&&p.verticesCount==4&&
  gDP.scissor.ulx==0&&gDP.scissor.uly==0&&gDP.scissor.lrx>=w-1&&gDP.scissor.lry>=h-1;
 std::array<float,4>r{};if(eligible)r={p.vertices[0].x,p.vertices[0].y,p.vertices[3].x,p.vertices[3].y};
 pair.Observe(gDP.colorImage.address,w,h,r,{gDP.rectColor.r,gDP.rectColor.g,gDP.rectColor.b,gDP.rectColor.a},eligible);
}
