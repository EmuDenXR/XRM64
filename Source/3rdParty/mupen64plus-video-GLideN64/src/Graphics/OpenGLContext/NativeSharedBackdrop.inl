#include "NativeSkySurround.inl"
#include "RMGXRHudInterleave.h"
#include "RMGXRBackdropScreen.h"
#include "RMGXRTelephotoFit.h"
// Draw each original live tile directly into both eyes. No merged background,
// texture dump, cached callbacks, game memory lookup or display-list replay.
// Proven horizontal SHADE bands use the same callbacks with ray-evaluated color.
template<class DrawFn>inline void DrawSharedBackdrop(GLint program,DrawFn&&draw,bool ndc,unsigned route,const ::rmgxr::gradient::Band*descriptor=nullptr,bool sourceImageBackground=false,bool fullSourceImage=false,bool forceAuthoredRaster=false,bool cpuPresentation=false,bool lateRasterBackdrop=false,const std::array<camera::Matrix,2>* sky=nullptr){
 const auto original=[&]{if(route!=1)draw();};
 const auto location=[&](::rmgxr::uniform_locations::Slot slot){return ::rmgxr::uniform_locations::Local().Get(unsigned(program),slot,[](unsigned id,const char*name){return glGetUniformLocation(id,name);});};
 if(forceAuthoredRaster&&SharedPanoramaOwnsCurrentDraw()){original();return;}
 if(overlay::gSharedPhase.world&&!sourceImageBackground){::rmgxr::inspector::RouteReason(::rmgxr::inspector::Reason::BackgroundAfterWorld);original();return;}
 // Confirm a same-target partial clear only after actual background routing.
 ::rmgxr::frame_base::current.ConfirmBackdrop(gDP.colorImage.address);
 // RDP source artwork has no view transform. A camera-baked projection slot
 // may retain a large translation/reflection from earlier 3D work. Factor that
 // view out for proven raster images, rather than applying it to the artwork.
 const bool sourceArtwork=forceAuthoredRaster||sourceImageBackground||(!ndc&&overlay::PixelUI());
 camera::Matrix inverse{};
 const bool lens=!cpuPresentation&&((sourceArtwork?
     camera::InverseCameraProjection(&gSP.matrix.projection[0][0],inverse,true):
     camera_policy::Inverse(&gSP.matrix.projection[0][0],inverse))||gSharedLens.Get(SharedRomKey(),inverse));
 if(lens&&::rmgxr::sparse_sky::dispatch.pixel&&::rmgxr::sparse_sky::dispatch.supported&&::rmgxr::sparse_sky::queue&&::rmgxr::sparse_sky::queue(::rmgxr::sparse_sky::FromLens(inverse),::rmgxr::sparse_sky::dispatch)){original();return;}
 // A screen-coordinate image is authored artwork, not an empty sky edge.
 // Moving its outer vertices to each current eye's bounds also stretches all
 // interpolated texture details: a full-width row can then appear view-locked.
 // Keep its original angular image and the existing rotation-only transform.
 const bool authoredRaster=forceAuthoredRaster||!lens||sourceImageBackground||(!ndc&&overlay::PixelUI());
 // The caller already established a source background from target/depth/phase
 // evidence. Original raster images need no RSP projection. If no lens exists,
 // use the validated runtime plane, retaining original artwork bounds.
 const GLint enabled=location(::rmgxr::uniform_locations::Slot::DirectProjectionEnabled),matrix=location(::rmgxr::uniform_locations::Slot::DirectClipFromPlane),mapping=location(::rmgxr::uniform_locations::Slot::DirectSourceToNdc);
 if(enabled<0||matrix<0||mapping<0){::rmgxr::inspector::RouteReason(::rmgxr::inspector::Reason::BackgroundShaderUnavailable);original();return;}
 if(!EnsureTargets()||!gNativeCamera||!gExternalTargets){::rmgxr::inspector::RouteReason(::rmgxr::inspector::Reason::TargetsUnavailable);original();return;}
 // Opaque sky meshes use the angular game-world view, separate from the
 // positioned room screen. Use the preceding known perspective lens and the
 // same native-world eye basis. The existing shader's zero-disparity source
 // aperture clips in source coordinates, never a screen-aligned eye AABB.
 const bool surround=descriptor&&descriptor->surround&&gMixedRealityMode==0&&!cpuPresentation&&
    !sourceImageBackground&&!sky&&!::rmgxr::manual_draw::current.active&&!overlay::gSharedPhase.world&&SkySurroundEnabled();
 const bool angularRequested=descriptor&&(descriptor->dk64World||surround);
 const GLint angularWindow=angularRequested?location(::rmgxr::uniform_locations::Slot::StereoWindow):-1;
 const GLint angularScissor=angularRequested?location(::rmgxr::uniform_locations::Slot::StereoWindowScissor):-1;
 std::array<camera::Matrix,2> angularTransforms{};camera::Matrix angularLens{};
 const bool angularMode=gMixedRealityMode!=2&&!cpuPresentation&&!sourceImageBackground&&!::rmgxr::manual_draw::current.active;
 const bool angularShader=angularWindow>=0&&angularScissor>=0;
 const bool angularLensReady=angularRequested&&gSharedLens.Get(SharedRomKey(),angularLens);
 const bool angularRotation=angularLensReady&&backdrop::RotationOnly(angularLens,gNativeClipFromGameView[0],angularTransforms[0])&&
    backdrop::RotationOnly(angularLens,gNativeClipFromGameView[1],angularTransforms[1]);
 const bool angularWorld=angularRequested&&angularMode&&angularShader&&angularRotation;
 if(angularRequested&&descriptor->dk64World){const unsigned mask=1U|(unsigned(angularMode)<<1)|(unsigned(angularShader)<<2)|
    (unsigned(angularLensReady)<<3)|(unsigned(angularRotation)<<4)|(unsigned(angularWorld)<<5);
  inspector::RouteSkyTransform(mask,angularWindow,angularScissor,gMixedRealityMode,::rmgxr::backdrop_screen::current.enabled,angularTransforms);}

 if(angularRequested&&!angularWorld){static unsigned notes=0;if(notes++<4)LOG(LOG_MINIMAL,"ANGULAR-SKY: native transform unavailable window=%d scissor=%d mode=%u lens=%u",angularWindow,angularScissor,gMixedRealityMode,unsigned(gSharedLens.valid));}
 const bool controlled=!angularWorld&&::rmgxr::backdrop_screen::current.enabled&&authoredRaster&&!cpuPresentation&&
     (!descriptor||(!descriptor->active&&!descriptor->cloud))&&!::rmgxr::sparse_sky::dispatch.pixel;
 camera::Matrix rasterLens=inverse;const bool traceFramed=::rmgxr::telephoto::framing.Get(inverse,rasterLens);
 ::rmgxr::telephoto::Plan fit;
 const bool cameraBank=overlay::CameraBackdropActive();
 bool fitted=!angularWorld&&!cameraBank&&lens&&authoredRaster&&!cpuPresentation&&(!descriptor||(!descriptor->active&&!descriptor->cloud))&&
     ::rmgxr::telephoto::CameraPlan(inverse,rasterLens,fit);
 camera::Matrix groundPlane;bool onGround=fitted&&::rmgxr::telephoto::ground.Get(inverse,fit,groundPlane,&rasterLens);
 // Normal cutscene lenses use the measured world plane with ZERO camera shift.
 // A missing plane keeps the existing fallback; never substitute fixed focus.
 if(!angularWorld&&!cameraBank&&!fitted&&lens&&authoredRaster&&!cpuPresentation&&(!descriptor||(!descriptor->active&&!descriptor->cloud))&&
    ::rmgxr::telephoto::SceneSurfaceEnabled()&&::rmgxr::telephoto::PerspectiveSurfaceLens(rasterLens)){
  ::rmgxr::telephoto::Plan scene;scene.focus=1;
  if(::rmgxr::telephoto::ground.Get(inverse,scene,groundPlane,&rasterLens)){fit=scene;fitted=onGround=true;}
 }
 if(onGround){fit.plane=groundPlane;static unsigned notes=0;if(notes++<8)LOG(LOG_MINIMAL,"0.93I TELEPHOTO-GROUND learned repeated coplanar quads; source image ray/plane intersection; actor XYZ preserved");}
 if(fitted){static unsigned notes=0;if(notes++<6)LOG(LOG_MINIMAL,"0.93G TELEPHOTO-RASTER focus=%.3f; finite source image aligned with world; no extension",fit.focus);}
 if(::rmgxr::telephoto::TraceEnabled())::rmgxr::telephoto::diagnostics.Backdrop(fitted,onGround,traceFramed,fit,fitted?::rmgxr::telephoto::ground.Reason(inverse,fit,rasterLens):"not-fitted");
 std::array<camera::Matrix,2>transforms{};
 for(unsigned eye=0;eye<2;++eye){
  if(angularWorld)transforms[eye]=angularTransforms[eye];
  else if(sky)transforms[eye]=(*sky)[eye];
  else if(fitted)transforms[eye]=::rmgxr::telephoto::Background(gNativeClipFromGameView[eye],fit);
  else if(controlled)transforms[eye]=::rmgxr::backdrop_screen::current.clip[eye];
  else if(lens){if(!backdrop::RotationOnly(inverse,gNativeClipFromGameView[eye],transforms[eye])){::rmgxr::inspector::RouteReason(::rmgxr::inspector::Reason::BackgroundTransformUnavailable);original();return;}}
  else{transforms[eye]=gDirectProjection[eye];if(transforms[eye][15]<=.000001f){::rmgxr::inspector::RouteReason(::rmgxr::inspector::Reason::BackgroundTransformUnavailable);original();return;}for(float v:transforms[eye])if(!std::isfinite(v)){::rmgxr::inspector::RouteReason(::rmgxr::inspector::Reason::BackgroundTransformUnavailable);original();return;}}
 }
 // Earlier gradient and later mountain imagery must share the exact chosen
 // planes, including live controls/telephoto placement and this frame's pose.
 if(lens&&!overlay::gSharedPhase.world&&overlay::gSharedPhase.solidGradient.complete&&!overlay::gSharedPhase.solidGradient.drained&&::rmgxr::hud_interleave::beforeBackdropPlanes)
  ::rmgxr::hud_interleave::beforeBackdropPlanes(inverse,transforms);
 if(!ClearTargetsIfNeeded()){::rmgxr::inspector::RouteReason(::rmgxr::inspector::Reason::ClearUnavailable);original();return;}
 {
  bool retained=false;
  SkyGlState state;GLint scissor[4]{};glGetIntegerv(GL_SCISSOR_BOX,scissor);
  const bool lateDepthImage=sourceImageBackground&&overlay::gSharedPhase.world&&(lateRasterBackdrop||gDP.otherMode.depthCompare);
  GLint savedDepthFunction=GL_LESS;GLfloat savedDepthRange[2]{0,1};
  if(lateDepthImage){glGetIntegerv(GL_DEPTH_FUNC,&savedDepthFunction);glGetFloatv(GL_DEPTH_RANGE,savedDepthRange);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDepthRangef(1,1);}else glDisable(GL_DEPTH_TEST);
  glDepthMask(GL_FALSE);glDisable(GL_CULL_FACE);
  if(sourceImageBackground&&fullSourceImage&&overlay::gSharedPhase.fullImageScope!=overlay::DmaMenuScope()){
   overlay::gSharedPhase.fullImageScope=overlay::DmaMenuScope();
   GLfloat savedClear[4]{};glGetFloatv(GL_COLOR_CLEAR_VALUE,savedClear);glDisable(GL_SCISSOR_TEST);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glClearColor(0,0,0,1);
   for(unsigned eye=0;eye<2;++eye){glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gEyeFramebuffers[gRenderBank][eye]);glClear(GL_COLOR_BUFFER_BIT);}
   glClearColor(savedClear[0],savedClear[1],savedClear[2],savedClear[3]);glColorMask(state.color[0],state.color[1],state.color[2],state.color[3]);if(state.enabled[3])glEnable(GL_SCISSOR_TEST);
  }
  ResetStereoPass(program);
  if(lateDepthImage){const auto depth=location(::rmgxr::uniform_locations::Slot::ScreenDepth);if(depth>=0)SetIntegerUniform(program,uniform_locations::Slot::ScreenDepth,1);}
  const auto source=raster_mapping::SourceToNdc(VI.width,VI.height,ndc);
  glUniform4fv(mapping,1,source.data());SetIntegerUniform(program,uniform_locations::Slot::DirectProjectionEnabled,1);
  std::array<float,4> angularAperture{-1,-1,1,1};
  if(angularWorld){
   angularAperture=::rmgxr::stereo_window::Scissor(VI.width,two_d::LogicalHeight(VI.height),
     {float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)});
   // Fragment shader also clips to [-1,1]; use the same effective width
   // for adjacent copies, including letterboxed or overscanned scissors.
   angularAperture[0]=std::max(-1.f,angularAperture[0]);angularAperture[1]=std::max(-1.f,angularAperture[1]);
   angularAperture[2]=std::min(1.f,angularAperture[2]);angularAperture[3]=std::min(1.f,angularAperture[3]);
   const float zeroDisparity[]{0,0,2,0};glUniform4fv(angularWindow,1,zeroDisparity);glUniform4fv(angularScissor,1,angularAperture.data());
   const auto&controls=::rmgxr::backdrop_screen::current;
   if(controls.enabled&&descriptor->dk64World)inspector::RouteSkyControls(controls.copies,controls.angularScale);
   if(surround&&angularAperture[2]>angularAperture[0]&&angularAperture[3]>angularAperture[1])
    PaintSkySurround(draw,matrix,transforms,angularAperture,controls.enabled?controls.angularScale:std::array<float,2>{1,1},
                     controls.enabled?controls.copies:0,angularLens,descriptor->horizon);
   glDisable(GL_SCISSOR_TEST);
  }
  const GLint edgeFlag=location(::rmgxr::uniform_locations::Slot::BackdropEdges),edgeBounds=glGetUniformLocation(program,"uRMGXRBackdropBounds");
  camera::Matrix identity{};identity[0]=identity[5]=identity[10]=identity[15]=1;
  const auto clip=raster_mapping::ProjectScissor(state.viewport,scissor,source,identity.data(),512,512);
  const bool fullSource=!state.enabled[3]||(clip[0]<=1&&clip[1]<=1&&clip[0]+clip[2]>=511&&clip[1]+clip[3]>=511);

  const ::rmgxr::gradient::Band empty{};const auto&band=descriptor?*descriptor:empty;
  const GLint gradientFlag=location(::rmgxr::uniform_locations::Slot::GradientEnabled),gradientRays=glGetUniformLocation(program,"uRMGXRGradientRays");
  std::array<sky::RayMatrix,2> rays{};
  const bool gradient=band.active&&lens&&fullSource&&gradientFlag>=0&&gradientRays>=0&&inverse[5]>.00001f&&inverse[14]<-.00001f&&
      sky::Unproject(gNativeClipFromGameView[0],rays[0])&&sky::Unproject(gNativeClipFromGameView[1],rays[1]);
  if(gradient){
   if(!overlay::gSharedPhase.sky)BeginStableSky(band);
   overlay::gSharedPhase.sky=true;
   const std::array<float,4> range{band.low,band.high,inverse[5]/-inverse[14],inverse[13]/-inverse[14]},vp{-1,-1,2.f/kEyeWidth,2.f/kEyeHeight};
   glUniform4fv(glGetUniformLocation(program,"uRMGXRGradientBand"),1,range.data());
   glUniform4fv(glGetUniformLocation(program,"uRMGXRGradientViewport"),1,vp.data());
   std::array<float,8> colors{};std::copy(band.bottom.begin(),band.bottom.end(),colors.begin());std::copy(band.top.begin(),band.top.end(),colors.begin()+4);
   glUniform4fv(glGetUniformLocation(program,"uRMGXRGradientColors"),2,colors.data());
   for(auto cap:SkyGlState::caps)glDisable(cap);glDepthMask(GL_FALSE);
  }
  const GLint cloudFlag=location(::rmgxr::uniform_locations::Slot::CloudEnabled);
  const auto sparseGrid=::rmgxr::sparse_sky::FromLens(inverse);
  const auto centre=::rmgxr::sparse_sky::dispatch.centre;const GLint sparseMark=glGetUniformLocation(program,"uRMGXRSparseSkyMark");
  const GLint sparseFlag=glGetUniformLocation(program,"uRMGXRSparseSkyEnabled"),sparseGridUniform=glGetUniformLocation(program,"uRMGXRSparseSkyGrid"),sparseLens=glGetUniformLocation(program,"uRMGXRSparseSkyLens"),sparseEye=glGetUniformLocation(program,"uRMGXRSparseSkyEye");
  const bool sparse=::rmgxr::sparse_sky::dispatch.pixel&&::rmgxr::sparse_sky::dispatch.supported&&lens&&sparseGrid.Instances()>0&&sparseFlag>=0&&sparseGridUniform>=0&&sparseLens>=0&&sparseEye>=0&&sparseMark>=0&&std::isfinite(centre[0])&&std::isfinite(centre[1]);
  ::rmgxr::sparse_sky::InstanceScope sparseInstances(sparse?sparseGrid.Instances():1);
  if(sparse){const float grid[]{float(sparseGrid.columns),float(sparseGrid.rows),0,0},mark[]{2*centre[0]/VI.width-1,1-2*centre[1]/VI.height,0,0};glUniform4fv(sparseGridUniform,1,grid);glUniform4fv(sparseLens,1,sparseGrid.lens.data());glUniform4fv(sparseMark,1,mark);glDisable(GL_SCISSOR_TEST);for(unsigned i=5;i<SkyGlState::caps.size();++i)glDisable(SkyGlState::caps[i]);}
  const bool cloudCandidate=band.cloud&&overlay::gSharedPhase.sky&&lens&&fullSource&&cloudFlag>=0&&inverse[0]>0&&inverse[14]<-.00001f;
  const char*noRepeatFlag=::rmgxr::frame_environment::Get(::rmgxr::frame_environment::Key::CLOUD_NO_REPEAT);
  const bool sourceCloud=cloudCandidate&&noRepeatFlag&&noRepeatFlag[0]=='1';
  const bool cloud=cloudCandidate&&!sourceCloud;
  const float horizontal=cloud?inverse[0]/-inverse[14]:1;
  const unsigned repeats=cloud?unsigned(std::clamp(std::ceil(6.28318530718f/(2*std::atan(horizontal))),4.f,16.f)):1;
  const char* retainedFlag=::rmgxr::frame_environment::Get(::rmgxr::frame_environment::Key::STABLE_CLOUDS);
  if(cloud&&band.cloudSprites<=1&&retainedFlag&&retainedFlag[0]=='1'&&CaptureStableCloud(program,draw,ndc,band,inverse)){
   ::rmgxr::inspector::RouteCover(0,::rmgxr::inspector::Cover::StableSkySprite);::rmgxr::inspector::RouteCover(1,::rmgxr::inspector::Cover::StableSkySprite);
   retained=true;
  }
  if(!retained){
  if(cloud){
   const std::array<float,4> lensValues{horizontal,inverse[5]/-inverse[14],inverse[12]/-inverse[14],inverse[13]/-inverse[14]};
   glUniform4fv(glGetUniformLocation(program,"uRMGXRCloudLens"),1,lensValues.data());
   glDisable(GL_SCISSOR_TEST);for(unsigned i=5;i<SkyGlState::caps.size();++i)glDisable(SkyGlState::caps[i]);
  }
  if(sourceCloud){glDisable(GL_SCISSOR_TEST);for(unsigned i=5;i<SkyGlState::caps.size();++i)glDisable(SkyGlState::caps[i]);}
  const GLint cloudEye=cloud?glGetUniformLocation(program,"uRMGXRCloudEye"):-1,cloudWrap=cloud?glGetUniformLocation(program,"uRMGXRCloudWrap"):-1;
  for(unsigned eye=0;eye<2;++eye){
   glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gEyeFramebuffers[gRenderBank][eye]);glViewport(0,0,kEyeWidth,kEyeHeight);
   std::array<float,4> bounds{};
   const bool canExtend=!angularWorld&&lens&&!authoredRaster&&!sourceCloud&&fullSource&&edgeFlag>=0&&edgeBounds>=0;
   const bool extendSource=canExtend&&backdrop::CoverBounds(transforms[eye],bounds);
   const bool extendClip=canExtend&&!extendSource&&!cloud&&!gradient&&!sparse&&backdrop::CanExtendClipEdges(transforms[eye]);
   const bool cover=extendSource||extendClip;
   using Cover=::rmgxr::inspector::Cover;
   ::rmgxr::inspector::RouteCover(eye,angularWorld?(descriptor->dk64World?Cover::Dk64WorldSky:Cover::Extended):sparse?Cover::SparseSphere:cloud?Cover::CylindricalSprites:gradient?Cover::GradientSphere:sourceCloud?Cover::AuthoredRaster:!lens?Cover::RuntimePlane:authoredRaster?Cover::AuthoredRaster:!fullSource?Cover::SourceScissor:
       edgeFlag<0||edgeBounds<0?Cover::ShaderUnavailable:cover?Cover::Extended:Cover::InvalidDomain);
   if(gradientFlag>=0)SetIntegerUniform(program,uniform_locations::Slot::GradientEnabled,gradient?1:0);
   if(gradient)glUniform4fv(gradientRays,3,rays[eye].data());
   if(edgeFlag>=0)SetIntegerUniform(program,uniform_locations::Slot::BackdropEdges,extendClip?2:extendSource?1:0);
   if(extendSource)glUniform4fv(edgeBounds,1,bounds.data());
   if(angularWorld||cover)glDisable(GL_SCISSOR_TEST);
   else if(!gradient&&!cloud&&!sourceCloud&&!sparse&&state.enabled[3]){const auto box=raster_mapping::ProjectScissor(state.viewport,scissor,source,transforms[eye].data(),kEyeWidth,kEyeHeight);glEnable(GL_SCISSOR_TEST);glScissor(box[0],box[1],box[2],box[3]);}
   glUniform4fv(matrix,4,transforms[eye].data());
   if(sparseFlag>=0)glUniform1i(sparseFlag,sparse?1:0);if(sparse)glUniform4fv(sparseEye,4,gNativeClipFromGameView[eye].data());
   if(cloud){
    SetIntegerUniform(program,uniform_locations::Slot::CloudEnabled,1);glUniform4fv(cloudEye,4,gNativeClipFromGameView[eye].data());
    for(unsigned copy=0;copy<repeats;++copy){const std::array<float,4> wrap{6.28318530718f/repeats,copy*6.28318530718f/repeats,0,0};glUniform4fv(cloudWrap,1,wrap.data());draw();}
   }else if(angularWorld&&::rmgxr::backdrop_screen::current.enabled&&angularAperture[2]>angularAperture[0]&&angularAperture[3]>angularAperture[1]){
    const auto& controls=::rmgxr::backdrop_screen::current;
    for(int copy=-int(controls.copies);copy<=int(controls.copies);++copy){
     const auto plane=::rmgxr::angular_background::Tile(transforms[eye],controls.angularScale,angularAperture,copy);
     glUniform4fv(matrix,4,plane.data());draw();
    }
   }else draw();
   if(eye==0&&::rmgxr::hud_interleave::pixelProbe)::rmgxr::hud_interleave::pixelProbe(3,program,ndc);
  }
  }
  if(cloudFlag>=0)SetIntegerUniform(program,uniform_locations::Slot::CloudEnabled,0);
  if(sparseFlag>=0)glUniform1i(sparseFlag,0);
  if(sparse){static unsigned logs=0;if(logs++<6)LOG(LOG_MINIMAL,"0.83B SPARSE-SKY-SPHERE coherent longitude pan columns=%u rows=%u instances=%u; live original solid marks, one callback per eye",sparseGrid.columns,sparseGrid.rows,sparseGrid.Instances());}
  if(gradientFlag>=0)SetIntegerUniform(program,uniform_locations::Slot::GradientEnabled,0);
  if(edgeFlag>=0)SetIntegerUniform(program,uniform_locations::Slot::BackdropEdges,0);
  if(lateDepthImage){glDepthFunc(savedDepthFunction);glDepthRangef(savedDepthRange[0],savedDepthRange[1]);}
  if(angularWorld){const float zero[4]{};glUniform4fv(angularWindow,1,zero);static unsigned notes=0;if(notes++<6)LOG(LOG_MINIMAL,"ANGULAR-SKY: native rotation-only world sky, source-space aperture, no room-screen tilt or translation; authored bounds per explicit angular copy");}
  ResetStereoPass(program);glScissor(scissor[0],scissor[1],scissor[2],scissor[3]);if(!retained){++gDirectPairs;gFrameHasDraws=true;}
 }
 static unsigned n=0;if(n++<6||gDirectSerial%600==0)LOG(LOG_MINIMAL,"0.45A SHARED-BACKDROP live tiles directly to eyes; no merge, no depth; lens=%u serial=%llu",unsigned(lens),static_cast<unsigned long long>(gDirectSerial));
 original();
 // Observe after both eyes and the original source have completed this draw.
 if(::rmgxr::inspector::CurrentRoute()&&::rmgxr::inspector::backgroundPixelProbe)::rmgxr::inspector::backgroundPixelProbe(ndc);
}
