// Owned stereo targets, no runtime/session/wait/acquire/release calls.
bool standaloneSbs=false;
unsigned standaloneCameraMode=0;
std::array<GLuint,3> standaloneTextures{};
rmgxr::mirror::Rect StandaloneOutputRect(){
 GLint viewport[4]{};gl->glGetIntegerv(GL_VIEWPORT,viewport);
 // The game's last GL viewport can be an inset render area. The SBS split
 // belongs to the complete drawable surface seen by the desktop viewer.
 if(window&&window->width()>0&&window->height()>0)return {0,0,int(std::lround(window->width()*window->devicePixelRatio())),int(std::lround(window->height()*window->devicePixelRatio()))};
 return {viewport[0],viewport[1],viewport[2],viewport[3]};
}
bool AllocateStandalone(){
 if(standaloneTextures[0])return true;
 GLint read=0,draw=0,texture=0,renderbuffer=0,unpack=0;
 gl->glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);gl->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&draw);gl->glGetIntegerv(GL_TEXTURE_BINDING_2D,&texture);gl->glGetIntegerv(GL_RENDERBUFFER_BINDING,&renderbuffer);gl->glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,&unpack);gl->glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
 swapchainWidth=hudSwapchainWidth=1280;swapchainHeight=hudSwapchainHeight=960;
 gl->glGenTextures(3,standaloneTextures.data());gl->glGenFramebuffers(2,directFbo.data());gl->glGenRenderbuffers(2,directDepth.data());gl->glGenFramebuffers(1,&directHudFbo);gl->glGenRenderbuffers(1,&directHudDepth);
 bool good=true;
 for(unsigned i=0;i<3;++i){const GLuint fb=i<2?directFbo[i]:directHudFbo,rb=i<2?directDepth[i]:directHudDepth;
  gl->glBindTexture(GL_TEXTURE_2D,standaloneTextures[i]);gl->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1280,960,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);gl->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);gl->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fb);gl->glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,standaloneTextures[i],0);gl->glBindRenderbuffer(GL_RENDERBUFFER,rb);gl->glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH24_STENCIL8,1280,960);gl->glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,rb);good=good&&fb&&rb&&standaloneTextures[i]&&gl->glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
 }
 gl->glBindFramebuffer(GL_READ_FRAMEBUFFER,read);gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw);gl->glBindTexture(GL_TEXTURE_2D,texture);gl->glBindRenderbuffer(GL_RENDERBUFFER,renderbuffer);gl->glBindBuffer(GL_PIXEL_UNPACK_BUFFER,unpack);
 return good;
}
bool BeginStandalone(RMGXRDirectEyeFrame*out){
 if(!initialized||directFatal||GetCurrentThreadId()!=directThread||QOpenGLContext::currentContext()!=glContext)return false;
 if(out&&(out->size!=sizeof(*out)||out->version!=RMGXR_DIRECT_EYE_ABI))return false;
 if(!directBegun){
  SyncStereoWindowPresentation();
  // Share the selected camera across both eyes and all metadata queries.
  const int selectedCamera=g_liveGameCameraLock.load();
  standaloneCameraMode=unsigned(directStereoWindow?rmgxr::tabletop::CameraLock(selectedCamera):selectedCamera);
  if(!AllocateStandalone()){directFatal=true;return false;}
  if(!rmgxr::sbs::Views(g_liveSbsDepth.load(std::memory_order_relaxed),g_liveSbsConvergence.load(std::memory_order_relaxed),directViews))return false;
  XrPosef origin{};origin.orientation.w=1;
  const auto placement=rmgxr::projection::ClampWorld({g_liveWorldScale.load(std::memory_order_relaxed),g_liveWorldX.load(std::memory_order_relaxed),g_liveWorldY.load(std::memory_order_relaxed),g_liveWorldDepth.load(std::memory_order_relaxed),g_liveWorldYaw.load(),g_liveWorldPitch.load(),g_liveWorldRoll.load()});
  if(!rmgxr::projection::BuildNative(directViews,rmgxr::projection::PlaceWorld(origin,placement),NativeUnitsPerMeter(),directNativeProjection,placement.scale))return false;
  for(auto&m:directPlaneProjection){m={};m[0]=m[5]=m[10]=m[15]=1;}
  directBegun=directReady=directViewsValid=directNativeFrame=true;directHudReady=false;directHeadPositionGame={};++directSerial;
 }
 if(!out)return true;
 if(out->requestHud&&!directHudReady){
  GLint fbo=0;GLfloat color[4]{},z=1;GLboolean mask[4]{},depthMask=1;gl->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&fbo);gl->glGetFloatv(GL_COLOR_CLEAR_VALUE,color);gl->glGetFloatv(GL_DEPTH_CLEAR_VALUE,&z);gl->glGetBooleanv(GL_COLOR_WRITEMASK,mask);gl->glGetBooleanv(GL_DEPTH_WRITEMASK,&depthMask);const bool scissor=gl->glIsEnabled(GL_SCISSOR_TEST);
  gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,directHudFbo);gl->glDisable(GL_SCISSOR_TEST);gl->glColorMask(1,1,1,1);gl->glDepthMask(1);gl->glClearColor(0,0,0,0);gl->glClearDepthf(1);gl->glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo);gl->glClearColor(color[0],color[1],color[2],color[3]);gl->glClearDepthf(z);gl->glColorMask(mask[0],mask[1],mask[2],mask[3]);gl->glDepthMask(depthMask);if(scissor)gl->glEnable(GL_SCISSOR_TEST);directHudReady=true;
 }
 out->manualPlaneWidth=0;out->manualGameUnitsPerMetre=0;
 out->gameCameraLock=standaloneCameraMode;out->serial=directSerial;out->width=swapchainWidth;out->height=swapchainHeight;out->nativeCamera=1;
 for(unsigned e=0;e<2;++e){out->framebuffer[e]=directFbo[e];std::copy(directPlaneProjection[e].begin(),directPlaneProjection[e].end(),out->clipFromPlane[e]);std::copy(directNativeProjection[e].begin(),directNativeProjection[e].end(),out->clipFromGameView[e]);}
 out->hudFramebuffer=out->requestHud?directHudFbo:0;out->hudWidth=hudSwapchainWidth;out->hudHeight=hudSwapchainHeight;
 return true;
}
bool PresentStandalone(GLuint destination,rmgxr::mirror::Rect output){
 bool presented=directDesktopMirror.Present(gl,3,destination,output,true,g_liveSbsSize.load(std::memory_order_relaxed));
 if(!presented){
  // Duplicate the current completed desktop image only until a real pair exists.
  // Never expose a single full-width image during a stereo presentation gap.
  for(auto&m:directDesktopMirror.hudClip){m={};m[0]=m[5]=m[10]=m[15]=1;}
  if(directDesktopMirror.Capture(gl,false,directFbo,output.w,output.h,true,destination,output.w,output.h,true,std::max(output.w,output.h)))
   presented=directDesktopMirror.Present(gl,3,destination,output,true,g_liveSbsSize.load(std::memory_order_relaxed));
 }
 return presented;
}
bool RenderStandalone(){
 if(!initialized||directFatal)return false;
 const int presentation=directMenuQuery?directMenuQuery():0;directMenuActive=presentation!=0;
 const bool menu=directMenuActive&&CopyDirectMenu();
 std::uint64_t serial=0,pairs=0,hudDraws=0;const bool stats=directBegun&&directGetStats&&directGetStats(&serial,&pairs,&hudDraws)&&serial==directSerial;
 const bool world=stats&&pairs>0&&!menu;
 const bool hud=directHudReady&&(menu||(stats&&hudDraws>0));
 GLint viewport[4]{};gl->glGetIntegerv(GL_VIEWPORT,viewport);
 if(world||hud){
  for(auto&m:directDesktopMirror.hudClip){m={};m[0]=m[5]=m[10]=m[15]=1;}
  directDesktopMirror.Capture(gl,world,directFbo,swapchainWidth,swapchainHeight,hud,directHudFbo,hudSwapchainWidth,hudSwapchainHeight,menu,std::max(viewport[2],viewport[3]));
 }
 const bool presented=PresentStandalone(glContext->defaultFramebufferObject(),StandaloneOutputRect());
 if(presented){static unsigned notes=0;if(notes++<3)LogInfo("1.00B STANDALONE-SBS serial="+std::to_string(directSerial)+" pairs="+std::to_string(pairs)+"; fixed per-half centers, drawable-size output");}
 directBegun=directReady=directHudReady=false;return true;
}
void DestroyStandalone(){if(gl&&standaloneTextures[0])gl->glDeleteTextures(3,standaloneTextures.data());standaloneTextures={};standaloneSbs=false;}
