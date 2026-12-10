inline ::rmgxr::encoded_units::History gEncodedUnitBanks;
inline ::rmgxr::coordinate_banks::History gCoordinateBanks;
inline float gCoordinateBankScale=1;
inline uint64_t CoordinateBankKey(){return SharedRomKey()^(uint64_t(gDP.colorImage.address)<<16)^gDP.depthImageAddress^(uint64_t(VI.width)<<48)^uint64_t(VI.height);}
template<class Params>inline void ObserveCoordinateBanks(const Params&p,bool lle){
 gCoordinateBankScale=1;
 if(lle||manual_draw::current.active||!overlay::SharedCandidate()||!p.vertices||!p.combiner||p.rmgxrRoute==2||gSP.matrix.modelViewi>=32||gSP.matrix.rmgxrForcedCombined||gSP.matrix.rmgxrDmaMatrix[gSP.matrix.modelViewi]||gDP.colorImage.address==gDP.depthImageAddress||gDP.colorImage.width!=VI.width)return;
 const unsigned count=p.elements?p.elementsCount:p.verticesCount;
 if(count<6||count>4096||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return;
 camera::Matrix projection,model;std::copy_n(&gSP.matrix.projection[0][0],16,projection.begin());std::copy_n(&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0],16,model.begin());
 if(!coordinate_banks::Lens(projection))return;
 if(!coordinate_banks::Rigid(model)&&gCoordinateBanks.Scale(CoordinateBankKey(),gDirectSerial,projection,1e30f)==1)return;
 coordinate_banks::PlaneEvidence plane;
 float y0=1e30f,y1=-1e30f,w0=1e30f,w1=-1e30f,x0=1e30f,x1=-1e30f;
 for(unsigned i=0;i<count;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];if(j>=p.verticesCount)return;const auto&v=p.vertices[j];if(v.modify||!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.w))return;plane.Add(projection,model,v.x,v.y,v.w);y0=std::min(y0,v.y);y1=std::max(y1,v.y);w0=std::min(w0,v.w);w1=std::max(w1,v.w);x0=std::min(x0,v.x);x1=std::max(x1,v.x);}
 const bool noDepth=!gDP.otherMode.depthCompare&&!gDP.otherMode.depthUpdate;
 const bool ground=noDepth&&coordinate_banks::Rigid(model)&&plane.Ground()&&std::abs(model[12])+std::abs(model[13])>1;
 gCoordinateBanks.Observe(CoordinateBankKey(),gDirectSerial,projection,model,ground,noDepth&&!ground&&w0>0);
 // Screen UI in the same lens bank is independently modelled at short W.
 // Only geometry at the proved anchor's distance participates in its units.
 if(w0>0)gCoordinateBankScale=gCoordinateBanks.Scale(CoordinateBankKey(),gDirectSerial,projection,w0);
}
