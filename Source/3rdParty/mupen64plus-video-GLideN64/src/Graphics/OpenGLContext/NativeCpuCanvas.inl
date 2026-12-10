inline bool PaperLogoMode(){
 return ::rmgxr::paper_dialogue::StartupLogos(SharedRomKey(),{RDRAM,RDRAMSize+1U});
}

inline thread_local bool gCpuCanvasRasterWriter=false,gCpuCanvasSourceOnly=false;
struct CpuCanvasTriangleScope {
 bool oldWriter=gCpuCanvasRasterWriter,oldSource=gCpuCanvasSourceOnly;
 CpuCanvasTriangleScope(bool raster,unsigned route){
  gCpuCanvasRasterWriter=raster;
  gCpuCanvasSourceOnly=raster&&!overlay::gSharedPhase.world&&!overlay::gSharedPhase.geometry;
  if(raster&&route!=1)overlay::gSharedPhase.cpuCanvasUiScope=overlay::DmaMenuScope();
 }
 ~CpuCanvasTriangleScope(){gCpuCanvasRasterWriter=oldWriter;gCpuCanvasSourceOnly=oldSource;}
};
template<class Draw>inline bool DispatchCpuCanvasSource(unsigned route,Draw&&draw){
 if(!gCpuCanvasSourceOnly)return false;
 if(route!=1){CompatibilityAttempt(false,0);draw();}
 return true;
}
inline void InvalidateSourceCpuCanvas(::rmgxr::cpu_canvas::Cause why=::rmgxr::cpu_canvas::Cause::Unknown){
 if(auto*buffer=frameBufferList().findBuffer(gDP.colorImage.address)){
  // WorldPair is a routing decision, not a source geometry writer: stale RSP
  // state can route a real RDP rectangle through the world path.
  if(why!=::rmgxr::cpu_canvas::Cause::WorldPair)buffer->m_rmgxrResidentRaster.InvalidateRaster();
  if(buffer->m_rmgxrCpuCanvas.width){static unsigned notes=0;if(notes++<24)LOG(LOG_MINIMAL,"1.08F CPU-CANVAS-LOSS target=%x width=%u lines=%u cause=%u serial=%llu",buffer->m_startAddress,buffer->m_rmgxrCpuCanvas.width,buffer->m_rmgxrCpuCanvas.lines,unsigned(why),static_cast<unsigned long long>(gDirectSerial));}
  buffer->m_rmgxrCpuCanvas.Invalidate(why);
 }
}
template<class Params>inline void ObserveCpuCanvasTriangle(const Params&p,bool raster,unsigned flags){
 // Route1 reuses raw vertices for the eyes before desktop clipping. It never
 // invokes the original source callback, even if those vertices are world3D.
 if(p.rmgxrRoute==1){
  static unsigned notes=0;if(notes++<4)LOG(LOG_MINIMAL,"1.08H CPU-CANVAS-PRECLIP route1 is eye-only; original source provenance unchanged");
  return;
 }
 auto*buffer=frameBufferList().findBuffer(gDP.colorImage.address);if(!buffer)return;
 auto&c=buffer->m_rmgxrCpuCanvas;
 auto& rasterSurface=buffer->m_rmgxrResidentRaster;
 if(rasterSurface.paperLogo)rasterSurface.ObservePaperLogo(PaperLogoMode(),false);
 rasterSurface.InvalidateRaster(); // Every original triangle, including UI.
 if(c.width&&!raster){
  static unsigned rejected=0;if(rejected++<24)LOG(LOG_MINIMAL,"1.08I CPU-ORTHO-REJECT target=%x VI=%ux%u color-width=%u uploaded=%ux%u cycle=%u depth=%u/%u target-gate=%u flat=%u pixel-lens=%u flags=%x",gDP.colorImage.address,VI.width,VI.height,gDP.colorImage.width,c.width,c.lines,unsigned(gDP.otherMode.cycleType),unsigned(gDP.otherMode.depthCompare),unsigned(gDP.otherMode.depthUpdate),unsigned(overlay::GenericTargetGate()),unsigned(::rmgxr::cpu_canvas::FlatVertices(p)),unsigned(::rmgxr::cpu_canvas::ScreenLens(&gSP.matrix.projection[0][0],VI.width,VI.height)),flags);
  c.triangleFlags=flags;c.triangleCount=p.verticesCount;
  const auto*l=&gSP.matrix.projection[0][0];c.triangleLens={l[0],l[5],l[11],l[15]};
  if(p.vertices&&p.verticesCount&&p.verticesCount<=65536){
   c.triangleWZ={p.vertices[0].w,p.vertices[0].w,p.vertices[0].z,p.vertices[0].z};
   for(unsigned i=1;i<p.verticesCount;++i){const auto&v=p.vertices[i];c.triangleWZ[0]=std::min(c.triangleWZ[0],v.w);c.triangleWZ[1]=std::max(c.triangleWZ[1],v.w);c.triangleWZ[2]=std::min(c.triangleWZ[2],v.z);c.triangleWZ[3]=std::max(c.triangleWZ[3],v.z);}
  }
 }
 if(!raster)InvalidateSourceCpuCanvas(::rmgxr::cpu_canvas::Cause::Triangles);
 else if(c.width){static unsigned notes=0;if(notes++<6)LOG(LOG_MINIMAL,"1.08G CPU-RASTER-WRITER kept decoded source image/screen UI; target=%x flags=%x count=%u",buffer->m_startAddress,flags,p.verticesCount);}
}
inline void ObserveCpuCanvasWorld(two_d::Role role,unsigned route){
 if(role==two_d::Role::World&&route!=1&&!gCpuCanvasRasterWriter)InvalidateSourceCpuCanvas(::rmgxr::cpu_canvas::Cause::WorldPair);
}

template<class Params>inline void ObserveResidentRasterRect(const Params&p){
 if(p.rmgxrCopyPass||p.rmgxrCpuPresentation)return;
 auto*buffer=frameBufferList().findBuffer(gDP.colorImage.address);if(!buffer)return;
 auto&surface=buffer->m_rmgxrResidentRaster;
 const unsigned h=two_d::LogicalHeight(VI.height);
 const bool main=buffer->m_startAddress==gDP.colorImage.address&&buffer->m_width==VI.width&&gDP.colorImage.width==VI.width&&gDP.colorImage.address!=gDP.depthImageAddress;
 if(p.rmgxrSourceClear){
  if(main&&!manual_draw::current.active){
   surface.Clear(VI.width,h);
   surface.ObservePaperLogo(PaperLogoMode(),true);
  }else surface.Reset();
  return; // FILL ignores stale texture/depth state; proof was checked at source.
 }
 if(surface.paperLogo)surface.ObservePaperLogo(PaperLogoMode(),false);
 bool safe=main&&!manual_draw::current.active&&!p.rmgxrRasterWorld&&!gDP.otherMode.depthCompare&&!gDP.otherMode.depthUpdate&&p.vertices&&p.verticesCount==4;
 if(p.texrect)for(unsigned t=0;t<2;++t)if(p.combiner&&p.combiner->usesTile(t)&&(!gSP.textureTile[t]||gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL))safe=false;
 std::array<float,4>r{};
 if(safe){r={p.vertices[0].x,p.vertices[0].y,p.vertices[3].x,p.vertices[3].y};for(unsigned i=0;i<4;++i)if(!std::isfinite(p.vertices[i].z)||!std::isfinite(p.vertices[i].w)||p.vertices[i].z!=0||p.vertices[i].w!=1)safe=false;}
 surface.Rect(VI.width,h,r,p.texrect,safe);
}

inline bool PresentedResidentTitleCard(const FrameBuffer* buffer){
 // Use the allocation actually copied to the desktop. Draws to another buffer
 // can start the next image without changing the displayed card.
 return overlay::SharedCandidate()&&buffer&&buffer->m_isMainBuffer&&
        !buffer->m_isDepthBuffer&&buffer->m_width==VI.width&&
        (buffer->m_rmgxrResidentRaster.paperLogo||
         buffer->m_rmgxrResidentRaster.TitleCard(VI.width,two_d::LogicalHeight(VI.height)));
}

inline bool CompleteResidentRaster(){
 if(!overlay::SharedCandidate())return false;
 const auto*buffer=frameBufferList().findBuffer(gDP.colorImage.address);
 return buffer&&buffer->m_startAddress==gDP.colorImage.address&&buffer->m_isMainBuffer&&!buffer->m_isDepthBuffer&&buffer->m_width==VI.width&&
  buffer->m_rmgxrResidentRaster.Complete(VI.width,two_d::LogicalHeight(VI.height));
}
