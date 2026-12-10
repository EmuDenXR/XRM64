template<class Params>inline bool ScreenDepthGeometry(const Params&p,bool lle,bool*originalW=nullptr){
 if(originalW)*originalW=false;
 const unsigned observedCount=p.elements?p.elementsCount:p.verticesCount;
 bool observed=false;
 if(inspector::CurrentRoute()&&observedCount==6&&p.vertices){
  const unsigned first=!p.elements?0:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[0]:unsigned(p.elementsType)==0x1403U?static_cast<const u16*>(p.elements)[0]:p.verticesCount;
  observed=first<p.verticesCount&&(p.vertices[first].modify&MODIFY_XY)!=0;
 }
 const auto decline=[&](unsigned stage){static std::array<unsigned,6>notes{};if(observed&&stage<notes.size()&&notes[stage]<3&&inspector::CurrentRoute()){++notes[stage];LOG(LOG_MINIMAL,"1.13F SCREEN-DEPTH-REJECT stage=%u scene=%u frame=%llu/%llu color=%u/%u depth=%u/%u game=%u depthSource=%u",stage,unsigned(gScreenDepthScene.valid),static_cast<unsigned long long>(gScreenDepthScene.frame),static_cast<unsigned long long>(gDirectSerial),gScreenDepthScene.color,gDP.colorImage.address,gScreenDepthScene.depth,gDP.depthImageAddress,unsigned(gScreenDepthScene.game==SharedRomKey()),unsigned(gDP.otherMode.depthSource));}return false;};
 if(lle||manual_draw::current.active||!overlay::SharedCandidate()||!Enabled()||!DirectEnabled()||!p.vertices||p.rmgxrRoute==2||
    !gDP.otherMode.depthCompare||gDP.colorImage.width!=VI.width||gDP.colorImage.address==gDP.depthImageAddress)return decline(0);
 if(!gScreenDepthScene.Matches(gDirectSerial,SharedRomKey(),gDP.colorImage.address,gDP.depthImageAddress))return decline(1);
 const unsigned count=p.elements?p.elementsCount:p.verticesCount;
 if(count!=6||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return false;
 if(!p.combiner)return decline(2);
 for(unsigned i=0;i<2;++i)if(p.combiner->usesTile(i)&&(!gSP.textureTile[i]||gSP.textureTile[i]->textureMode!=TEXTUREMODE_NORMAL))return decline(2);
 std::array<float,4>viewport;if(!::rmgxr::screen_depth::Viewport(gSP.viewport.vscale,gSP.viewport.vtrans,viewport))return decline(3);
 if(std::abs(gSP.viewport.vscale[0]*2-VI.width)>1||std::abs(gSP.viewport.vscale[1]*2-two_d::LogicalHeight(VI.height))>4||
    std::abs(gSP.viewport.vtrans[0]-gSP.viewport.vscale[0])>1||std::abs(gSP.viewport.vtrans[1]-gSP.viewport.vscale[1])>1)return decline(3);
 const float clip[]={float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)};for(float v:clip)if(!std::isfinite(v))return decline(3);
 const float height=two_d::LogicalHeight(VI.height);
 if(clip[0]<0||clip[1]<0||clip[2]>VI.width||clip[3]>height||clip[2]-clip[0]<VI.width*.9f||clip[3]-clip[1]<height*.85f)return decline(3);
 camera::Matrix lens;if(!two_d::HomogeneousPixelOrtho(&gSP.matrix.projection[0][0],VI.width,VI.height)&&
    (!camera::InverseCameraProjection(&gSP.matrix.projection[0][0],lens,true)||!::rmgxr::screen_depth::SameLens(lens,gScreenDepthScene.inverse)))return decline(4);
 std::array<::rmgxr::screen_depth::Point,6>points{};
 for(unsigned i=0;i<6;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];if(!(v.modify&MODIFY_XY)||(v.modify&MODIFY_Z))return false;points[i]={v.x,v.y,v.z,v.w,unsigned(v.modify)};}
 if(!::rmgxr::screen_depth::Quad(points.data(),6,MODIFY_XY,MODIFY_Z))return decline(5);
 if(originalW&&!two_d::HomogeneousPixelOrtho(&gSP.matrix.projection[0][0],VI.width,VI.height)){
  bool geometric=true;for(const auto&v:points)geometric&=std::abs(v.w-1.f)>.0001f;
  *originalW=geometric;
 }
 if(inspector::CurrentRoute())::rmgxr::screen_depth::diagnosticPoints=points;
 return true;
}