// Included by QuestApp.cpp. All runtime/GL ownership stays on android_main.
static bool nativeStereo=true,stereoBegun=false,stereoViewsValid=false,anchorValid=false;
static XrFrameState stereoState{XR_TYPE_FRAME_STATE};
static std::array<XrView,2> stereoViews{{{XR_TYPE_VIEW},{XR_TYPE_VIEW}}},lastViews;
static XrPosef nativeAnchor{};
static std::array<rmgxr::projection::Matrix,2> nativeMatrices,planeMatrices,backgroundMatrices;
static XrSwapchain eyeChains[2]{XR_NULL_HANDLE,XR_NULL_HANDLE};
static std::vector<XrSwapchainImageOpenGLESKHR> eyeImages[2];
static GLuint eyeFbo[2]{},eyeDepth[2]{},hudFbo=0,hudColor=0,hudDepth=0;
static unsigned eyeOwnership[2]{},eyeWidth=1024,eyeHeight=1024;
static bool hudRequested=false,lastWorld=false,lastHud=false,lastMenu=false;
static uint64_t stereoSerial=0;
static RMGXRSetDirectEyeBridge setBridge=nullptr;
static RMGXRGetDirectEyeStats getStats=nullptr;
static int(*getMenu)()=nullptr;
static void stereoCreate(XrSystemId sys,int64_t format){
 uint32_t count=0;XR(xrEnumerateViewConfigurationViews(instance,sys,XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,0,&count,nullptr));
 if(count!=2)throw std::runtime_error("Stereo view count");
 std::array<XrViewConfigurationView,2> v{{{XR_TYPE_VIEW_CONFIGURATION_VIEW},{XR_TYPE_VIEW_CONFIGURATION_VIEW}}};
 XR(xrEnumerateViewConfigurationViews(instance,sys,XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,2,&count,v.data()));
 eyeWidth=std::min(1024u,std::min(v[0].recommendedImageRectWidth,v[1].recommendedImageRectWidth));
 eyeHeight=std::min(1024u,std::min(v[0].recommendedImageRectHeight,v[1].recommendedImageRectHeight));
 glGenFramebuffers(2,eyeFbo);glGenRenderbuffers(2,eyeDepth);
 for(unsigned e=0;e<2;++e){
  XrSwapchainCreateInfo c{XR_TYPE_SWAPCHAIN_CREATE_INFO};c.usageFlags=XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT|XR_SWAPCHAIN_USAGE_SAMPLED_BIT;c.format=format;c.sampleCount=1;c.width=eyeWidth;c.height=eyeHeight;c.faceCount=c.arraySize=c.mipCount=1;
  XR(xrCreateSwapchain(session,&c,&eyeChains[e]));uint32_t n;XR(xrEnumerateSwapchainImages(eyeChains[e],0,&n,nullptr));eyeImages[e].resize(n,{XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_ES_KHR});XR(xrEnumerateSwapchainImages(eyeChains[e],n,&n,reinterpret_cast<XrSwapchainImageBaseHeader*>(eyeImages[e].data())));
  glBindRenderbuffer(GL_RENDERBUFFER,eyeDepth[e]);glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH24_STENCIL8,eyeWidth,eyeHeight);
 }
 GLint saved;glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&saved);
 glGenFramebuffers(1,&hudFbo);glGenTextures(1,&hudColor);glGenRenderbuffers(1,&hudDepth);
 glBindTexture(GL_TEXTURE_2D,hudColor);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,640,480,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glBindRenderbuffer(GL_RENDERBUFFER,hudDepth);glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH24_STENCIL8,640,480);
 glBindFramebuffer(GL_DRAW_FRAMEBUFFER,hudFbo);glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,hudColor,0);glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,hudDepth);
 if(glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)throw std::runtime_error("HUD FBO");glBindFramebuffer(GL_DRAW_FRAMEBUFFER,saved);
 LOG("STEREO_TARGETS %ux%u per eye; independent HUD; same-tick ABI=%x",eyeWidth,eyeHeight,RMGXR_DIRECT_EYE_ABI);
}
static bool stereoStart(){
 if(stereoBegun)return stereoViewsValid;
 if(eglGetCurrentContext()!=context)throw std::runtime_error("Direct callback wrong GL owner");
 pump();if(!running||quitting)return false;
 input();XrFrameWaitInfo w{XR_TYPE_FRAME_WAIT_INFO};stereoState={XR_TYPE_FRAME_STATE};XR(xrWaitFrame(session,&w,&stereoState));XrFrameBeginInfo b{XR_TYPE_FRAME_BEGIN_INFO};XR(xrBeginFrame(session,&b));
 stereoBegun=true;stereoViewsValid=false;hudRequested=false;++stereoSerial;
 if(!stereoState.shouldRender)return false;
 XrViewLocateInfo loc{XR_TYPE_VIEW_LOCATE_INFO};loc.viewConfigurationType=XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;loc.displayTime=stereoState.predictedDisplayTime;loc.space=space;
 XrViewState vs{XR_TYPE_VIEW_STATE};uint32_t n=0;XR(xrLocateViews(session,&loc,&vs,2,&n,stereoViews.data()));
 const auto valid=XR_VIEW_STATE_POSITION_VALID_BIT|XR_VIEW_STATE_ORIENTATION_VALID_BIT;
 if(n!=2||(vs.viewStateFlags&valid)!=valid)return false;
 if(!anchorValid)anchorValid=rmgxr::projection::HeadPose(stereoViews,nativeAnchor);
 if(!anchorValid||!rmgxr::projection::BuildNative(stereoViews,nativeAnchor,100,nativeMatrices)||!rmgxr::projection::BuildAnchoredPlane(stereoViews,nativeAnchor,2,2.5f,planeMatrices)||!rmgxr::projection::BuildScreenPlane(stereoViews,nativeAnchor,32,24,20,0,0,backgroundMatrices))return false;
 stereoViewsValid=true;return true;
}
static int stereoBegin(void*,RMGXRDirectEyeFrame* out){
 try{
  if(!out||out->size!=sizeof(*out)||out->version!=RMGXR_DIRECT_EYE_ABI||!stereoStart())return 0;
  out->serial=stereoSerial;out->mixedRealityMode=0;out->gameCameraLock=0;
  if(out->requestStateOnly)return 1;
  if(out->requestHud){hudRequested=true;out->hudFramebuffer=hudFbo;out->hudWidth=640;out->hudHeight=480;}
  else if(!eyeOwnership[0]&&!eyeOwnership[1]){
   GLint saved=0;glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&saved);
   for(unsigned e=0;e<2;++e){
    uint32_t i;XrSwapchainImageAcquireInfo a{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};XR(xrAcquireSwapchainImage(eyeChains[e],&a,&i));eyeOwnership[e]=1;
    XrSwapchainImageWaitInfo w{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};w.timeout=XR_INFINITE_DURATION;XR(xrWaitSwapchainImage(eyeChains[e],&w));eyeOwnership[e]=2;
    if(i>=eyeImages[e].size())throw std::runtime_error("Swapchain index");
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,eyeFbo[e]);glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,eyeImages[e][i].image,0);glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,eyeDepth[e]);
    if(glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)throw std::runtime_error("Eye framebuffer");
   }
   glBindFramebuffer(GL_DRAW_FRAMEBUFFER,saved);
  }
  if(!out->requestHud&&(eyeOwnership[0]!=2||eyeOwnership[1]!=2))return 0;
  out->framebuffer[0]=eyeFbo[0];out->framebuffer[1]=eyeFbo[1];out->width=eyeWidth;out->height=eyeHeight;out->nativeCamera=1;out->backgroundScreen=1;out->backgroundCopies=0;out->backgroundParallax=1;
  for(unsigned e=0;e<2;++e){std::copy(nativeMatrices[e].begin(),nativeMatrices[e].end(),out->clipFromGameView[e]);std::copy(planeMatrices[e].begin(),planeMatrices[e].end(),out->clipFromPlane[e]);std::copy(backgroundMatrices[e].begin(),backgroundMatrices[e].end(),out->clipFromBackground[e]);}
  XrPosef head{};if(rmgxr::projection::HeadPose(stereoViews,head)){auto m=rmgxr::projection::Multiply(rmgxr::projection::InversePose(nativeAnchor),rmgxr::projection::PoseMatrix(head));for(unsigned i=0;i<3;++i)out->headPositionGame[i]=m[12+i]*100;}
  return 1;
 }catch(const std::exception&e){LOG("STEREO_BEGIN_ERROR %s",e.what());quitting=true;if(executing)CoreDoCommand(M64CMD_STOP,0,nullptr);return 0;}
}
static void copyQuad(GLuint source){
 uint32_t i;XrSwapchainImageAcquireInfo a{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};XR(xrAcquireSwapchainImage(swapchain,&a,&i));XrSwapchainImageWaitInfo w{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};w.timeout=XR_INFINITE_DURATION;XR(xrWaitSwapchainImage(swapchain,&w));
 GLint read,draw;glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&draw);bool scissor=glIsEnabled(GL_SCISSOR_TEST);glDisable(GL_SCISSOR_TEST);
 glBindFramebuffer(GL_READ_FRAMEBUFFER,source);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,xrFbo);glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,images[i].image,0);
 if(glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)throw std::runtime_error("Quad framebuffer");
 glBlitFramebuffer(0,0,source==gameFbo?gameWidth:640,source==gameFbo?gameHeight:480,0,0,640,480,GL_COLOR_BUFFER_BIT,GL_LINEAR);
 glBindFramebuffer(GL_READ_FRAMEBUFFER,read);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw);if(scissor)glEnable(GL_SCISSOR_TEST);glFlush();XrSwapchainImageReleaseInfo r{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};XR(xrReleaseSwapchainImage(swapchain,&r));
}
static void stereoPresent(){
 while(!stereoBegun&&!running&&!quitting){pump();usleep(10000);}
 if(quitting&&!stereoBegun)return;
 if(!stereoBegun)stereoStart();if(!stereoBegun)return;
 uint64_t serial=0,pairs=0,hud=0;bool stats=getStats&&getStats(&serial,&pairs,&hud)&&serial==stereoSerial;
 bool menu=getMenu&&getMenu()!=0;bool fresh=stats&&pairs>0&&eyeOwnership[0]==2&&eyeOwnership[1]==2;
 bool freshHud=stats&&hud>0&&hudRequested;
 if(capturePending){
  int policy[4]{-1,-1,-1,-1};if(capturePolicy)capturePolicy(policy);
  std::ofstream meta(captureDirectory+"/frame.json");meta<<"{\"serial\":"<<stereoSerial<<",\"pairs\":"<<pairs<<",\"hudDraws\":"<<hud<<",\"hudRequested\":"<<hudRequested<<",\"worldFresh\":"<<fresh<<",\"menu\":"<<menu<<",\"sourceFbo\":"<<gameFbo<<",\"hudFbo\":"<<hudFbo<<",\"eyeFbo\":["<<eyeFbo[0]<<','<<eyeFbo[1]<<"],\"policy\":["<<policy[0]<<','<<policy[1]<<','<<policy[2]<<','<<policy[3]<<"]}";
  captureTarget("source",gameFbo,gameWidth,gameHeight);if(hudRequested)captureTarget("hud",hudFbo,640,480);
  if(eyeOwnership[0]==2)captureTarget("left",eyeFbo[0],eyeWidth,eyeHeight);if(eyeOwnership[1]==2)captureTarget("right",eyeFbo[1],eyeWidth,eyeHeight);
  if(captureEnd)captureEnd();capturePending=false;LOG("CAPTURE_DONE dir=%s blend=%d hwlight=%d shaderstore=%d depthmode=%d",captureDirectory.c_str(),policy[0],policy[1],policy[2],policy[3]);
 }
 const bool canRender=stereoState.shouldRender&&stereoViewsValid;
 const bool acquired=eyeOwnership[0]||eyeOwnership[1];glFlush();
 for(unsigned e=0;e<2;++e)if(eyeOwnership[e]){if(eyeOwnership[e]==1){XrSwapchainImageWaitInfo w{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};w.timeout=XR_INFINITE_DURATION;XR(xrWaitSwapchainImage(eyeChains[e],&w));}XrSwapchainImageReleaseInfo r{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};XR(xrReleaseSwapchainImage(eyeChains[e],&r));eyeOwnership[e]=0;}
 if(fresh){lastViews=stereoViews;lastWorld=!menu;}
 else if(acquired)lastWorld=false; // Newly released unwritten images invalidate the prior pair.
 if(menu&&canRender){copyQuad(gameFbo);lastHud=true;lastWorld=false;lastMenu=true;}
 else if(freshHud&&canRender){copyQuad(hudFbo);lastHud=true;lastMenu=false;}
 else if(fresh||hudRequested){lastHud=false;lastMenu=false;}
 std::array<XrCompositionLayerProjectionView,2> pv{{{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW},{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}}};
 XrCompositionLayerProjection world{XR_TYPE_COMPOSITION_LAYER_PROJECTION};world.space=space;world.viewCount=2;world.views=pv.data();
 for(unsigned e=0;e<2;++e){pv[e].pose=lastViews[e].pose;pv[e].fov=lastViews[e].fov;pv[e].subImage.swapchain=eyeChains[e];pv[e].subImage.imageRect.extent={int32_t(eyeWidth),int32_t(eyeHeight)};}
 XrCompositionLayerQuad q{XR_TYPE_COMPOSITION_LAYER_QUAD};q.space=space;q.eyeVisibility=XR_EYE_VISIBILITY_BOTH;q.subImage.swapchain=swapchain;q.subImage.imageRect.extent={640,480};
 q.pose=nativeAnchor;auto m=rmgxr::projection::PoseMatrix(nativeAnchor);q.pose.position.x-=m[8]*2.5f;q.pose.position.y-=m[9]*2.5f;q.pose.position.z-=m[10]*2.5f;q.size={2,1.5f};q.layerFlags=lastMenu?0:XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT;
 const XrCompositionLayerBaseHeader* layers[2]{};uint32_t count=0;
 if(canRender){if(lastWorld)layers[count++]=reinterpret_cast<XrCompositionLayerBaseHeader*>(&world);if(lastHud)layers[count++]=reinterpret_cast<XrCompositionLayerBaseHeader*>(&q);}
 XrFrameEndInfo end{XR_TYPE_FRAME_END_INFO};end.displayTime=stereoState.predictedDisplayTime;end.environmentBlendMode=XR_ENVIRONMENT_BLEND_MODE_OPAQUE;end.layerCount=count;end.layers=layers;XR(xrEndFrame(session,&end));stereoBegun=false;
 if(++frames<=3||frames%120==0)LOG("NATIVE_PRESENT serial=%llu pairs=%llu hud=%llu world=%d menu=%d same_tick=1",(unsigned long long)stereoSerial,(unsigned long long)pairs,(unsigned long long)hud,lastWorld,lastMenu);
 pump();
}
static void stereoDestroy(){
 if(setBridge)setBridge(RMGXR_DIRECT_EYE_ABI,nullptr,nullptr);
 if(stereoBegun){glFlush();for(unsigned e=0;e<2;++e)if(eyeOwnership[e]){if(eyeOwnership[e]==1){XrSwapchainImageWaitInfo w{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};w.timeout=XR_INFINITE_DURATION;xrWaitSwapchainImage(eyeChains[e],&w);}XrSwapchainImageReleaseInfo r{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};xrReleaseSwapchainImage(eyeChains[e],&r);eyeOwnership[e]=0;}XrFrameEndInfo end{XR_TYPE_FRAME_END_INFO};end.displayTime=stereoState.predictedDisplayTime;end.environmentBlendMode=XR_ENVIRONMENT_BLEND_MODE_OPAQUE;xrEndFrame(session,&end);stereoBegun=false;}
 for(auto chain:eyeChains)if(chain)xrDestroySwapchain(chain);
 glDeleteFramebuffers(2,eyeFbo);glDeleteRenderbuffers(2,eyeDepth);if(hudFbo)glDeleteFramebuffers(1,&hudFbo);if(hudDepth)glDeleteRenderbuffers(1,&hudDepth);if(hudColor)glDeleteTextures(1,&hudColor);
}
