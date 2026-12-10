inline ::rmgxr::cached_color_depth::NativeApi gCachedDepthApi;
inline ::rmgxr::cached_color_depth::Gpu<::rmgxr::cached_color_depth::NativeApi>gCachedDepthGpu;
inline std::uint64_t gCachedDepthSerial=~std::uint64_t(0);
inline unsigned gCachedDepthSource=0,gCachedDepthDestination=0;
inline ::rmgxr::cached_color_depth::Snapshot<::rmgxr::cached_color_depth::NativeApi>gCachedStereoImages;
inline ::rmgxr::cached_color_depth::Producer gCachedProducer,gCachedStereoProducer;
inline unsigned gCachedStereoColorTexture=0,gCachedStereoDepthTexture=0;
inline std::array<camera::Matrix,2>gCachedStereoInverse{};
inline std::array<std::array<float,4>,2>gCachedStereoDepthMapping{};
inline void ObserveCachedProducer(const std::array<camera::Matrix,2>&transforms){
 gCachedProducer.serial=gDirectSerial;gCachedProducer.game=SharedRomKey();gCachedProducer.color=gDP.colorImage.address;gCachedProducer.depth=gDP.depthImageAddress;
 std::copy(&gSP.matrix.projection[0][0],&gSP.matrix.projection[0][0]+16,gCachedProducer.projection.begin());gCachedProducer.clip=transforms;
}
inline void CaptureCachedStereoProducer(){
#if defined(OS_WINDOWS)
 if(!gExternalTargets||!gNativeCamera||!overlay::SharedCandidate()||gDP.colorImage.address!=gDP.depthImageAddress||gDP.otherMode.cycleType!=G_CYC_COPY)return;
 const auto*tile=gSP.textureTile[0];if(!tile||tile->textureMode!=TEXTUREMODE_FRAMEBUFFER)return;
 const auto*source=frameBufferList().findBuffer(tile->frameBufferAddress);
 if(!source||!source->m_isDepthBuffer)return;
 auto&diagnostics=::rmgxr::cached_color_depth::diagnostics;diagnostics.stage=1;
 if(!gCachedProducer.Matches(gDirectSerial,SharedRomKey(),source->m_startAddress))return;
 diagnostics.stage=2;diagnostics.color=gCachedProducer.color;diagnostics.depth=source->m_startAddress;
 const auto*image=frameBufferList().findBuffer(gCachedProducer.color);
 if(!image||image->m_isDepthBuffer||image->m_width!=VI.width||image->m_height!=two_d::LogicalHeight(VI.height)||!image->m_pTexture||!image->m_pDepthBuffer||image->m_pDepthBuffer->m_address!=source->m_startAddress||!image->m_pDepthBuffer->m_pDepthBufferTexture)return;
 // Only capture the background-producing epoch once, before actor/HUD consumers.
 if(gCachedStereoImages.valid&&gCachedStereoProducer.serial==gDirectSerial&&gCachedStereoProducer.color==image->m_startAddress)return;
 diagnostics.stage=3;
 camera::Matrix identity{};identity[0]=identity[5]=identity[10]=identity[15]=1;
 std::array<camera::Matrix,2>inverse;std::array<std::array<float,4>,2>mapping;
 for(unsigned eye=0;eye<2;++eye){
  if(!::rmgxr::cached_color_depth::Inverse(gCachedProducer.clip[eye],inverse[eye]))return;
  const auto nativeWorld=camera::Multiply(gCachedProducer.clip[eye],gCachedProducer.projection);
  const auto coefficients=::rmgxr::primitive_clip_depth::Recover(nativeWorld.data(),identity.data(),true);if(!coefficients[2])return;
  mapping[eye]={.5f,.5f,coefficients[0],coefficients[1]};
 }
 diagnostics.stage=4;
 if(!gCachedStereoImages.Capture(&gCachedDepthApi,gEyeFramebuffers[gRenderBank],kEyeWidth,kEyeHeight))return;
 diagnostics.stage=5;++diagnostics.captures;
 gCachedStereoProducer=gCachedProducer;gCachedStereoInverse=inverse;gCachedStereoDepthMapping=mapping;
 gCachedStereoColorTexture=u32(image->m_pTexture->name);gCachedStereoDepthTexture=u32(image->m_pDepthBuffer->m_pDepthBufferTexture->name);
 static unsigned reports=0;if(reports++<4)LOG(LOG_MINIMAL,"1.12K CACHED-STEREO-PRODUCER: paired owned color/depth saved before consumer; no draw replay");
#endif
}
inline void DestroyCachedColorDepth(){gCachedStereoImages.Destroy(&gCachedDepthApi);gCachedProducer={};gCachedStereoProducer={};::rmgxr::cached_color_depth::diagnostics={};gCachedDepthGpu.Destroy(&gCachedDepthApi);gCachedDepthSerial=~std::uint64_t(0);gCachedDepthSource=gCachedDepthDestination=0;}
inline bool DrawCachedColorDepth(GLint sourceProgram){
#if !defined(OS_WINDOWS)
 return false; // PC trial; standalone uses its existing image path until qualified.
#else
 if(!gExternalTargets||!gNativeCamera||!overlay::SharedCandidate()||overlay::gSharedPhase.world||RSP.LLE||
    gDP.otherMode.cycleType!=G_CYC_COPY||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||
    gDP.colorImage.width!=VI.width||gDP.colorImage.address==gDP.depthImageAddress||gSP.matrix.modelViewi>=32)return false;
 const auto*tile=gSP.textureTile[0];if(!tile||tile->textureMode!=TEXTUREMODE_FRAMEBUFFER)return false;
 const auto*image=frameBufferList().findBuffer(tile->frameBufferAddress);const auto*destination=frameBufferList().findBuffer(gDP.colorImage.address);
 if(!image||!destination||image==destination||image->m_isDepthBuffer||image->m_width!=VI.width||image->m_height!=two_d::LogicalHeight(VI.height)||
    !(image->m_endAddress<destination->m_startAddress||destination->m_endAddress<image->m_startAddress)||!image->m_pTexture||image->m_pTexture->frameBufferTexture!=CachedTexture::fbOneSample)return false;
 const auto*depth=image->m_pDepthBuffer;
 if(!depth||depth->m_address==gDP.depthImageAddress||depth->m_width!=VI.width||!depth->m_pDepthBufferTexture||depth->m_pDepthBufferTexture->frameBufferTexture!=CachedTexture::fbOneSample)return false;
 const auto*depthImage=frameBufferList().findBuffer(depth->m_address);
 if(!depthImage||!depthImage->m_isDepthBuffer||depthImage->m_width!=image->m_width||depthImage->m_height!=image->m_height)return false;
 const auto*colorTexture=image->m_pTexture;const auto*depthTexture=depth->m_pDepthBufferTexture;
 if(colorTexture->width!=depthTexture->width||colorTexture->height!=depthTexture->height)return false;
 // Full viewport/depth mapping only: avoid guessing crop, adjusted widescreen or producer lens.
 const auto&v=gSP.viewport;
 if(std::abs(v.vscale[0]*2-VI.width)>1||std::abs(v.vscale[1]*2-two_d::LogicalHeight(VI.height))>1||
    std::abs(v.vtrans[0]-v.vscale[0])>1||std::abs(v.vtrans[1]-v.vscale[1])>1||v.vscale[2]<=0)return false;
 const auto coefficients=::rmgxr::primitive_clip_depth::Recover(&gSP.matrix.projection[0][0],&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0],!gSP.matrix.rmgxrForcedCombined);
 if(!coefficients[2]||!EnsureTargets())return false;
 if(gCachedDepthSerial==gDirectSerial&&gCachedDepthSource==image->m_startAddress&&gCachedDepthDestination==destination->m_startAddress)return true;
 std::array<camera::Matrix,2>transforms{};
 if(!ClearTargetsIfNeeded()||!PrepareNativeCamera(sourceProgram,true,transforms,nullptr,false,false))return false;
 if(gCachedStereoImages.valid&&gCachedStereoProducer.game==SharedRomKey()&&gCachedStereoProducer.color==image->m_startAddress&&gCachedStereoProducer.depth==depth->m_address&&gCachedStereoColorTexture==u32(colorTexture->name)&&gCachedStereoDepthTexture==u32(depthTexture->name)&&::rmgxr::cached_color_depth::SameProjection(gCachedStereoProducer.projection,&gSP.matrix.projection[0][0])){
  std::array<camera::Matrix,2>reprojection;for(unsigned eye=0;eye<2;++eye)reprojection[eye]=camera::Multiply(transforms[eye],gCachedStereoInverse[eye]);
  if(gCachedDepthGpu.DrawStereo(&gCachedDepthApi,gCachedStereoImages.color,gCachedStereoImages.depth,gEyeFramebuffers[gRenderBank],kEyeWidth,kEyeHeight,reprojection,{0,0,1,1},{2,2,-1,-1},gCachedStereoDepthMapping,gMixedRealityMode&&gMixedRealityHideBackdrop,true)){
   gCachedDepthSerial=gDirectSerial;gCachedDepthSource=image->m_startAddress;gCachedDepthDestination=destination->m_startAddress;
   overlay::gSharedPhase.geometry=true;gFrameHasDraws=true;gSeenStereoGeometryThisFrame=true;++gDirectPairs;
   ++::rmgxr::cached_color_depth::diagnostics.uses;
   static unsigned reports=0;if(reports++<4)LOG(LOG_MINIMAL,"1.12K CACHED-STEREO-CONSUMER: native producer coverage retained, current head reprojection, original COPY once");
   return true;
  }
 }
 const float w=VI.width,h=two_d::LogicalHeight(VI.height);
 const std::array<float,4>window{float(gDP.scissor.ulx)/w,float(gDP.scissor.uly)/h,float(gDP.scissor.lrx)/w,float(gDP.scissor.lry)/h};
 const auto mapping=::rmgxr::cached_color_depth::SourceViewportMapping(w,h,v.vscale,v.vtrans);
 const std::array<float,4>depthMapping{v.vscale[2],v.vtrans[2],coefficients[0],coefficients[1]};
 if(!gCachedDepthGpu.Draw(&gCachedDepthApi,u32(colorTexture->name),u32(depthTexture->name),gEyeFramebuffers[gRenderBank],kEyeWidth,kEyeHeight,transforms,window,mapping,depthMapping,gMixedRealityMode&&gMixedRealityHideBackdrop))return false;
 gCachedDepthSerial=gDirectSerial;gCachedDepthSource=image->m_startAddress;gCachedDepthDestination=destination->m_startAddress;
 overlay::gSharedPhase.geometry=true;gFrameHasDraws=true;gSeenStereoGeometryThisFrame=true;++gDirectPairs;
 static unsigned reports=0;if(reports++<4)LOG(LOG_MINIMAL,"1.12J CACHED-COLOR-DEPTH: attached native depth + live color; same-tick eyes, original COPY once, no draw replay");
 return true;
#endif
}
