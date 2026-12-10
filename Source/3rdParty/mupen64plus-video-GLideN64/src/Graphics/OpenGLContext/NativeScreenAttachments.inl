// Scoped source-rect attachment trial. No source vertices or texture data are modified.
inline screen_attachment::Glow TextureGlow(const CachedTexture&t,bool aiming=false){
#if defined(OS_WINDOWS)
 const GLuint object=GLuint(u32(t.name));
 for(const auto&e:gGlowCache)if(e.object==object&&e.crc==t.crc&&e.w==t.width&&e.h==t.height)return aiming?e.aim:e.shape;
 GlowEntry entry{object,t.crc,t.width,t.height,screen_attachment::Glow::None};
 struct Api {
  void GetIntegerv(GLenum p,GLint*v){glGetIntegerv(p,v);}void GenFramebuffers(GLsizei n,GLuint*v){glGenFramebuffers(n,v);}void DeleteFramebuffers(GLsizei n,const GLuint*v){glDeleteFramebuffers(n,v);}
  void BindFramebuffer(GLenum p,GLuint v){glBindFramebuffer(p,v);}void FramebufferTexture2D(GLenum t,GLenum a,GLenum p,GLuint v,GLint l){glFramebufferTexture2D(t,a,p,v,l);}
  GLenum CheckFramebufferStatus(GLenum t){return glCheckFramebufferStatus(t);}void BindBuffer(GLenum p,GLuint v){glBindBuffer(p,v);}void PixelStorei(GLenum p,GLint v){glPixelStorei(p,v);}
  void ReadPixels(GLint x,GLint y,GLsizei w,GLsizei h,GLenum f,GLenum t,void*p){glReadPixels(x,y,w,h,f,t,p);}
 }api;
 entry.shape=screen_attachment::ReadGlow(&api,object,t.width,t.height,&entry.aim);
 gGlowCache[gGlowCacheNext++%gGlowCache.size()]=entry;return aiming?entry.aim:entry.shape;
#else
 return screen_attachment::Glow::None;
#endif
}
inline bool gTriangleTargetDraw=false;
// Bind only proved outlined target textures under a source-pixel camera;
// ordinary gauges, radar symbols and central flight instruments stay on HUD.
struct TriangleTargetScope {
 bool previous=gScreenAttachmentDraw,previousCursor=gScreenAttachmentCursor,previousTarget=gTriangleTargetDraw;
 std::array<camera::Matrix,2>previousClip=gScreenAttachmentClip;
 explicit TriangleTargetScope(bool eligible){
  if(!eligible||!Enabled()||!DirectEnabled()||!gExternalTargets||!gNativeCamera||manual_draw::current.active||RSP.LLE||!gStageOverlayParams)return;
  const auto&p=*gStageOverlayParams;
  if(!overlay::InsetPixelPanelUI(p)||!overlay::OrthoPanelVertices(p,1.26f)||!gSP.texture.on||!p.combiner||!p.combiner->usesTile(0)||p.combiner->usesTile(1))return;
  auto*t=textureCache().current[0];if(!t||t->bHDTexture||t->frameBufferTexture!=CachedTexture::fbNone||!gSP.textureTile[0]||gSP.textureTile[0]->textureMode!=TEXTUREMODE_NORMAL)return;
  std::array<float,4>r{1e30f,1e30f,-1e30f,-1e30f};const unsigned n=p.elements?p.elementsCount:p.verticesCount;
  for(unsigned i=0;i<n;++i){const unsigned k=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];const auto&v=p.vertices[k];
   const float x=v.x*gSP.viewport.vscale[0]+gSP.viewport.vtrans[0],y=-v.y*gSP.viewport.vscale[1]+gSP.viewport.vtrans[1];r[0]=std::min(r[0],x);r[1]=std::min(r[1],y);r[2]=std::max(r[2],x);r[3]=std::max(r[3],y);}
  // Geometry gates precede the cached shape read; no arbitrary HUD texture scan.
  const float w=r[2]-r[0],h=r[3]-r[1];if(w<8||h<8||w>64||h>64||std::abs(w-h)>std::max(w,h)*.1f)return;
  const auto shape=TextureGlow(*t,true);const bool outlined=shape==screen_attachment::Glow::Cursor||shape==screen_attachment::Glow::TargetOutline;
  const float*model=&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0];
  const bool central=std::abs(model[12]-gSP.viewport.vtrans[0])<1&&std::abs(model[13]-gSP.viewport.vtrans[1])<1;
  const bool directional=shape==screen_attachment::Glow::AimDiamond||(shape==screen_attachment::Glow::AimReticle&&central);
  std::array<camera::Matrix,2>raster;bool picked=(outlined||directional)&&gWorldAimSurface.CursorSurface(ScreenAttachmentView(),r,raster);
  if(!picked&&directional)picked=gWorldAimSurface.CursorDirection(ScreenAttachmentView(),raster);
  static unsigned gateNotes=0;if(gateNotes++<12)LOG(LOG_MINIMAL,"1.22Y TARGET-CURSOR-GATE: shape=%u texture=%ux%u quad=%.3fx%.3f banks=%u overflow=%u picked=%u",unsigned(shape),t->width,t->height,w,h,gWorldAimSurface.count,unsigned(gWorldAimSurface.overflow),unsigned(picked));
  if(!picked)return;
  camera::Matrix pixel{};pixel[0]=gSP.viewport.vscale[0];pixel[5]=-gSP.viewport.vscale[1];pixel[12]=gSP.viewport.vtrans[0];pixel[13]=gSP.viewport.vtrans[1];pixel[15]=1;
  for(unsigned eye=0;eye<2;++eye)gScreenAttachmentClip[eye]=camera::Multiply(raster[eye],pixel);
  gScreenAttachmentDraw=gScreenAttachmentCursor=gTriangleTargetDraw=true;
  static unsigned notes=0;if(notes++<4)LOG(LOG_MINIMAL,"1.22Y TARGET-CURSOR: outlined/directional source-pixel quad attached to same-frame native surface; meters/radar retained on HUD");
 }
 ~TriangleTargetScope(){gScreenAttachmentDraw=previous;gScreenAttachmentCursor=previousCursor;gTriangleTargetDraw=previousTarget;gScreenAttachmentClip=previousClip;}
};
struct ScreenAttachmentScope {
 const screen_attachment::LightQuad*previousQuad=nullptr;screen_attachment::LightQuad quad{};
 bool previous,previousLight,previousCursor,environment;std::array<camera::Matrix,2>previousClip;
 template<class Params>explicit ScreenAttachmentScope(const Params&p):previous(gScreenAttachmentDraw),previousLight(gScreenAttachmentLight),previousCursor(gScreenAttachmentCursor),environment(gEnvironmentDraw),previousClip(gScreenAttachmentClip){
  previousQuad=gRoomLightQuad;gRoomLightQuad=nullptr;
  gScreenAttachmentDraw=false;gScreenAttachmentLight=false;gScreenAttachmentCursor=false;
  if(!Enabled()||!DirectEnabled()||!gExternalTargets||!gNativeCamera||!overlay::SharedCandidate()||manual_draw::current.active||RSP.LLE||
     !p.texrect||!p.rmgxrHud||p.rmgxrBackdrop||p.rmgxrCopyPass||!p.combiner||!p.vertices||p.verticesCount!=4||
     gDP.otherMode.depthUpdate||gDP.colorImage.width!=VI.width||gDP.colorImage.address==gDP.depthImageAddress){gOpticalRun.Reset();gScreenShadow.Reset();return;}
  // A large UV-centred intensity halo is directional, not a HUD pane.
  if(!p.combiner->usesTile(0)&&p.combiner->usesTile(1)&&overlay::gSharedPhase.world&&gDP.textureImage.format==G_IM_FMT_I&&
     screen_attachment::DirectionalIntensityMask(p,gDP.combine,gDP.otherMode,VI.width,two_d::LogicalHeight(VI.height))){
   const auto*t=textureCache().current[1];camera::Matrix inverse,plane;
   if(t&&!t->bHDTexture&&t->frameBufferTexture==CachedTexture::fbNone&&t->width>=8&&t->height>=8&&t->width<=128&&t->height<=128&&
      gSP.textureTile[1]&&gSP.textureTile[1]->textureMode==TEXTUREMODE_NORMAL&&
      camera::InverseCameraProjection(&gSP.matrix.projection[0][0],inverse,true)&&screen_geometry::RasterPlaneAtDepth(gSP.viewport.vscale,gSP.viewport.vtrans,1,plane)&&screen_attachment::CompleteLightMask(p,quad)){
    bool valid=true;for(unsigned eye=0;eye<2;++eye){camera::Matrix ray;if(!environment_mesh::RotationOnly(inverse,gNativeClipFromGameView[eye],ray)){valid=false;break;}gScreenAttachmentClip[eye]=camera::Multiply(ray,plane);}
    if(valid){gRoomLightQuad=&quad;gScreenAttachmentDraw=gScreenAttachmentLight=gEnvironmentDraw=true;static unsigned notes=0;if(notes++<4)LOG(LOG_MINIMAL,"1.22V DIRECTIONAL-INTENSITY: TEXEL1 alpha mask follows source sky rays, complete signed-UV halo, original source preserved");return;}
   }
  }
  if(!p.combiner->usesTile(0)||p.combiner->usesTile(1)){gOpticalRun.Reset();gScreenShadow.Reset();return;}
  auto*t=textureCache().current[0];if(!t||t->frameBufferTexture!=CachedTexture::fbNone||!gSP.textureTile[0]||gSP.textureTile[0]->textureMode!=TEXTUREMODE_NORMAL){gOpticalRun.Reset();gScreenShadow.Reset();return;}
  GLint program=0;glGetIntegerv(GL_CURRENT_PROGRAM,&program);if(program<=0||!DirectProjectionReady(program)||UniformLocation(program,uniform_locations::Slot::NativeCameraEnabled)<0||UniformLocation(program,uniform_locations::Slot::NativeClipFromGameClip)<0)return;
  std::array<float,4>r{1e30f,1e30f,-1e30f,-1e30f};float s0=1e30f,t0=1e30f,s1=-1e30f,t1=-1e30f;
  for(unsigned i=0;i<4;++i){const auto&v=p.vertices[i];if(!std::isfinite(v.x)||!std::isfinite(v.y)||std::abs(v.w-1)>.00001f)return;r[0]=std::min(r[0],v.x);r[1]=std::min(r[1],v.y);r[2]=std::max(r[2],v.x);r[3]=std::max(r[3],v.y);s0=std::min(s0,v.s0);s1=std::max(s1,v.s0);t0=std::min(t0,v.t0);t1=std::max(t1,v.t0);}
  const auto view=ScreenAttachmentView();
  if(gDP.otherMode.depthCompare){
   gOpticalRun.Reset();gScreenShadow.Reset();
   const float uv[8]={p.vertices[0].s0,p.vertices[0].t0,p.vertices[1].s0,p.vertices[1].t0,p.vertices[2].s0,p.vertices[2].t0,p.vertices[3].s0,p.vertices[3].t0};
   const std::array<float,4>colour{gDP.primColor.r,gDP.primColor.g,gDP.primColor.b,gDP.primColor.a};
   if(overlay::NearScaledPrimitiveHud(r[0],r[1],r[2],r[3],true,false,false,uv)&&gWorldAimSurface.Route(view,r,colour,gScreenAttachmentClip)){
    gScreenAttachmentDraw=true;static unsigned aimNotes=0;if(aimNotes++<4)LOG(LOG_MINIMAL,"1.15I AIM-SURFACE source-near aiming strip attached to current opaque source geometry; HUD meters unchanged"); // Keep authored blend; these are not opaque texture cursors.
   }
   return;
  }
  // A clipped room-light halo keeps its measured source emitter depth.
  // The bounded surface bank survives intervening actor camera/near-plane changes.
  const float opticalColour[]{gDP.envColor.r,gDP.envColor.g,gDP.envColor.b,gDP.envColor.a};float emitterX=0,emitterY=0;
  if(gDP.textureImage.format==G_IM_FMT_I&&!t->bHDTexture&&t->width>=8&&t->height>=8&&t->width<=128&&t->height<=128&&
     screen_attachment::IntensityEmitter(p,gDP.combine,gDP.otherMode,opticalColour,emitterX,emitterY)&&
     gWorldAimSurface.Emitter(view,emitterX,emitterY,gScreenAttachmentClip)&&screen_attachment::CompleteLightMask(p,quad)){
   gRoomLightQuad=&quad;
   gScreenAttachmentDraw=true;static unsigned notes=0;if(notes++<4)LOG(LOG_MINIMAL,"1.21H ROOM-LIGHT: clipped intensity halo follows same-frame opaque emitter surface; original shader/alpha retained");return;
  }
  // Indexed raster artwork explicitly staged at the current scene origin.
  // No texture inspection or guessed material/ROM identity is involved.
  static ::rmgxr::camera_origin_image::Run originImage;
  if(gDP.textureImage.format==G_IM_FMT_CI&&gSP.matrix.modelViewi<32&&
     !(gSP.geometryMode&(G_LIGHTING|G_FOG))&&gDP.otherMode.depthSource==G_ZS_PIXEL&&
     gScreenDepthScene.Matches(gDirectSerial,SharedRomKey(),gDP.colorImage.address,gDP.depthImageAddress)){
   const auto style=gDP.combine.mux^gDP.otherMode._u64;
   if(originImage.Route(gDirectSerial,gDP.colorImage.address,VI.width,two_d::LogicalHeight(VI.height),style,
       &gSP.matrix.projection[0][0],&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0],gSP.viewport.vscale,gSP.viewport.vtrans,
       gScreenDepthScene,r,gScreenAttachmentClip)){
    gScreenAttachmentDraw=true;return;
   }
  }else originImage.Reset();
  const auto cursorShape=TextureGlow(*t);
  if(cursorShape==screen_attachment::Glow::Cursor&&gStageOverlay.RouteCursor(view,r,true,gScreenAttachmentClip)){
   gScreenAttachmentDraw=true;gScreenAttachmentCursor=true;static unsigned notes=0;if(notes++<4)LOG(LOG_MINIMAL,"1.14M CURSOR-SURFACE: four-corner texture follows source geometry under cursor; source frame/target/camera scoped");return;
  }
  // An existing depth-bearing camera in this exact source frame is mandatory.
  if(!gScreenActors.view.SameScope(view)||!gScreenActors.count){gOpticalRun.Reset();gScreenShadow.Reset();return;}
  screen_attachment::Glow shape=screen_attachment::Glow::None;
  const bool opticalTexture=!t->bHDTexture&&t->format==0&&t->size==3&&t->width>=8&&t->width<=128&&t->width==t->height&&(s1-s0)/t->width>.8f&&(s1-s0)/t->width<1.1f&&(t1-t0)/t->height>.8f&&(t1-t0)/t->height<1.1f;
  if(opticalTexture)shape=TextureGlow(*t);
  const auto opticalStyle=gDP.combine.mux^(gDP.otherMode._u64*1099511628211ULL);
  if(gOpticalRun.Accept(view,opticalStyle,shape,&r,gDP.primColor.a,opticalTexture)){
   camera::Matrix inverse,plane;if(camera_policy::Inverse(view.projection.data(),inverse)&&screen_geometry::RasterPlaneAtDepth(gSP.viewport.vscale,gSP.viewport.vtrans,1,plane)){
    gScreenAttachmentDraw=true;gScreenAttachmentLight=true;gEnvironmentDraw=true;
    for(unsigned eye=0;eye<2;++eye){camera::Matrix ray;if(!environment_mesh::RotationOnly(inverse,gNativeClipFromGameView[eye],ray)){gScreenAttachmentDraw=false;break;}gScreenAttachmentClip[eye]=camera::Multiply(ray,plane);}
   }
  }else{
   screen_attachment::Actor actor;const std::array<float,4>rgba{gDP.primColor.r,gDP.primColor.g,gDP.primColor.b,gDP.primColor.a};
   if(gScreenShadow.Route(view,r,(std::uint64_t(u32(t->name))<<32)^t->crc,rgba,gScreenActors,actor))gScreenAttachmentDraw=screen_attachment::LabelClip(actor,view,gScreenAttachmentClip);
  }
  if(gScreenAttachmentDraw){static unsigned lights=0,labels=0;auto&n=gScreenAttachmentLight?lights:labels;if(n++<6)LOG(LOG_MINIMAL,"1.13O SCREEN-ATTACHMENT %s source=[%.3f %.3f %.3f %.3f] same-frame native actor camera; original draw retained",gScreenAttachmentLight?"directional-light":"actor-label",r[0],r[1],r[2],r[3]);}
 }
 ~ScreenAttachmentScope(){gRoomLightQuad=previousQuad;gScreenAttachmentDraw=previous;gScreenAttachmentLight=previousLight;gScreenAttachmentCursor=previousCursor;gScreenAttachmentClip=previousClip;gEnvironmentDraw=environment;}
};
#include "NativeScreenAttachmentDepth.inl"

// Reuse the original natural HUD alpha for a cursor moved into native eyes;
// retain transparent centre and restore source blend plus private pass flag0.
struct ScreenCursorBlend {
 bool active=false,blend=false;GLint location=-1,old=0,src=0,dst=0,srcA=0,dstA=0;
 ScreenCursorBlend(GLint program,bool enabled){if(!enabled)return;location=UniformLocation(program,uniform_locations::Slot::HudPass);if(location<0)return;active=true;
  blend=glIsEnabled(GL_BLEND);glGetIntegerv(GL_BLEND_SRC_RGB,&src);glGetIntegerv(GL_BLEND_DST_RGB,&dst);glGetIntegerv(GL_BLEND_SRC_ALPHA,&srcA);glGetIntegerv(GL_BLEND_DST_ALPHA,&dstA);
  glEnable(GL_BLEND);glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);glUniform1i(location,1);
 }
 ~ScreenCursorBlend(){if(!active)return;glUniform1i(location,old);glBlendFuncSeparate(src,dst,srcA,dstA);if(!blend)glDisable(GL_BLEND);}
};
