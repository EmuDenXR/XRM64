inline ::rmgxr::coplanar_layers::History gCoplanarLayers;
inline bool gCoplanarLayerDraw=false;
struct CoplanarLayerScope {
 bool previous;
 template<class Params>CoplanarLayerScope(const Params&p,bool eligible):previous(gCoplanarLayerDraw){
  gCoplanarLayerDraw=false;
  const bool readOnlyDecal=!gDP.otherMode.depthUpdate&&gDP.otherMode.depthMode==ZMODE_XLU&&gDP.otherMode.forceBlender;
  if(!eligible||RSP.LLE||gSP.matrix.rmgxrForcedCombined||gSP.matrix.modelViewi>=32||gSP.matrix.rmgxrDmaMatrix[gSP.matrix.modelViewi]||manual_draw::current.active||!overlay::SharedCandidate()||!Enabled()||!DirectEnabled()||p.rmgxrRoute==2||!p.vertices||!gSP.texture.on||!gDP.otherMode.depthCompare||(!gDP.otherMode.depthUpdate&&!readOnlyDecal)||gDP.otherMode.depthSource!=G_ZS_PIXEL||gDP.colorImage.width!=VI.width||gDP.colorImage.address==gDP.depthImageAddress)return;
  const unsigned n=p.elements?p.elementsCount:p.verticesCount;if(n<3||n>96||n%3||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return;
  std::array<::rmgxr::coplanar_layers::Point,96> points;
  std::array<std::uint8_t,96> indices;
  const bool reuse=p.elements&&n>=12;
  for(unsigned i=0;i<n;++i){
   const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];
   if(j>=p.verticesCount||p.vertices[j].modify)return;
   const auto&v=p.vertices[j];points[i]={v.x,v.y,v.z,v.w};
   // Indices outside the cache range stay uncached, never alias a lower index.
   if(reuse)indices[i]=std::uint8_t(j<64?j:64);
  }
  const auto target=SharedRomKey()^(uint64_t(gDP.colorImage.address)<<32)^gDP.depthImageAddress;
  const auto material=uint64_t(gDP.textureImage.address)^(gDP.combine.mux<<1);
  gCoplanarLayerDraw=gCoplanarLayers.Observe(gDirectSerial,target,&gSP.matrix.projection[0][0],material,points.data(),n,SharedRomKey()^(uint64_t(gDP.depthImageAddress)<<32)^(uint64_t(VI.width)<<16)^VI.height,readOnlyDecal,reuse?indices.data():nullptr);
 }
 ~CoplanarLayerScope(){gCoplanarLayerDraw=previous;}
};
