// Explicit user rule only. Uses the existing runtime plane and metre basis.
template<class Draw> inline bool DrawHunterPlane(GLint program,Draw&&draw,bool ndc,unsigned route,const manual_draw::Parameters&rule,const std::array<camera::Matrix,2>*worldPlanes=nullptr){
 if(!Enabled()||!DirectEnabled()||!EnsureTargets()||!gExternalTargets||!gNativeCamera||!ClearTargetsIfNeeded()||!DirectProjectionReady(program))return false;
 if(!std::isfinite(gManualPlaneDistance)||!std::isfinite(gManualPlaneWidth)||gManualPlaneWidth<=0)return false;
 const auto source=raster_mapping::SourceToNdc(VI.width,VI.height,ndc);
 const bool background=rule.mode==RMGXR_HUNTER_RENDER_MANUAL_BACKGROUND;
 GLint depthFunction=0,scissor[4]{};GLfloat depthRange[2]{};glGetIntegerv(GL_DEPTH_FUNC,&depthFunction);glGetFloatv(GL_DEPTH_RANGE,depthRange);glGetIntegerv(GL_SCISSOR_BOX,scissor);
 {
  SkyGlState state;ResetStereoPass(program);
  glDisable(GL_CULL_FACE);glDisable(GL_STENCIL_TEST);glDisable(GL_SCISSOR_TEST);glDepthMask(GL_FALSE);
  for(unsigned i=5;i<SkyGlState::caps.size();++i)glDisable(SkyGlState::caps[i]);
  if(background){glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDepthRangef(1,1);}else glDisable(GL_DEPTH_TEST);
  SetIntegerUniform(program,uniform_locations::Slot::ScreenDepth,1);
  SetIntegerUniform(program,uniform_locations::Slot::DirectProjectionEnabled,1);
  glUniform4fv(UniformLocation(program,uniform_locations::Slot::DirectSourceToNdc),1,source.data());
  for(unsigned eye=0;eye<2;++eye){
   const auto plane=worldPlanes?(*worldPlanes)[eye]:manual_draw::RoomPlane(gDirectProjection[eye],rule,gManualPlaneWidth,gManualPlaneDistance);
   glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gEyeFramebuffers[gRenderBank][eye]);glViewport(0,0,kEyeWidth,kEyeHeight);
   glUniform4fv(UniformLocation(program,uniform_locations::Slot::DirectClipFromPlane),4,plane.data());draw();
  }
  ResetStereoPass(program);glDepthFunc(depthFunction);glDepthRangef(depthRange[0],depthRange[1]);
 }
 glScissor(scissor[0],scissor[1],scissor[2],scissor[3]);
 ++gDirectPairs;gFrameHasDraws=true;CompatibilityNative();
 if(route!=1)draw();return true;
}
