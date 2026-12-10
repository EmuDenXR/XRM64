// Capture-only comparison of original framebuffer and transparent HUD. No
// extra source draw, runtime routing change or normal-playback pixel readback.
inline void ProbeHudPixels(unsigned stage,int program,bool ndc){
 static unsigned captured=0,sample=0;static std::uint32_t frame=0;
 const auto*ticket=::rmgxr::inspector::CurrentRoute();if(!ticket)return;
 const char*directory=std::getenv("RMG_XR_HUD_PIXEL_DIAGNOSTICS");if(!directory||!*directory)return;
 if(stage==0){
  sample=0;
  const char*scene=std::getenv("RMG_XR_HUD_PIXEL_SCENE");
  const bool quarterScene=scene&&scene[0]=='1';
  const bool eligible=quarterScene?::rmgxr::hud_interleave::QuarterPixelCamera(&gSP.matrix.projection[0][0],VI.width,VI.height):gSP.geometryMode==0;
  if(captured>=2||ndc||!eligible||!overlay::SharedCandidate()||!overlay::GenericUiTarget())return;
  sample=++captured;frame=ticket->Frame();
 }
 if(!sample||ticket->Frame()!=frame)return;
 GLint target=0,viewport[4]{},scissor[4]{},src=0,dst=0,srcAlpha=0,dstAlpha=0;
 glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);glGetIntegerv(GL_VIEWPORT,viewport);glGetIntegerv(GL_SCISSOR_BOX,scissor);
 if(stage==0){
  glGetIntegerv(GL_BLEND_SRC_RGB,&src);glGetIntegerv(GL_BLEND_DST_RGB,&dst);glGetIntegerv(GL_BLEND_SRC_ALPHA,&srcAlpha);glGetIntegerv(GL_BLEND_DST_ALPHA,&dstAlpha);
  LOG(LOG_MINIMAL,"1.04D HUD-PIXEL frame=%u sample=%u program=%d FBO=%d viewport=[%d %d %d %d] scissor=[%d %d %d %d] enabled=%u blend=%u factors=[%d %d %d %d] image=%x mode=%llx mux=%llx",frame,sample,program,target,viewport[0],viewport[1],viewport[2],viewport[3],scissor[0],scissor[1],scissor[2],scissor[3],unsigned(glIsEnabled(GL_SCISSOR_TEST)),unsigned(glIsEnabled(GL_BLEND)),src,dst,srcAlpha,dstAlpha,gDP.textureImage.address,static_cast<unsigned long long>(gDP.otherMode._u64),static_cast<unsigned long long>(gDP.combine.mux));
 }
 const char*tag=stage==0?"hud-source-before":stage==1?"hud-layer-after":stage==3?"scene-left-eye":"hud-source-after";
 const unsigned width=unsigned(std::max(0,viewport[0]+viewport[2])),height=unsigned(std::max(0,viewport[1]+viewport[3]));
 DumpEnvironmentCanvasTarget(tag,GLuint(target),width,height,sample,directory);
 if(stage==2)sample=0;
}
inline const bool gHudPixelProbeRegistered=[](){::rmgxr::hud_interleave::pixelProbe=ProbeHudPixels;return true;}();
