// Opt-in OpenXR source-camera stereo window, using the host's room-anchored
// world plane. No extra acquire/wait/targets/source draw or display-list replay.
template<class DrawFn>inline void DrawStereoWindow(GLint program,DrawFn&&draw,bool ndc,unsigned route,bool world,float depthOverride=-1){
 const auto original=[&]{if(route!=1)draw();};
 const GLint enabled=UniformLocation(program,uniform_locations::Slot::DirectProjectionEnabled),matrix=UniformLocation(program,uniform_locations::Slot::DirectClipFromPlane),mapping=UniformLocation(program,uniform_locations::Slot::DirectSourceToNdc),stereo=UniformLocation(program,uniform_locations::Slot::StereoWindow),scissor=UniformLocation(program,uniform_locations::Slot::StereoWindowScissor);
 if(enabled<0||matrix<0||mapping<0||stereo<0||scissor<0||!EnsureTargets()||!ClearTargetsIfNeeded()){original();return;}
 {
  SkyGlState state;glDisable(GL_SCISSOR_TEST);glDisable(GL_CULL_FACE);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
  ResetStereoPass(program);
  const auto source=raster_mapping::SourceToNdc(VI.width,VI.height,ndc);
  const auto clip=::rmgxr::stereo_window::Scissor(VI.width,two_d::LogicalHeight(VI.height),{float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)});
  glUniform4fv(mapping,1,source.data());glUniform4fv(scissor,1,clip.data());
  SetIntegerUniform(program,uniform_locations::Slot::DirectProjectionEnabled,1);SetIntegerUniform(program,uniform_locations::Slot::ScreenDepth,1);
  // The window writes source depth explicitly, so the original hardware
  // polygon offset is no longer part of that value. Keep N64 decals in
  // front of their coplanar surface using the combiner's source-space bias.
  const float decalBias=gDP.otherMode.depthCompare&&gDP.otherMode.depthMode==ZMODE_DEC?.003f:0.f;
  for(unsigned eye=0;eye<2;++eye){
   auto parameters=::rmgxr::stereo_window::Parameters(&gSP.matrix.projection[0][0],world,eye,depthOverride>=0 ? depthOverride : ::rmgxr::stereo_window::Strength());
   parameters[3]=decalBias;
   glUniform4fv(stereo,1,parameters.data());glUniform4fv(matrix,4,gDirectProjection[eye].data());
   glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gEyeFramebuffers[gRenderBank][eye]);glViewport(0,0,kEyeWidth,kEyeHeight);draw();
  }
  const float zero[4]{};glUniform4fv(stereo,1,zero);ResetStereoPass(program);
  ++gDirectPairs;gFrameHasDraws=true;gSeenStereoGeometryThisFrame=true;
 }
 original();
}

// This dispatch precedes every independent native camera/HUD/background route.
// A window consumes the actual source pass, never the synthetic expansion pass.
template<class DrawFn>inline bool DispatchStereoWindow(GLint program,DrawFn&&draw,bool ndc,unsigned route,bool mainTarget,bool copyPass,bool world){
 if(!::rmgxr::stereo_window::Enabled()||!Enabled()||!DirectEnabled())return false;
 if(route==1)return true;
 // Only 16/32-bit colour images can be displayed by the VI. Tooie
 // renders a VI-width 8-bit mask, including a white clear, then samples
 // it back on the main image. Keep its producer on the source FBO.
 const bool displayable=gDP.colorImage.size==G_IM_SIZ_16b||gDP.colorImage.size==G_IM_SIZ_32b;
 if(mainTarget&&displayable&&!copyPass)DrawStereoWindow(program,draw,ndc,0,world);
 else draw();
 return true;
}
