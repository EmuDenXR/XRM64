template<class Draw>inline bool DispatchRasterMenu(Draw&&draw,bool ndc,unsigned route,bool copy,bool world){
 if(!Enabled()||!DirectEnabled()||!gExternalTargets||manual_draw::current.active||::rmgxr::stereo_window::Enabled())return false;
 const bool scoped=gAutoMenuSerial==gDirectSerial&&gAutoMenuColor==gDP.colorImage.address;
 if(!scoped){
  const auto&e=overlay::gSharedPhase.retainedMenuUi;camera::Matrix inverse;
  if(!world||copy||overlay::gSharedPhase.world||overlay::gSharedPhase.geometry||(!gSourceBand.Menu(gDirectSerial,gDP.colorImage.address)&&(e.draws<16||e.cells.count()<154))||!camera::InverseCameraProjection(&gSP.matrix.projection[0][0],inverse,true)||inverse[0]>.25f||inverse[5]>.25f)return false;
  if(!EnsureTargets()||!ClearTargetsIfNeeded())return false;
  ModelCardState saved;if(!CreateModelCard())return false;const unsigned size=std::clamp(std::max(kEyeWidth,kEyeHeight),512U,2048U);glBindTexture(GL_TEXTURE_2D,gModelCardTexture);glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
  if(gModelCardWidth!=size||gModelCardHeight!=size){glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,size,size,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gModelCardWidth=gModelCardHeight=size;}glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gModelCardFbo);glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,gModelCardTexture,0);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,saved.state.fbo);
  const std::array<float,4>full{0,0,float(VI.width),float(two_d::LogicalHeight(VI.height))};if(!SourceBandCopy(gModelCardFbo,size,full,true))return false;
  auto pending=overlay::gSharedPhase.modelBackdrop;overlay::gSharedPhase.modelBackdrop.rect=full;camera::Matrix plane;screen_geometry::RasterPlaneAtDepth(gSP.viewport.vscale,gSP.viewport.vtrans,0,plane);std::array<camera::Matrix,2>planes;for(unsigned eye=0;eye<2;++eye)planes[eye]=camera::Multiply(gDirectProjection[eye],plane);DrawModelCard(planes);overlay::gSharedPhase.modelBackdrop=pending;
  if(gHudFramebuffer){GLfloat clear[4];glGetFloatv(GL_COLOR_CLEAR_VALUE,clear);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gHudFramebuffer);glDisable(GL_SCISSOR_TEST);glClearColor(0,0,0,0);glColorMask(1,1,1,1);glClear(GL_COLOR_BUFFER_BIT);glClearColor(clear[0],clear[1],clear[2],clear[3]);gDirectHudDraws=0;}
  gAutoMenuSerial=gDirectSerial;gAutoMenuColor=gDP.colorImage.address;
 }
 if(copy||gDP.colorImage.width!=VI.width)return false;
 overlay::gSharedPhase.World();overlay::gSharedPhase.geometry=true;
 if(route==1)return true;GLint program=0;glGetIntegerv(GL_CURRENT_PROGRAM,&program);DrawStereoWindow(program,draw,ndc,0,world,1.f);return true;
}
