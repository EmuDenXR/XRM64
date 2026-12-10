template<class Params>inline bool PrimitiveSurfaceGeometry(const Params&p,bool lle){
 if(lle||manual_draw::current.active||!overlay::SharedCandidate()||!Enabled()||!DirectEnabled()||!p.vertices||!p.combiner||p.rmgxrRoute==2||gSP.matrix.modelViewi>=32||gSP.matrix.rmgxrForcedCombined||
    gDP.otherMode.depthSource!=G_ZS_PRIM||!gDP.otherMode.depthCompare||gDP.colorImage.width!=VI.width||gDP.colorImage.address==gDP.depthImageAddress)return false;
 const unsigned count=p.elements?p.elementsCount:p.verticesCount;if(count!=6||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return false;
 bool textured=false;for(unsigned i=0;i<2;++i)if(p.combiner->usesTile(i)){textured=true;if(!gSP.textureTile[i]||gSP.textureTile[i]->textureMode!=TEXTUREMODE_NORMAL)return false;}if(!textured)return false;
 const auto coefficients=::rmgxr::primitive_clip_depth::Recover(&gSP.matrix.projection[0][0],&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0],true);if(!coefficients[2])return false;
 camera::Matrix projection,inverse;std::copy(&gSP.matrix.projection[0][0],&gSP.matrix.projection[0][0]+16,projection.begin());if(!::rmgxr::cached_color_depth::Inverse(projection,inverse))return false;
 std::array<::rmgxr::screen_depth::Point,6>points{};
 for(unsigned i=0;i<6;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];points[i]={v.x,v.y,v.z,v.w,unsigned(v.modify)};}
 if(!::rmgxr::primitive_surface::GroundQuad(points.data(),inverse,coefficients))return false;
 if(inspector::CurrentRoute())::rmgxr::screen_depth::diagnosticPoints=points;
 return true;
}
