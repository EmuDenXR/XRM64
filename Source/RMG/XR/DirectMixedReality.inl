// MR world and floating-screen use normal opaque projection with explicit
// keyed empty pixels. Quest Virtual Desktop performs the room passthrough.
bool FillMixedRealityBackdrop(){
 if(!directMrMode||!directState.shouldRender)return false;
 RMGXRDirectEyeFrame target;if(!BeginDirectFrame(&target)||!directReady)return false;
 GLint fbo=0;GLfloat color[4]{};GLboolean mask[4]{};gl->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&fbo);gl->glGetFloatv(GL_COLOR_CLEAR_VALUE,color);gl->glGetBooleanv(GL_COLOR_WRITEMASK,mask);const bool scissor=gl->glIsEnabled(GL_SCISSOR_TEST);
 const auto key=rmgxr::mixed_reality::ClearColor(directMrMode,directMrKeyRgb);
 const bool srgb=gl->glIsEnabled(GL_FRAMEBUFFER_SRGB);
 if(srgb)gl->glDisable(GL_FRAMEBUFFER_SRGB);
 gl->glDisable(GL_SCISSOR_TEST);gl->glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);gl->glClearColor(key[0],key[1],key[2],key[3]);
 for(unsigned eye=0;eye<2;++eye){gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,directFbo[eye]);gl->glClear(GL_COLOR_BUFFER_BIT);}
 if(srgb)gl->glEnable(GL_FRAMEBUFFER_SRGB);
 gl->glClearColor(color[0],color[1],color[2],color[3]);gl->glColorMask(mask[0],mask[1],mask[2],mask[3]);if(scissor)gl->glEnable(GL_SCISSOR_TEST);else gl->glDisable(GL_SCISSOR_TEST);gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo);
 directMrBackdrop=true;return true;
}
