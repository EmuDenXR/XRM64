// The post-model black intensity mask belongs to this same cleared preview,
// not to an independent HUD. Keep its original shader/UV/alpha and source draw.
template<class Draw>inline bool DrawModelMask(GLint program,Draw&&draw,bool ndc,unsigned route){
 auto&stage=gModelMaskStage;const auto&pending=overlay::gSharedPhase.modelBackdrop;
 if(ndc||route||!stage.valid||stage.serial!=gDirectSerial||stage.color!=gDP.colorImage.address||(!pending.mask&&!(pending.border&&stage.masked)))return false;
 for(unsigned k=0;k<16;++k)if(std::abs(stage.projection[k]-(&gSP.matrix.projection[0][0])[k])>.00001f)return false;
 const GLint enabled=glGetUniformLocation(program,"uRMGXRNativeCameraEnabled"),matrix=glGetUniformLocation(program,"uRMGXRNativeClipFromGameClip");if(enabled<0||matrix<0)return false;
 if(!EnsureTargets()||!ClearTargetsIfNeeded())return false;
 GLint blend[4]{};glGetIntegerv(GL_BLEND_SRC_RGB,&blend[0]);glGetIntegerv(GL_BLEND_DST_RGB,&blend[1]);glGetIntegerv(GL_BLEND_SRC_ALPHA,&blend[2]);glGetIntegerv(GL_BLEND_DST_ALPHA,&blend[3]);
 const GLint alpha=glGetUniformLocation(program,"uRMGXRHudPass");
 {SkyGlState saved;ResetStereoPass(program);glEnable(GL_BLEND);glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);if(alpha>=0)glUniform1i(alpha,1);glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_SCISSOR_TEST);glDisable(GL_STENCIL_TEST);glDepthMask(GL_FALSE);for(unsigned k=5;k<SkyGlState::caps.size();++k)glDisable(SkyGlState::caps[k]);
  SetIntegerUniform(program,uniform_locations::Slot::DirectProjectionEnabled,1);SetIntegerUniform(program,uniform_locations::Slot::NativeCameraEnabled,1);
  for(unsigned eye=0;eye<2;++eye){const auto&plane=stage.planes[eye];glUniform4fv(matrix,4,plane.data());glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gEyeFramebuffers[gRenderBank][eye]);glViewport(0,0,kEyeWidth,kEyeHeight);draw();}
  ResetStereoPass(program);if(alpha>=0)glUniform1i(alpha,0);glBlendFuncSeparate(blend[0],blend[1],blend[2],blend[3]);
 }
 draw();stage.masked=true;++gDirectPairs;gFrameHasDraws=true;
 static unsigned notes=0;if(notes++<6)LOG(LOG_MINIMAL,"1.20F MODEL-MASK: original live alpha mask/border follows model stage; original size, source unchanged");return true;
}
