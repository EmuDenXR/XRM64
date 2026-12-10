// A verified full opaque MAIN color FILL starts a new source image. VI
// presentation is not a reliable boundary: several game tasks can cross it.
inline bool BeginSourceEpoch(){
 if(!::rmgxr::source_epoch::Enabled()||!DirectEnabled()||!Enabled()||!SourceEpochSupported()||!EnsureTargets())return false;
 // Complete the retained source before the verified next full clear can
 // erase its world/HUD. The host keeps the original acquired pose and pair.
 if(SourceCompletionEnabled()&&gSourceCompletion.BeforeClear()){
  SkyGlState state;GLint read=0;glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);
  PublishFrame(true);
  const int completed=gCompleteSourceFrame(gSourceCompletionUser);
  glBindFramebuffer(GL_READ_FRAMEBUFFER,GLuint(read));
  static unsigned notes=0;if(notes++<16)LOG(LOG_MINIMAL,"1.15Q SOURCE-COMPLETE boundary committed=%u",unsigned(completed));
  if(!completed||!EnsureTargets())return false;
 }
 if(SourceCompletionEnabled())gSourceCompletion.Begin(gDP.colorImage.address);
 const bool replacing=gDirectPairs!=0||gDirectHudDraws!=0;
 ::rmgxr::source_epoch::current.Begin(gDirectSerial,gDirectHudDraws!=0);
 overlay::gSharedCanvas.EndFrame(overlay::gSharedPhase.world);overlay::gSharedPhase.Reset();overlay::gSharedPhase.encodedMenu.Begin();
 ::rmgxr::frame_base::current.Reset();
 gDirectPairs=gDirectHudDraws=0;gCompatibilityDraws=gCompatibilityNative=0;
 gClearPending=true;gFrameHasDraws=false;gSeenStereoGeometryThisFrame=false;
 if(replacing)LOG(LOG_MINIMAL,"0.95A SOURCE-EPOCH serial=%llu generation=%llu replaced prior partial source; paired clear pending; HUD reset=%u",
  static_cast<unsigned long long>(gDirectSerial),static_cast<unsigned long long>(::rmgxr::source_epoch::current.generation),unsigned(::rmgxr::source_epoch::current.hudPending));
 return true;
}
