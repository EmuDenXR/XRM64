 // Called only AFTER EnsureTargets(true) obtains the current acquired/waited
 // HUD image. Never clear a prior released image or acquire an image here.
 inline void ResetSourceEpochHud(){
  if(!::rmgxr::source_epoch::current.NeedsHud(gDirectSerial))return;
  GLint saved=0;GLfloat color[4]{};GLboolean mask[4]{},depthMask=GL_TRUE;
#if defined(OS_WINDOWS) && !defined(EGL)
  // The owning WGL render thread already has a current context here.
  // Desktop GL 1.1 clear depth is available even without glClearDepthf.
  GLdouble depth=1;
  glGetDoublev(GL_DEPTH_CLEAR_VALUE,&depth);
  const auto setDepth=[](GLdouble value){glClearDepth(value);};
#else
  // Keep the existing float entry for EGL/GLES (no desktop GL entry).
  GLfloat depth=1;
  glGetFloatv(GL_DEPTH_CLEAR_VALUE,&depth);
  const auto setDepth=[](GLfloat value){glClearDepthf(value);};
#endif
  glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&saved);glGetFloatv(GL_COLOR_CLEAR_VALUE,color);
  glGetBooleanv(GL_COLOR_WRITEMASK,mask);glGetBooleanv(GL_DEPTH_WRITEMASK,&depthMask);
  const bool scissor=glIsEnabled(GL_SCISSOR_TEST);
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gHudFramebuffer);glDisable(GL_SCISSOR_TEST);
  ptrColorMaski(0,GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glDepthMask(GL_TRUE);glClearColor(0,0,0,0);setDepth(1);
  glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
  glClearColor(color[0],color[1],color[2],color[3]);setDepth(depth);glDepthMask(depthMask);
  ptrColorMaski(0,mask[0],mask[1],mask[2],mask[3]);if(scissor)glEnable(GL_SCISSOR_TEST);
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER,saved);::rmgxr::source_epoch::current.HudCleared(gDirectSerial);
 }
