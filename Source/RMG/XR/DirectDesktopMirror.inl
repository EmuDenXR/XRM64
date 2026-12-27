// App-owned mirror snapshots are copied while swapchain images are waited.
// Presentation below reads only these snapshots, after all runtime releases.
rmgxr::mirror::DesktopEyes directDesktopMirror;
void CaptureDirectDesktop(bool world,bool hudFresh){
 const int mode=g_liveDesktopDisplay.load(std::memory_order_relaxed);
 if(mode==0){directDesktopMirror.Invalidate();return;}
 world=world&&directOwnership[0]==2&&directOwnership[1]==2;
 hudFresh=hudFresh&&directHudOwnership==2;
 XrCompositionLayerQuad quad{XR_TYPE_COMPOSITION_LAYER_QUAD};
 if(hudFresh)hudFresh=PlaceDirectHud(quad);
 if(!world&&!hudFresh)return;
 if(hudFresh){
  const auto&views=directViewsValid?directViews:directLastViews;
  XrPosef identity{};identity.orientation.w=1;
  std::array<rmgxr::projection::Matrix,2> eye{};
  if(!rmgxr::projection::BuildNative(views,identity,1,eye))return;
  auto pose=rmgxr::projection::PoseMatrix(quad.pose);
  if(quad.space==viewSpace&&NativeCameraRequested()){
   XrPosef head{};if(!rmgxr::projection::HeadPose(views,head))return;
   pose=rmgxr::projection::Multiply(rmgxr::projection::PoseMatrix(head),pose);
  }
  rmgxr::projection::Matrix size{};size[0]=quad.size.width*.5f;size[5]=quad.size.height*.5f;size[10]=size[15]=1;
  const auto hudFromUnitQuad = rmgxr::projection::Multiply(pose,size);
  for(unsigned e=0;e<2;++e)directDesktopMirror.hudClip[e]=rmgxr::projection::Multiply(eye[e],hudFromUnitQuad);
 }
 GLint viewport[4]{};gl->glGetIntegerv(GL_VIEWPORT,viewport);
 directDesktopMirror.Capture(gl,world,directFbo,swapchainWidth,swapchainHeight,hudFresh,directHudFbo,hudSwapchainWidth,hudSwapchainHeight,directMenuActive,std::max(viewport[2],viewport[3]),directMrMode!=0,rmgxr::mixed_reality::ClearColor(directMrMode,directMrKeyRgb),mode);
}
void PresentDirectDesktop(){
 const int mode=g_liveDesktopDisplay.load(std::memory_order_relaxed);if(!mode)return;
 GLint viewport[4]{};gl->glGetIntegerv(GL_VIEWPORT,viewport);
 if(directDesktopMirror.Present(gl,mode,glContext->defaultFramebufferObject(),{viewport[0],viewport[1],viewport[2],viewport[3]})){
  static int last=-1;if(last!=mode){last=mode;LogInfo("0.99A DESKTOP-VR-MIRROR mode="+std::to_string(mode)+" owned eye snapshots + HUD; copied before release");}
 }
}
