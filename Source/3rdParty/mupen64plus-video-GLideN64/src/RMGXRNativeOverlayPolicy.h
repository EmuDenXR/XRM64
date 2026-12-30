#pragma once
#include "RMGXRFrameEnvironment.h"
#include "Graphics/OpenGLContext/RMGXRCameraProjectionFactor.h"
#include "RMGXRFrameBaseColor.h"
#include "RMGXRSourceEpoch.h"
#include <cmath>
#include <cstdlib>
#include <cstring>
#include "RMGXR2DSemantics.h"
#include "RMGXRDK64Counter.h"
#include "RMGXRCpuRasterCanvas.h"
#include "RMGXRSharedRasterPolicy.h"
#include "RMGXRSceneViewport.h"
#include "RMGXRGradientBackdrop.h"
#include "Graphics/OpenGLContext/RMGXRDirectRasterMapping.h"
#include "Graphics/OpenGLContext/RMGXRSparseSky.h"
#include "N64.h"
#include "gSP.h"
#include "VI.h"
#include "gDP.h"
#include "Log.h"
#include "RMGXRInspectorRoutes.h"




namespace rmgxr::overlay {
// Shared draw classification; obsolete per-ROM rendering profiles are removed.
inline bool Shared2DEnabled(){const char*f=rmgxr::frame_environment::Get(rmgxr::frame_environment::Key::SHARED_2D);return f&&f[0]=='1';}
// Existing verified families retain their classifiers, opt-outs and region
// guards. The shared recognizer is for source evidence in unprofiled games.

inline bool SharedCandidate(){return Shared2DEnabled();}
inline bool ReflectedSceneViewport(){
 // Historical name retained for callers; both proved secondary-camera families.
 return SharedCandidate()&&scene_viewport::Secondary(VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,
     gSP.viewport.vscale,gSP.viewport.vtrans,{float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)},&gSP.matrix.projection[0][0]);
}
inline bool WideUiBatch(){return SharedCandidate();}
inline bool PixelUI(){return Shared2DEnabled()&&two_d::PixelOrtho(&gSP.matrix.projection[0][0],VI.width,VI.height);}
inline two_d::UiGate GenericTargetGate(){return two_d::TargetGate({VI.width,VI.height,gDP.colorImage.width,
    gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),
    bool(gDP.otherMode.depthCompare),bool(gDP.otherMode.depthUpdate)});}
inline bool GenericUiTarget(){return GenericTargetGate()==two_d::UiGate::Eligible;}
inline two_d::UiGate SharedUiGate(){
    if(!Shared2DEnabled())return two_d::UiGate::Disabled;

    const auto target=GenericTargetGate();if(target!=two_d::UiGate::Eligible)return target;
    return PixelUI()?two_d::UiGate::Eligible:two_d::UiGate::Projection;
}

inline shared_raster::Phase gSharedPhase{};
inline shared_raster::CanvasHistory gSharedCanvas{};
inline retained_menu::History gRetainedMenu{};
inline raster_text_menu::History gRasterTextMenu;
inline screen_object::RowHistory gScreenObjectRows{};
inline std::uint64_t ScreenObjectGame(){std::uint64_t key=0;if(HEADER)std::memcpy(&key,HEADER+0x10,sizeof(key));return key;}
inline void FinishScreenObjectFrame(){gScreenObjectRows.Observe(gSharedPhase.screenObjects);}
inline std::uint64_t DmaMenuScope(){return (std::uint64_t(gDP.colorImage.address)<<32)|(std::uint64_t(VI.width)<<16)|VI.height;}
inline bool DmaMenuStageActive(){return gSharedPhase.dmaMenuCanvas&&gSharedPhase.dmaStageValid&&!gSharedPhase.world&&gSharedPhase.dmaMenuScope==DmaMenuScope();}
// A complete CPU-initialized color surface can receive partial UI updates.
// Copy its final original RGB only while it has no subsequent geometry writer.
template<class Buffer>inline bool CompleteCpuRasterMenu(const Buffer*buffer){
 return SharedCandidate()&&buffer&&buffer->m_isMainBuffer&&!buffer->m_isDepthBuffer&&
  buffer->m_startAddress==gDP.colorImage.address&&buffer->m_width==VI.width&&
  buffer->m_rmgxrCpuCanvas.Complete(VI.width,VI.height,buffer->m_height)&&
  gSharedPhase.cpuCanvasUiScope==DmaMenuScope()&&!gSharedPhase.world&&!gSharedPhase.geometry;
}
template<class Buffer>inline void ObserveCpuRasterUi(const Buffer*buffer,bool sourceTexrect,bool ui){
 if(!sourceTexrect||!ui||!buffer||!SharedCandidate()||!GenericUiTarget()||
    !cpu_canvas::ScreenLens(&gSP.matrix.projection[0][0],VI.width,VI.height)||
    !buffer->m_rmgxrCpuCanvas.Complete(VI.width,VI.height,buffer->m_height))return;
 gSharedPhase.cpuCanvasUiScope=DmaMenuScope();
}
// CPU-uploaded video may have no source RDP draw at all. Validate the image
// selected by VI at publication, including its standard row-aligned crop.
template<class Buffer>inline bool CompleteCpuRasterDisplay(const Buffer*buffer,unsigned origin,unsigned realHeight){
 if(!SharedCandidate()||!buffer||!buffer->m_isMainBuffer||buffer->m_isDepthBuffer||buffer->m_width!=VI.width||
    buffer->m_size<2||buffer->m_size>3||!realHeight||gSharedPhase.world||gSharedPhase.geometry||
    !buffer->m_rmgxrCpuCanvas.Complete(VI.width,VI.height,buffer->m_height)||
    origin<buffer->m_startAddress||origin>buffer->m_endAddress)return false;
 const unsigned stride=buffer->m_width*(1U<<(buffer->m_size-1)),offset=origin-buffer->m_startAddress;
 if(!stride||offset%stride||offset/stride>2)return false;
 const auto rows=offset/stride+realHeight;
 return rows<=buffer->m_height&&rows<=buffer->m_rmgxrCpuCanvas.lines&&
    std::uint64_t(buffer->m_startAddress)+std::uint64_t(rows)*stride<=std::uint64_t(buffer->m_endAddress)+1;
}
// Raw RSP triangles may already be flat clip vertices under a pixel camera,
// without the CPU screen-space marker. Require the live full CPU surface too.
template<class Buffer,class Params>inline bool CpuOrthoCanvas(const Buffer*buffer,const Params&p){
 return SharedCandidate()&&buffer&&!buffer->m_isDepthBuffer&&GenericUiTarget()&&
  buffer->m_startAddress==gDP.colorImage.address&&buffer->m_width==VI.width&&
  buffer->m_rmgxrCpuCanvas.width==VI.width&&buffer->m_rmgxrCpuCanvas.lines>=two_d::LogicalHeight(VI.height)&&
  cpu_canvas::ScreenLens(&gSP.matrix.projection[0][0],VI.width,VI.height)&&cpu_canvas::FlatVertices(p);
}
inline void BlockRasterTextMenuPrimitive(){
 if(SharedCandidate()&&gDP.colorImage.width==VI.width&&gDP.colorImage.address!=gDP.depthImageAddress)gSharedPhase.rasterTextMenu.blocked=true;
}
template<class Params>inline void ObserveRasterTextMenu(const Params&p,bool manual){
 if(!SharedCandidate()||p.rmgxrCopyPass||p.rmgxrCpuPresentation||!p.vertices||p.verticesCount!=4)return;
 auto&e=gSharedPhase.rasterTextMenu;
 if(gDP.colorImage.width==VI.width&&gDP.colorImage.address!=gDP.depthImageAddress&&(gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate)){e.blocked=true;return;}
 if(manual){e.blocked=true;return;}
 if(gDP.colorImage.width!=VI.width||gDP.colorImage.address==gDP.depthImageAddress)return;
 if(p.rmgxrSourceClear){e.initialization=true;return;}
 ++e.rasterWrites;
 if(two_d::SourceRasterGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),bool(gDP.otherMode.depthCompare),bool(gDP.otherMode.depthUpdate)})!=two_d::UiGate::Eligible)return;
 std::array<float,4>r{1e30f,1e30f,-1e30f,-1e30f};
 for(unsigned i=0;i<4;++i){const auto&v=p.vertices[i];if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w)||std::abs(v.w-1)>.00001f||std::abs(v.z)>.00001f)return;r[0]=std::min(r[0],v.x);r[1]=std::min(r[1],v.y);r[2]=std::max(r[2],v.x);r[3]=std::max(r[3],v.y);}
 unsigned kind=2;
 if(p.texrect){
  for(unsigned i=0;i<2;++i)if(gSP.textureTile[i]&&gSP.textureTile[i]->textureMode!=TEXTUREMODE_NORMAL){e.blocked=true;return;}
  const auto format=gDP.textureImage.format;
  if((format==G_IM_FMT_I||format==G_IM_FMT_IA)&&p.rmgxrHud)kind=0;
  else if(format==G_IM_FMT_RGBA||format==G_IM_FMT_CI)kind=1;
  else return;
 }else if(gDP.otherMode.cycleType==G_CYC_FILL)return;
 e.Observe(DmaMenuScope(),VI.width,two_d::LogicalHeight(VI.height),r,kind);
}
template<class Params>inline void ObserveRetainedMenuUi(const Params&p,bool manual){
 if(!SharedCandidate()||p.rmgxrCopyPass||p.rmgxrCpuPresentation||!p.vertices||p.verticesCount!=4)return;
 auto&e=gSharedPhase.retainedMenuUi;
 const bool camera=cpu_canvas::ScreenLens(&gSP.matrix.projection[0][0],VI.width,VI.height);
 const bool textured=p.texrect&&p.rmgxrHud;
 const bool fill=!p.texrect&&gDP.otherMode.cycleType==G_CYC_FILL;
 if(!textured&&!fill)return;
 if(manual){e.blocked=true;return;}
 float l=p.vertices[0].x,t=p.vertices[0].y,r=l,b=t;
 for(unsigned i=0;i<4;++i){const auto&v=p.vertices[i];if(!std::isfinite(v.x)||!std::isfinite(v.y))return;l=std::min(l,v.x);r=std::max(r,v.x);t=std::min(t,v.y);b=std::max(b,v.y);}
 unsigned cycle=gDP.otherMode.cycleType;
 if(fill){
  // A bounded opaque panel after explicit screen UI is not a full-buffer or
  // depth clear. Record original coverage only; do not invent an opaque draw.
  if(!camera||(!(e.screen&&e.draws)&&!gRetainedMenu.active)||gSharedPhase.world||gSharedPhase.geometry||
     gDP.otherMode.depthSource!=G_ZS_PIXEL||!std::isfinite(gDP.rectColor.a)||gDP.rectColor.a<.999f||
     (gDP.colorImage.size!=G_IM_SIZ_16b&&gDP.colorImage.size!=G_IM_SIZ_32b)||
     (gDP.colorImage.size==G_IM_SIZ_16b&&(gDP.fillColor.color>>16)!=(gDP.fillColor.color&0xffffU))||
     !two_d::Rect(l,t,r,b,VI.width,VI.height)||r-l<VI.width/8.f||b-t<two_d::LogicalHeight(VI.height)/32.f)return;
  cycle=G_CYC_1CYCLE;
 }
 const auto gate=two_d::SourceRasterGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,cycle,bool(gDP.otherMode.depthCompare),bool(gDP.otherMode.depthUpdate)});
 if(gate!=two_d::UiGate::Eligible)return;
 const bool screen=p.rmgxrSampledPanelUi||camera;
 const float clip[]{float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)};
 const auto before=e.draws;e.Observe(DmaMenuScope(),VI.width,two_d::LogicalHeight(VI.height),l,t,r,b,clip,screen);
 if(fill&&e.draws>before)++e.fills;
}

template<class Buffer>inline bool FinishRetainedMenu(const Buffer*buffer,bool sourceDraws){
 const bool complete=SharedCandidate()&&buffer&&buffer->m_isMainBuffer&&!buffer->m_isDepthBuffer&&
  buffer->m_startAddress==gDP.colorImage.address&&buffer->m_width==VI.width&&
  buffer->m_rmgxrCpuCanvas.CompleteImage(VI.width,VI.height,buffer->m_height);
 return gRetainedMenu.EndFrame(sourceDraws,ScreenObjectGame(),VI.width,two_d::LogicalHeight(VI.height),
  gSharedPhase.retainedMenuUi,complete,gSharedPhase.world||gSharedPhase.geometry,DmaMenuScope());
}
inline bool SpriteCanvasActive(){return gSharedPhase.spriteCanvas&&!gSharedPhase.world&&gSharedPhase.spriteCanvasScope==DmaMenuScope();}
// Same-epoch screen labels establish a menu before its wide image rows and
// flat vector canvas. Actual world/depth evidence immediately closes this route.
inline bool RasterMenuPrefix(){
 const auto&e=gSharedPhase.retainedMenuUi;
 return SharedCandidate()&&!gSharedPhase.world&&!gSharedPhase.geometry&&!gSharedPhase.depthWorld&&
  e.scope==DmaMenuScope()&&e.screen&&!e.blocked&&e.draws>=16&&e.cells.count()>=8;
}
inline bool PlanarMiniMapCamera(bool rasterFill=false);
inline bool RasterMenuArtwork(float x0,float y0,float x1,float y1,bool fill=false){
 if(!RasterMenuPrefix()||gDP.colorImage.width!=VI.width||gDP.colorImage.address==gDP.depthImageAddress||
    gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||gDP.otherMode.depthSource!=G_ZS_PIXEL||
    (fill?gDP.otherMode.cycleType!=G_CYC_FILL:gDP.otherMode.cycleType>G_CYC_2CYCLE))return false;
 if(!cpu_canvas::ScreenLens(&gSP.matrix.projection[0][0],VI.width,VI.height)&&!(fill&&PlanarMiniMapCamera(true)))return false;
 const float w=VI.width,h=two_d::LogicalHeight(VI.height);
 for(float f:{x0,y0,x1,y1})if(!std::isfinite(f))return false;
 return x0>=0&&y0>=0&&x0<w&&y0<h&&x1<=w+4&&y1<=h+4&&x1>x0&&y1>y0&&(x1-x0)*(y1-y0)<w*h*.9f;
}
inline bool ScreenImageUiActive(){return !gSharedPhase.world&&gSharedPhase.screenImageUiScope!=0&&gSharedPhase.screenImageUiScope==DmaMenuScope();}
inline bool SpriteRasterCanvasActive(){return gSharedPhase.spriteRasterScope==DmaMenuScope()&&gSharedPhase.spriteRasterCells.count()>=154;}
// A complete COPY canvas already routed as screen UI must retain subsequent
// raster artwork on that surface; a proved background/world keeps its role.
inline bool RasterHudCanvasActive(){return !gSharedPhase.world&&!gSharedPhase.background&&gSharedPhase.spriteRasterHudCanvas&&SpriteRasterCanvasActive();}
// Depthless raster sprites inside a proved mixed sprite scene belong to its
// game-view plane, not the final HUD. Pixel-camera labels remain ordinary HUD.
inline bool SpriteWorldRaster(){
 if(!SharedCandidate()||!gSharedPhase.world||!gSharedPhase.spriteCanvasDrained||!gSharedPhase.spriteCanvas||
    gSharedPhase.spriteCanvasScope!=DmaMenuScope()||two_d::SourceRasterGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),bool(gDP.otherMode.depthCompare),bool(gDP.otherMode.depthUpdate)})!=two_d::UiGate::Eligible||PixelUI()||
    gDP.otherMode.depthSource!=G_ZS_PIXEL||gDP.otherMode.alphaCompare!=G_AC_THRESHOLD||
    (gSP.geometryMode&(G_LIGHTING|G_FOG)))return false;
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return false;
 const float*m=&gSP.matrix.projection[0][0];for(unsigned i=0;i<16;++i)if(!std::isfinite(m[i])||std::abs(m[i]-gSharedPhase.spriteCanvasProjection[i])>.000001f)return false;
 return std::isfinite(gSharedPhase.spriteCanvasW)&&gSharedPhase.spriteCanvasW>0&&std::isfinite(gSharedPhase.spriteCanvasZ);
}
// Coverage is relative to the authored visible scissor. Inset menus/images do
// not have to fill cells deliberately excluded by their original black border.
inline bool VisibleRasterCanvasCovered(){
 if(gSharedPhase.spriteRasterScope!=DmaMenuScope())return false;
 const float w=VI.width,h=two_d::LogicalHeight(VI.height),l=gDP.scissor.ulx,t=gDP.scissor.uly,r=gDP.scissor.lrx,b=gDP.scissor.lry;
 if(w<64||h<64||l<0||t<0||r>w||b>h||r-l<w*.75f||b-t<h*.75f||std::abs(l+r-w)>2||std::abs(t+b-h)>2)return false;
 unsigned visible=0;for(unsigned y=0;y<12;++y)for(unsigned x=0;x<16;++x){const float px=(x+.5f)*w/16,py=(y+.5f)*h/12;if(px>=l&&px<r&&py>=t&&py<b){++visible;if(!gSharedPhase.spriteRasterCells[y*16+x])return false;}}
 return visible>=96;
}
inline void AccumulateScreenCanvas(float x0,float y0,float x1,float y1){
 const auto scope=DmaMenuScope();if(gSharedPhase.spriteRasterScope==scope&&SpriteRasterCanvasActive())return;
 if(gSharedPhase.spriteRasterScope!=scope){gSharedPhase.spriteRasterCells.reset();gSharedPhase.spriteRasterScope=scope;gSharedPhase.spriteRasterHudCanvas=false;gSharedPhase.pixelCanvas=gSharedPhase.pixelCanvasDrained=false;gSharedPhase.pixelCanvasScope=0;}
 for(unsigned y=0;y<12;++y)for(unsigned x=0;x<16;++x){const float px=(x+.5f)*VI.width/16,py=(y+.5f)*two_d::LogicalHeight(VI.height)/12;
  if(px>=x0&&px<x1&&py>=y0&&py<y1&&px>=gDP.scissor.ulx&&px<gDP.scissor.lrx&&py>=gDP.scissor.uly&&py<gDP.scissor.lry)gSharedPhase.spriteRasterCells.set(y*16+x);
 }
 if(!gSharedPhase.world&&!gSharedPhase.pixelCanvas&&PixelUI()&&(SpriteRasterCanvasActive()||VisibleRasterCanvasCovered())){gSharedPhase.pixelCanvas=true;gSharedPhase.pixelCanvasScope=scope;}
 // Latch at COPY proof; subsequent RDP rectangles may inherit a new RSP lens.
 if(SpriteRasterCanvasActive()&&!gSharedPhase.background&&PixelUI())gSharedPhase.spriteRasterHudCanvas=true;
}
inline void ObserveSpriteRasterCanvas(float x0,float y0,float x1,float y1,bool textured,bool feedback){
 if(!SharedCandidate()||gSharedPhase.world||!textured||feedback||
    (gDP.otherMode.cycleType!=G_CYC_COPY&&(!PixelUI()||gDP.otherMode.cycleType>G_CYC_2CYCLE))||
    gDP.otherMode.depthSource!=G_ZS_PIXEL)return;
 if(two_d::SourceRasterGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,
    unsigned(gDP.otherMode.cycleType),bool(gDP.otherMode.depthCompare),bool(gDP.otherMode.depthUpdate)})!=two_d::UiGate::Eligible)return;
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return;
 for(float v:{x0,y0,x1,y1})if(!std::isfinite(v))return;
 if(x1<=x0||y1<=y0)return;
 AccumulateScreenCanvas(x0,y0,x1,y1);
}
inline bool HudRect(float x0,float y0,float x1,float y1,bool textured,bool background,bool framebuffer);
inline bool PrimitiveForegroundRect(float x0,float y0,float x1,float y1,bool framebuffer);
inline std::uint64_t ScreenFamily(){
    std::uint64_t hash=1469598103934665603ULL;
    const auto add=[&](std::uint64_t value){hash^=value;hash*=1099511628211ULL;};
    add(gDP.combine.mux);add(gDP.otherMode._u64);add(gSP.geometryMode);
    add(gDP.textureImage.format);add(gDP.textureImage.size);add(VI.width);add(VI.height);
    for(const auto&row:gSP.matrix.projection)for(float v:row){std::uint32_t bits;std::memcpy(&bits,&v,sizeof(bits));add(bits);}
    return hash;
}
// High-resolution screen presentation with a translated, reflected W camera.
// This lens is distinct from a normal perspective world or pixel-ortho scene.
inline bool ShiftedScreenStageLens(){
 if(!SharedCandidate()||VI.width<512||two_d::LogicalHeight(VI.height)<384||gDP.colorImage.width!=VI.width||gDP.colorImage.address==gDP.depthImageAddress)return false;
 const float*m=&gSP.matrix.projection[0][0];for(unsigned i=0;i<16;++i)if(!std::isfinite(m[i]))return false;
 for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,12U,13U})if(std::abs(m[i])>.0001f)return false;
 return m[0]>2&&m[5]<-2&&m[10]>1&&std::abs(m[11]-1)<.0001f&&m[14]>0&&m[15]>=8;
}
// Only the new RDP bookkeeping accepts an authored half-resolution RSP
// canvas. Existing world/sky/UI projection classification remains unchanged.
inline bool AssembledRasterProjection(){
 const float*p=&gSP.matrix.projection[0][0];
 return two_d::HomogeneousPixelOrtho(p,VI.width,VI.height)||
  (VI.width%2==0&&VI.height%2==0&&two_d::HomogeneousPixelOrtho(p,VI.width/2,VI.height/2));
}
// Observe actual submitted rectangles, including non-textured FILL clears.
// Call after BeginSourceEpoch: resetting the image must precede its clear proof.
template<class Params>inline void ObserveModelBackdropRect(const Params&p){
 auto&pending=gSharedPhase.modelBackdrop;pending.mask=pending.border=false;
 if(!SharedCandidate()||p.rmgxrCopyPass||p.verticesCount!=4||!p.vertices||gDP.colorImage.width!=VI.width||gDP.colorImage.address==gDP.depthImageAddress||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate)return;
 std::array<float,4>r{p.vertices[0].x,p.vertices[0].y,p.vertices[0].x,p.vertices[0].y};
 for(unsigned v=0;v<4;++v){if(!std::isfinite(p.vertices[v].x)||!std::isfinite(p.vertices[v].y))return;r[0]=std::min(r[0],p.vertices[v].x);r[1]=std::min(r[1],p.vertices[v].y);r[2]=std::max(r[2],p.vertices[v].x);r[3]=std::max(r[3],p.vertices[v].y);}
 const bool intensity=gDP.textureImage.format==G_IM_FMT_I||gDP.textureImage.format==G_IM_FMT_IA;
 if(p.texrect)for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode==TEXTUREMODE_FRAMEBUFFER)return;
 const bool black=gDP.primColor.r==0&&gDP.primColor.g==0&&gDP.primColor.b==0&&gDP.primColor.a>0;
 const bool blackFill=!p.texrect&&gDP.otherMode.cycleType==G_CYC_FILL&&gDP.rectColor.r==0&&gDP.rectColor.g==0&&gDP.rectColor.b==0&&gDP.rectColor.a==1;
 if(pending.color==gDP.colorImage.address){pending.mask=p.texrect&&intensity&&black&&gDP.otherMode.cycleType<=G_CYC_2CYCLE&&pending.MaskShape(r);pending.border=blackFill&&pending.BorderShape(r);}
 if(!AssembledRasterProjection())return;
 const bool clear=!p.texrect&&gDP.otherMode.cycleType==G_CYC_FILL;
 const bool effect=p.texrect&&gDP.otherMode.cycleType<=G_CYC_2CYCLE&&gDP.primColor.a>0&&gDP.primColor.a<.99f&&intensity;
 if(clear||effect)pending.Observe(gDP.colorImage.address,VI.width,two_d::LogicalHeight(VI.height),r,clear,effect);
}
inline bool EncodedRasterHud(float x0,float y0,float x1,float y1,bool feedback){
 if(!SharedCandidate()||feedback||!GenericUiTarget()||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||gDP.otherMode.depthSource!=G_ZS_PIXEL||gDP.otherMode.cycleType>G_CYC_2CYCLE||gSP.matrix.modelViewi>=32||!encoded_raster::Camera(&gSP.matrix.projection[0][0],&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0]))return false;
 for(unsigned i=0;i<2;++i)if(gSP.textureTile[i]&&gSP.textureTile[i]->textureMode!=TEXTUREMODE_NORMAL)return false;
 const float height=two_d::LogicalHeight(VI.height);for(float v:{x0,y0,x1,y1})if(!std::isfinite(v))return false;
 return x0>=0&&y0>=0&&x1>x0&&y1>y0&&x1<=VI.width&&y1<=height&&x1-x0<=VI.width*.3f&&y1-y0<=height*.3f;
}
inline bool SharedBackdrop(float x0,float y0,float x1,float y1,bool textured,bool explicitBackground,bool feedback){
    if(!SharedCandidate())return false;
    if(textured&&!feedback&&gDP.colorImage.width==VI.width&&gDP.colorImage.address!=gDP.depthImageAddress&&
       !gDP.otherMode.depthCompare&&!gDP.otherMode.depthUpdate&&gDP.otherMode.cycleType<=G_CYC_2CYCLE&&
       AssembledRasterProjection())
        gSharedPhase.rasterCanvas.Rect(gDP.colorImage.address,VI.width,two_d::LogicalHeight(VI.height),{x0,y0,x1,y1},
            {float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)});
    if(ShiftedScreenStageLens()&&!explicitBackground&&HudRect(x0,y0,x1,y1,textured,false,feedback)){gSharedPhase.explicitUi=true;return false;}
    ObserveSpriteRasterCanvas(x0,y0,x1,y1,textured,feedback);
    if(textured&&PrimitiveForegroundRect(x0,y0,x1,y1,feedback))return false;
    if(ScreenImageUiActive()&&HudRect(x0,y0,x1,y1,textured,false,feedback))return false;
    // A proved source-screen 3D menu is already presentation content even
    // though it deliberately never marks native world. Its later text must not
    // win both UI and early-backdrop evidence and disappear behind that menu.
    if((DmaMenuStageActive()||SpriteCanvasActive()||RasterHudCanvasActive())&&!explicitBackground&&HudRect(x0,y0,x1,y1,textured,false,feedback))return false;
    if(gDP.otherMode.depthSource==G_ZS_PIXEL&&shared_raster::ExplicitBackdropRow(gSharedPhase,
        {VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),bool(gDP.otherMode.depthCompare),bool(gDP.otherMode.depthUpdate)},
        textured,feedback,explicitBackground,x0,y0,x1,y1,
        {float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)}))return true;
    // Classify the visible portion of bounded edge tiles. Keep the original
    // vertices and UVs; the source scissor performs the actual pixel clipping.
    if(x0>=0&&y0>=0&&x0<VI.width&&y0<VI.height&&x1>x0&&y1>y0&&
       x1-x0<=VI.width*.5f&&y1-y0<=VI.height*.25f&&
       x1<=VI.width*1.5f&&y1<=VI.height*1.25f){
        x1=std::min(x1,float(VI.width));y1=std::min(y1,float(VI.height));
    }
    const bool earlyBackdrop=shared_raster::EarlyBackdrop(gSharedPhase,{VI.width,VI.height,gDP.colorImage.width,
        gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),
        bool(gDP.otherMode.depthCompare),bool(gDP.otherMode.depthUpdate)},textured,feedback,explicitBackground,two_d::HomogeneousPixelOrtho(&gSP.matrix.projection[0][0],VI.width,VI.height),x0,y0,x1,y1,
        {gDP.textureImage.width,gDP.textureImage.format==G_IM_FMT_CI&&gDP.textureImage.size==G_IM_SIZ_8b,gDP.otherMode.alphaCompare!=G_AC_NONE},DmaMenuScope());
    if(earlyBackdrop)gSharedPhase.ObserveBackdropScope(DmaMenuScope());
    return earlyBackdrop;
}
// Original RDP image rows may arrive before or after native geometry. Their wide source,
// uniform UV scale, coverage blend and top-to-bottom sequence supply evidence
// independent of a stale RSP projection. Small labels cannot inherit the run.
inline bool CameraBackdropActive(){
 const auto scope=DmaMenuScope();
 for(unsigned i=0;i<3;++i)if(gSharedPhase.cameraBackdropViewport[i]!=gSP.viewport.vscale[i]||gSharedPhase.cameraBackdropViewport[i+3]!=gSP.viewport.vtrans[i])return false;
 if(gSharedPhase.cameraBackdropScissor!=std::array<float,4>{float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)})return false;
 return gSP.matrix.modelViewi<32&&gSharedPhase.cameraBackdropScope==scope&&gSharedPhase.BeforeTargetDepth(scope)&&
  std::equal(gSharedPhase.cameraBackdropProjection.begin(),gSharedPhase.cameraBackdropProjection.end(),&gSP.matrix.projection[0][0])&&
  std::equal(gSharedPhase.cameraBackdropModelView.begin(),gSharedPhase.cameraBackdropModelView.end(),&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0]);
}
inline bool CameraBackdropRaster(float x0,float y0,float x1,float y1,bool textured,bool background,bool feedback){
 const auto&m=gDP.otherMode;
 if(!SharedCandidate()||!textured||background||feedback||!CameraBackdropActive()||
    m.depthCompare||m.depthUpdate||m.depthSource!=G_ZS_PIXEL||gSP.matrix.modelViewi>=32)return false;
 if(two_d::SourceRasterGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(m.cycleType),bool(m.depthCompare),bool(m.depthUpdate)})!=two_d::UiGate::Eligible)return false;
 camera::Matrix lens;if(!camera::InversePerspective(&gSP.matrix.projection[0][0],lens))return false;
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return false;
 for(float v:{x0,y0,x1,y1})if(!std::isfinite(v))return false;
 return x1>x0&&y1>y0&&x0>=-1&&y0>=-1&&x1<=VI.width*1.5f&&y1<=1024;
}
inline bool PreDepthCopyBackdrop(float x0,float y0,float x1,float y1,bool textured,bool background,bool feedback,const float*uv){
 const auto&m=gDP.otherMode;bool normal=true;for(unsigned i=0;i<2;++i)if(gSP.textureTile[i]&&gSP.textureTile[i]->textureMode!=TEXTUREMODE_NORMAL)normal=false;
 const bool accepted=gSharedPhase.PreDepthCopyBand({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(m.cycleType),bool(m.depthCompare),bool(m.depthUpdate)},DmaMenuScope(),
  SharedCandidate()&&textured&&!background&&!feedback&&normal&&m.depthSource==G_ZS_PIXEL,x0,y0,x1,y1,
  {float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)},uv);
 return accepted;
}
inline bool RasterImageBackdrop(float x0,float y0,float x1,float y1,bool textured,bool background,bool feedback,const float*uv){
 const auto&m=gDP.otherMode;const auto*tile=gSP.textureTile[0];
 const bool coverage=m.cycleType==G_CYC_1CYCLE&&m.AAEnable&&m.imageRead&&m.cvgDest==0&&m.cvgXAlpha&&m.alphaCvgSel&&!m.forceBlender&&m.alphaCompare==G_AC_NONE&&
     m.c1_m1a==0&&m.c1_m1b==0&&m.c1_m2a==1&&m.c1_m2b==1;
 const bool eligible=SharedCandidate()&&textured&&!background&&!feedback&&
     gDP.textureImage.format==G_IM_FMT_RGBA&&gDP.textureImage.size==G_IM_SIZ_8b&&m.depthSource==G_ZS_PIXEL&&
     tile&&tile->textureMode==TEXTUREMODE_NORMAL&&coverage&&std::abs(gDP.scissor.ulx)<=1&&std::abs(gDP.scissor.uly)<=1&&
     std::abs(float(gDP.scissor.lrx)-VI.width)<=1&&std::abs(float(gDP.scissor.lry)-two_d::LogicalHeight(VI.height))<=1;
 return gSharedPhase.lateImageRows.Observe({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(m.cycleType),bool(m.depthCompare),bool(m.depthUpdate)},
     DmaMenuScope(),gDP.textureImage.address,gDP.textureImage.width,eligible,x0,y0,x1,y1,uv);
}
// Original solid RDP pixel marks before world geometry form an authored
// backdrop, independently of the stale RSP projection/texture registers.
// FILL clears remain source-only: only small visible pixel footprints qualify.
inline bool SharedPixelBackdrop(float x0,float y0,float x1,float y1){
    if(!SharedCandidate()||gSharedPhase.world||gDP.otherMode.cycleType!=G_CYC_FILL||
       gDP.otherMode.depthSource!=G_ZS_PIXEL)return false;
    if(two_d::TargetGate({VI.width,VI.height,gDP.colorImage.width,
        gDP.colorImage.address==gDP.depthImageAddress,0,
        bool(gDP.otherMode.depthCompare),bool(gDP.otherMode.depthUpdate)})!=two_d::UiGate::Eligible)return false;
    if(!std::isfinite(x0)||!std::isfinite(y0)||!std::isfinite(x1)||!std::isfinite(y1)||
       x1<=x0||y1<=y0||x1-x0>2||y1-y0>2)return false;
    return x0<gDP.scissor.lrx&&x1>gDP.scissor.ulx&&y0<gDP.scissor.lry&&y1>gDP.scissor.uly&&
        gDP.scissor.lrx>gDP.scissor.ulx&&gDP.scissor.lry>gDP.scissor.uly;
}
// Thin full-scissor FILL rows are authored raster artwork, not depth clears.
// Keep sparse star marks on their separate detector/instancing path.
// Solid RDP decoration inside an established raster canvas shares that image's
// plane. Texture/projection registers can still contain unrelated 3D state.
inline bool SharedCanvasFill(float x0,float y0,float x1,float y1){
 if(!SharedCandidate()||gSharedPhase.world||!gSharedPhase.background||!GenericUiTarget()||
    gDP.otherMode.depthSource!=G_ZS_PIXEL)return false;
 for(float value:{x0,y0,x1,y1})if(!std::isfinite(value))return false;
 return x1>x0&&y1>y0&&x0>=0&&y0>=0&&x1<=VI.width&&y1<=two_d::LogicalHeight(VI.height)&&
    x1-x0<=VI.width*.5f&&y1-y0<=two_d::LogicalHeight(VI.height)*.25f;
}
inline bool SharedFillRow(float x0,float y0,float x1,float y1){
    if(!SharedCandidate()||gSharedPhase.world||gDP.otherMode.cycleType!=G_CYC_FILL||
       gDP.otherMode.depthSource!=G_ZS_PIXEL||gDP.colorImage.address==gDP.depthImageAddress||
       gDP.colorImage.width!=VI.width||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate)return false;
    for(float v:{x0,y0,x1,y1})if(!std::isfinite(v))return false;
    const float width=gDP.scissor.lrx-gDP.scissor.ulx;
    return width>=VI.width*.75f&&x0>=0&&x1<=VI.width&&
        std::abs(x0-gDP.scissor.ulx)<=1&&std::abs(x1-gDP.scissor.lrx)<=1&&
        y1>y0&&y1-y0<=2&&y0>=gDP.scissor.uly&&y1<=gDP.scissor.lry;
}
// Small clipped screen cursors can inherit Z compare/write bits from the
// preceding world. Require independent local viewport/projection/scissor
// evidence; explicit primitive-depth sprites retain their world-depth gate.
inline bool LocalRasterCursor(float x0,float y0,float x1,float y1){
    if(gDP.otherMode.depthSource!=G_ZS_PIXEL||gDP.otherMode.alphaCompare!=G_AC_THRESHOLD||
       gDP.otherMode.cycleType>G_CYC_2CYCLE)return false;
    const float width=2*std::abs(gSP.viewport.vscale[0]),height=2*std::abs(gSP.viewport.vscale[1]);
    if(!std::isfinite(width)||!std::isfinite(height)||width<2||height<2||width>=VI.width*.5f||height>=VI.height*.5f)return false;
    const float*p=&gSP.matrix.projection[0][0];for(unsigned i=0;i<16;++i)if(!std::isfinite(p[i]))return false;
    for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,11U})if(std::abs(p[i])>.001f)return false;
    if(std::abs(p[15]-1)>.001f||std::abs(std::abs(p[0])*width-2)>.02f||std::abs(std::abs(p[5])*height-2)>.02f||
       !two_d::UnitOrigin(p[12])||!two_d::UnitOrigin(p[13]))return false;
    const float left=gSP.viewport.vtrans[0]-width*.5f,top=gSP.viewport.vtrans[1]-height*.5f;
    if(!std::isfinite(left)||!std::isfinite(top))return false;
    return std::abs(x0-left)<=1&&std::abs(y0-top)<=1&&std::abs(x1-left-width)<=1&&std::abs(y1-top-height)<=1&&
        std::abs(gDP.scissor.ulx-left)<=1&&std::abs(gDP.scissor.uly-top)<=1&&
        std::abs(gDP.scissor.lrx-left-width)<=1&&std::abs(gDP.scissor.lry-top-height)<=1;
}
// Source-pixel UI may be authored for the actual game viewport rather than
// VI row stride. Keep this local to HUD classification, never sky/world gates.
inline bool ViewportPixelUI(){
 if(!SharedCandidate()||VI.width<64||VI.height<64)return false;
 const float w=2*gSP.viewport.vscale[0],h=2*gSP.viewport.vscale[1];
 if(!std::isfinite(w)||!std::isfinite(h)||w<VI.width*.875f||w>VI.width+1.f||
    h<two_d::LogicalHeight(VI.height)*.875f||h>two_d::LogicalHeight(VI.height)+1.f)return false;
 if(std::abs(w-std::round(w))>.001f||std::abs(h-std::round(h))>.001f)return false;
 for(unsigned axis=0;axis<2;++axis)if(!std::isfinite(gSP.viewport.vtrans[axis])||
    std::abs(gSP.viewport.vtrans[axis]-gSP.viewport.vscale[axis])>.5f)return false;
 if(std::abs(float(gDP.scissor.ulx))>1||std::abs(float(gDP.scissor.uly))>1||
    std::abs(float(gDP.scissor.lrx)-w)>1||std::abs(float(gDP.scissor.lry)-h)>1)return false;
 return two_d::PixelOrtho(&gSP.matrix.projection[0][0],unsigned(std::round(w)),unsigned(std::round(h)));
}
inline bool DepthViewportHudRect(float x0,float y0,float x1,float y1,bool textured,bool background,bool framebuffer){
 if(!gSharedPhase.world||!textured||background||framebuffer||!ViewportPixelUI()||
    !gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||gDP.otherMode.depthSource!=G_ZS_PIXEL)return false;
 if(two_d::SourceRasterGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,
    unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible)return false;
 return two_d::Rect(x0,y0,x1,y1,VI.width,VI.height)&&x0>=gDP.scissor.ulx&&y0>=gDP.scissor.uly&&
    x1<=gDP.scissor.lrx&&y1<=gDP.scissor.lry;
}
// Explicit RDP rectangles with primitive-source depth are world billboards,
// not HUD. Reuse the native raster-depth unprojection only after proving a
// live perspective camera and original main-color depth-tested sprite state.
// Authored raster-image tiles at the primitive far sentinel can be emitted after
// the world with read-only depth. Preserve original source raster and UVs.
inline bool FarPrimitiveImageTile(float x0,float y0,float x1,float y1,bool texrect,bool background,bool framebuffer,const float*uv){
 const auto&c=gDP.combine;
 const bool textureOwned=(gDP.textureImage.format==G_IM_FMT_CI||gDP.textureImage.format==G_IM_FMT_RGBA)&&c.mRGB1==31&&c.aRGB1==1&&c.mA1==7&&c.aA1==1;
 if(!SharedCandidate()||!texrect||background||framebuffer||!uv||gDP.otherMode.cycleType!=G_CYC_1CYCLE||gDP.otherMode.depthSource!=G_ZS_PRIM||!gDP.otherMode.depthCompare||(gDP.otherMode.depthUpdate&&!textureOwned)||
    (gDP.textureImage.format!=G_IM_FMT_CI&&gDP.textureImage.format!=G_IM_FMT_RGBA&&gDP.textureImage.format!=G_IM_FMT_I&&gDP.textureImage.format!=G_IM_FMT_IA))return false;
 if(two_d::SourceRasterGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible)return false;
 for(unsigned tile=0;tile<2;++tile)if(gSP.textureTile[tile]&&gSP.textureTile[tile]->textureMode!=TEXTUREMODE_NORMAL)return false;
 const float height=two_d::LogicalHeight(VI.height),scale=gSP.viewport.vscale[2],centre=gSP.viewport.vtrans[2],z=gDP.primDepth.z,farEdge=centre+scale;
 for(float v:{x0,y0,x1,y1,scale,centre,z,gDP.primColor.a})if(!std::isfinite(v))return false;
 if(scale<=0||std::abs(centre-scale)>.00001f||farEdge<.98f||farEdge>1.001f||z<.99f||z<farEdge-.00001f||z>farEdge+1.f/512||(!textureOwned&&gDP.primColor.a<.999f)||x0<0||y0<0||x1>VI.width*1.25f||y1>height*1.25f||x1<=x0||y1<=y0||x1-x0>VI.width/3.f||y1-y0>height/3)return false;
 const float l=gDP.scissor.ulx,t=gDP.scissor.uly,r=gDP.scissor.lrx,b=gDP.scissor.lry;
 for(float v:{l,t,r,b})if(!std::isfinite(v))return false;
 // Bounded cinematic apertures crop both axes symmetrically. Coverage is
 // relative to the visible scissor, not a percentage of hidden black bars.
 if(l<0||t<0||r>VI.width||b>height||l>VI.width/8.f||t>height/8||r<VI.width*.875f||b<height*.875f||
    std::abs(l+r-VI.width)>4||std::abs(t+b-height)>4||x1<=l||x0>=r||y1<=t||y0>=b)return false;
 for(unsigned i=0;i<8;++i)if(!std::isfinite(uv[i]))return false;
 // Texture scale and authored mirroring do not change source depth ownership.
 // Require a nondegenerate axis-aligned UV rectangle; never resample/rewrite it.
 const float du=uv[2]-uv[0],dv=uv[5]-uv[1];
 if(std::abs(du)<.00001f||std::abs(dv)<.00001f||std::abs(uv[3]-uv[1])>.05f||std::abs(uv[4]-uv[0])>.05f||std::abs(uv[6]-uv[2])>.05f||std::abs(uv[7]-uv[5])>.05f)return false;
 if(!gSharedPhase.world&&!gSharedPhase.geometry)gSharedPhase.farRaster.Tile(DmaMenuScope(),{l,t,r,b},x0,y0,x1,y1);
 return true;
}
// Small source-near IA/I panels use a scaled single texture sample (0..1 UV),
// unlike ordinary pixel-sized glyphs and depth-bearing scene billboards.
inline bool NearScaledPrimitiveHud(float x0,float y0,float x1,float y1,bool texrect,bool background,bool framebuffer,const float*uv,bool sceneMask=false){
 const bool modalCanvas=(sceneMask&&gSharedPhase.world)||(!gSharedPhase.world&&!gSharedPhase.geometry&&gSharedPhase.farRaster.Complete());
 if(!SharedCandidate()||(!gSharedPhase.world&&!modalCanvas)||!texrect||background||framebuffer||!uv||gDP.otherMode.cycleType!=G_CYC_1CYCLE||gDP.otherMode.depthSource!=G_ZS_PRIM||!gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||
    (gDP.textureImage.format!=G_IM_FMT_I&&gDP.textureImage.format!=G_IM_FMT_IA))return false;
 if(two_d::SourceRasterGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible)return false;
 for(unsigned tile=0;tile<2;++tile)if(gSP.textureTile[tile]&&gSP.textureTile[tile]->textureMode!=TEXTUREMODE_NORMAL)return false;
 const float scale=gSP.viewport.vscale[2],centre=gSP.viewport.vtrans[2],z=gDP.primDepth.z;
 if(!std::isfinite(scale)||!std::isfinite(centre)||!std::isfinite(z)||scale<=.00001f||std::abs(centre-scale)>.00001f||z<0||z>2*scale/64||(!modalCanvas&&(x1-x0>VI.width/8.f&&y1-y0>two_d::LogicalHeight(VI.height)/8.f))||(!modalCanvas&&!two_d::Rect(x0,y0,x1,y1,VI.width,two_d::LogicalHeight(VI.height)))||(modalCanvas&&(x1<=x0||y1<=y0||x0<0||y0<0||x1>VI.width||y1>two_d::LogicalHeight(VI.height))))return false;
 for(float value:{x0,y0,x1,y1})if(!std::isfinite(value))return false;
 for(unsigned i=0;i<8;++i)if(!std::isfinite(uv[i])||uv[i]<-.01f||uv[i]>1.01f)return false;
 return x1>gDP.scissor.ulx&&x0<gDP.scissor.lrx&&y1>gDP.scissor.uly&&y0<gDP.scissor.lry;
}
// A normalized IA full-scene black modulation is a fade, not a finite plane.
// Require the combiner algebra TEXEL0*PRIMITIVE for both RGB and alpha.
inline bool NearScaledPrimitiveVeil(float x0,float y0,float x1,float y1,bool texrect,bool background,bool framebuffer,const float*uv){
 if(!gSharedPhase.world||!NearScaledPrimitiveHud(x0,y0,x1,y1,texrect,background,framebuffer,uv,true))return false;
 const auto&c=gDP.combine;
 if(c.saRGB1!=1||c.sbRGB1!=15||c.mRGB1!=3||c.aRGB1!=7||c.saA1!=1||c.sbA1!=7||c.mA1!=3||c.aA1!=7)return false;
 for(float rgb:{gDP.primColor.r,gDP.primColor.g,gDP.primColor.b})if(rgb!=0)return false;
 if(!std::isfinite(gDP.primColor.a)||gDP.primColor.a<=0||gDP.primColor.a>1)return false;
 const float height=float(two_d::LogicalHeight(VI.height));
 return x0==0&&y0==0&&x1==VI.width&&y1==height;
}
inline bool PrimitiveDepthWorldRect(float x0,float y0,float x1,float y1,bool textured,bool background,bool framebuffer){
 if(!SharedCandidate()||!textured||background||framebuffer||
    !gDP.otherMode.depthCompare||gDP.otherMode.depthSource!=G_ZS_PRIM||gDP.otherMode.cycleType>G_CYC_2CYCLE||
    gDP.colorImage.address==gDP.depthImageAddress||gDP.colorImage.width!=VI.width||VI.width<64||VI.height<64)return false;
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return false;
 for(float v:{x0,y0,x1,y1,gDP.primDepth.z})if(!std::isfinite(v))return false;
 if(x1<=x0||y1<=y0||x1<=gDP.scissor.ulx||x0>=gDP.scissor.lrx||y1<=gDP.scissor.uly||y0>=gDP.scissor.lry)return false;
 for(unsigned axis=0;axis<3;++axis)if(!std::isfinite(gSP.viewport.vscale[axis])||!std::isfinite(gSP.viewport.vtrans[axis])||gSP.viewport.vscale[axis]<=.00001f)return false;
 const float z0=gSP.viewport.vtrans[2]-gSP.viewport.vscale[2],z1=gSP.viewport.vtrans[2]+gSP.viewport.vscale[2];
 if(gDP.primDepth.z<=z0+.00001f||gDP.primDepth.z>=z1-.00001f)return false;
 camera::Matrix inverse;
 return camera::InverseCameraProjection(&gSP.matrix.projection[0][0],inverse,true);
}
// Explicit RDP rectangles at the source near-depth sentinel are screen UI,
// even if they retain depth compare/write bits or an unrelated perspective P.
inline bool PrimitiveForegroundRect(float x0,float y0,float x1,float y1,bool framebuffer){
 if(!SharedCandidate()||framebuffer||gDP.otherMode.depthSource!=G_ZS_PRIM||
    (gSP.geometryMode&(G_LIGHTING|G_FOG)))return false;
 if(two_d::SourceRasterGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible)return false;
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return false;
 const float scale=gSP.viewport.vscale[2],centre=gSP.viewport.vtrans[2];
 if(!std::isfinite(scale)||!std::isfinite(centre)||scale<=.00001f||!std::isfinite(gDP.primDepth.z)||std::abs(gDP.primDepth.z-(centre-scale))>.00001f)return false;
 for(float value:{x0,y0,x1,y1})if(!std::isfinite(value))return false;
 // Row-aligned artwork may carry up to15 stride-padding pixels past the
 // right edge. Its original scissor clips them; never rescale source UVs.
 const float height=two_d::LogicalHeight(VI.height);
 const bool paddedRow=x0<=1&&x1>=VI.width&&x1<=VI.width+15.f&&y1-y0<=height/8&&
     gDP.scissor.ulx>=0&&gDP.scissor.uly>=0&&gDP.scissor.lrx<=VI.width&&gDP.scissor.lry<=height;
 if(!(x1>x0&&y1>y0&&x0>=0&&y0>=0&&(x1<=VI.width||paddedRow)&&y1<=height&&
  x1>gDP.scissor.ulx&&x0<gDP.scissor.lrx&&y1>gDP.scissor.uly&&y0<gDP.scissor.lry))return false;
 const auto scope=DmaMenuScope();auto&phase=gSharedPhase;
 if(gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate){
  if(!phase.primitiveUiBoundsValid||phase.primitiveUiScope!=scope){phase.primitiveUiBounds={x0,y0,x1,y1};phase.primitiveUiBoundsValid=true;phase.primitiveUiScope=scope;}
  else{auto&b=phase.primitiveUiBounds;b[0]=std::min(b[0],x0);b[1]=std::min(b[1],y0);b[2]=std::max(b[2],x1);b[3]=std::max(b[3],y1);}return true;
 }
 // With depth disabled its Z register is incidental. Only local components of
 // the already proved same-target near-depth HUD family may continue it.
 const auto&b=phase.primitiveUiBounds;return phase.primitiveUiBoundsValid&&phase.primitiveUiScope==scope&&x0>=b[0]-2&&y0>=b[1]-2&&x1<=b[2]+2&&y1<=b[3]+2;
}
// RDP glyph rectangles use fixed pixel Z=0, even with a stale perspective
// camera and a retained read-only depth comparison. They are source-screen
// overlays when zero is the near sentinel, not depth-bearing world sprites.
inline bool ReadonlyDepthTextRect(float x0,float y0,float x1,float y1,bool textured,bool background,bool framebuffer){
 if(!SharedCandidate()||!gSharedPhase.world||!textured||background||framebuffer||
    !gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||gDP.otherMode.depthSource!=G_ZS_PIXEL||
    (gSP.geometryMode&(G_LIGHTING|G_FOG))||(gDP.textureImage.format!=G_IM_FMT_I&&gDP.textureImage.format!=G_IM_FMT_IA))return false;
 if(two_d::SourceRasterGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,
    unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible)return false;
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return false;
 const float scale=gSP.viewport.vscale[2],centre=gSP.viewport.vtrans[2];
 if(!std::isfinite(scale)||!std::isfinite(centre)||scale<=.00001f||std::abs(centre-scale)>.00001f)return false;
 return two_d::Rect(x0,y0,x1,y1,VI.width,two_d::LogicalHeight(VI.height))&&
    x0>=gDP.scissor.ulx&&y0>=gDP.scissor.uly&&x1<=gDP.scissor.lrx&&y1<=gDP.scissor.lry;
}
// RDP screen rectangles may emit primitive RGB and alpha directly while
// retaining stale RSP fog/lighting and read-only pixel depth. Those vertex
// states are not inputs to this constant combiner; keep depth-bearing sprites out.
inline bool ReadonlyPrimitiveHudRect(float x0,float y0,float x1,float y1,bool texrect,bool background,bool framebuffer){
 if(!SharedCandidate()||!gSharedPhase.world||!texrect||background||framebuffer||gDP.otherMode.cycleType!=G_CYC_1CYCLE||
    !gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||gDP.otherMode.depthSource!=G_ZS_PIXEL)return false;
 const auto&c=gDP.combine;
 if(c.mRGB1!=31||c.aRGB1!=3||c.mA1!=7||c.aA1!=3)return false;
 for(float value:{gDP.primColor.r,gDP.primColor.g,gDP.primColor.b,gDP.primColor.a})if(!std::isfinite(value)||value<0||value>1)return false;
 if(gDP.primColor.a<=0)return false;
 if(two_d::SourceRasterGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible)return false;
 const float scale=gSP.viewport.vscale[2],centre=gSP.viewport.vtrans[2];
 if(!std::isfinite(scale)||!std::isfinite(centre)||scale<=.00001f||std::abs(centre-scale)>.00001f)return false;
 for(float value:{gDP.scissor.ulx,gDP.scissor.uly,gDP.scissor.lrx,gDP.scissor.lry})if(!std::isfinite(value))return false;
 return two_d::Rect(x0,y0,x1,y1,VI.width,two_d::LogicalHeight(VI.height))&&x0>=gDP.scissor.ulx&&y0>=gDP.scissor.uly&&x1<=gDP.scissor.lrx&&y1<=gDP.scissor.lry;
}
inline bool UnprojectedReadonlyRasterUI(float x0,float y0,float x1,float y1,bool textured,bool background,bool framebuffer){
 if(!SharedCandidate()||gSharedPhase.world||gSharedPhase.geometry||!textured||background||framebuffer||gSP.matrix.rmgxrForcedCombined||
    !gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||gDP.otherMode.depthSource!=G_ZS_PIXEL)return false;
 for(unsigned k=0;k<16;++k)if((&gSP.matrix.projection[0][0])[k]!=0||(&gSP.matrix.combined[0][0])[k]!=0)return false;
 if(two_d::SourceRasterGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible)return false;
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return false;
 const float h=two_d::LogicalHeight(VI.height),l=gDP.scissor.ulx,t=gDP.scissor.uly,r=gDP.scissor.lrx,b=gDP.scissor.lry;
 for(float value:{x0,y0,x1,y1,l,t,r,b,gSP.viewport.vscale[2],gSP.viewport.vtrans[2]})if(!std::isfinite(value))return false;
 if(VI.width<64||h<64||l<0||t<0||r>VI.width||b>h||r-l<VI.width*.8f||b-t<h*.8f||std::abs(l+r-VI.width)>2||std::abs(t+b-h)>2||
    gSP.viewport.vscale[2]<=0||std::abs(gSP.viewport.vscale[2]-gSP.viewport.vtrans[2])>1e-5f)return false;
 return x1>x0&&y1>y0&&x0>=l&&y0>=t&&x1<=r&&y1<=b;
}
inline bool HudRect(float x0,float y0,float x1,float y1,bool textured,bool background,bool framebuffer){
    const float w=std::abs(x1-x0),h=std::abs(y1-y0);
    if(SharedCandidate()){
        if(UnprojectedReadonlyRasterUI(x0,y0,x1,y1,textured,background,framebuffer))return true;
        // RDP texrect positions are already screen coordinates. A stale RSP
        // perspective matrix cannot veto them. Keep source target/depth/size
        // and framebuffer-feedback guards; S2DEX background commands and
        // fullscreen images remain separate evidence, not inferred HUD.
        if(textured&&PrimitiveForegroundRect(x0,y0,x1,y1,framebuffer))return true;
        if(ReadonlyDepthTextRect(x0,y0,x1,y1,textured,background,framebuffer))return true;
        if(ReadonlyPrimitiveHudRect(x0,y0,x1,y1,textured,background,framebuffer))return true;
        if(DepthViewportHudRect(x0,y0,x1,y1,textured,background,framebuffer))return true;
        // A read-only, near-screen texrect in space reserved outside this
        // target's world aperture is UI even if the RDP retains depth compare.
        // Keep primitive-depth sprites and framebuffer consumers excluded.
        const std::array<float,4>clip{float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)};
        const float width=float(VI.width),height=float(two_d::LogicalHeight(VI.height));
        const bool normalTexture=(!gSP.textureTile[0]||gSP.textureTile[0]->textureMode==TEXTUREMODE_NORMAL)&&
            (!gSP.textureTile[1]||gSP.textureTile[1]->textureMode==TEXTUREMODE_NORMAL);
        if(textured&&!background&&!framebuffer&&normalTexture&&gDP.otherMode.depthCompare&&!gDP.otherMode.depthUpdate&&
           gDP.otherMode.depthSource==G_ZS_PIXEL&&gDP.otherMode.alphaCompare==G_AC_THRESHOLD&&
           two_d::SourceRasterGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,
               unsigned(gDP.otherMode.cycleType),false,false})==two_d::UiGate::Eligible&&
           x0>=-1&&y0>=0&&x1<=width+1&&y1<=height+4&&x1>x0&&y1>y0&&
           gSharedPhase.ReservedBand(gDP.colorImage.address,VI.width,two_d::LogicalHeight(VI.height),x0,y0,x1,y1,clip))return true;
        const bool cursor=LocalRasterCursor(x0,y0,x1,y1);
        const auto gate=two_d::SourceRasterGate({VI.width,VI.height,gDP.colorImage.width,
            gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),
            !cursor&&bool(gDP.otherMode.depthCompare),!cursor&&bool(gDP.otherMode.depthUpdate)});
        // Late main-target texrects have authored screen positions and no
        // world depth. Their size can cross half the raster during UI motion.
        // Preserve early-image ambiguity. Late moving panels may extend beyond
        // the raster: retain the original geometry/scissor, classify overlap.
        const bool worldAperture=normalTexture&&gSharedPhase.world&&gSharedPhase.worldBoundsValid&&!gSharedPhase.worldBoundsInvalid&&
            gSharedPhase.worldTarget==gDP.colorImage.address&&clip==gSharedPhase.worldBounds&&
            clip[0]>=0&&clip[1]>=0&&clip[2]<=width&&clip[3]<=height&&
            clip[2]-clip[0]>=width*.5f&&clip[3]-clip[1]>=height*.5f;
        const bool menuClip=(gSharedPhase.background||gSharedPhase.world||ScreenImageUiActive())&&width>=64&&height>=64&&
            clip[0]>=0&&clip[1]>=0&&clip[2]<=width&&clip[3]<=height&&
            clip[0]<=width/16&&clip[1]<=height/16&&clip[2]>=width*15/16&&clip[3]>=height*15/16&&
            std::abs(clip[0]+clip[2]-width)<=2&&std::abs(clip[1]+clip[3]-height)<=2;
        const bool latePanel=(gSharedPhase.world||gSharedPhase.background||DmaMenuStageActive()||SpriteCanvasActive()||RasterHudCanvasActive()||ScreenImageUiActive())&&(raster_mapping::BoundedVisibleScissor(width,height,clip)||menuClip||worldAperture)&&
            std::isfinite(x0)&&std::isfinite(y0)&&std::isfinite(x1)&&std::isfinite(y1)&&
            x1>x0&&y1>y0&&
            x0<clip[2]&&y0<clip[3]&&x1>clip[0]&&y1>clip[1];
        return textured&&!background&&!framebuffer&&gate==two_d::UiGate::Eligible&&
            (two_d::Rect(x0,y0,x1,y1,VI.width,VI.height)||latePanel);
    }
    return false;
}
// Explicit-background staging can also carry small screen sprites after a
// proved flat backdrop. Depth-bearing world sprites never use this route.
inline bool ExplicitBackdropUI(float x0,float y0,float x1,float y1,bool textured,bool background,bool feedback){
 if(!SharedCandidate()||!background||(!gSharedPhase.background&&!gSharedPhase.canvasClear&&!gSharedPhase.world&&!ScreenImageUiActive())||
    gDP.otherMode.depthSource!=G_ZS_PIXEL||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate)return false;
 const float w=VI.width,h=two_d::LogicalHeight(VI.height);
 if(w<64||h<64||gDP.scissor.ulx<0||gDP.scissor.uly<0||gDP.scissor.lrx>w||gDP.scissor.lry>h||
    gDP.scissor.lrx-gDP.scissor.ulx<w*.85f||gDP.scissor.lry-gDP.scissor.uly<h*.8f||
    std::abs(gDP.scissor.ulx+gDP.scissor.lrx-w)>2||std::abs(gDP.scissor.uly+gDP.scissor.lry-h)>2)return false;
 if(gSharedPhase.world){
  const bool reserved=gSharedPhase.ReservedBand(gDP.colorImage.address,VI.width,two_d::LogicalHeight(VI.height),x0,y0,x1,y1,
      {float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)});
  // A bounded alpha-tested RDP screen sprite has explicit cutout coverage and
  // pixel depth, not world depth. Its screen position may overlap the world.
  const bool masked=gDP.otherMode.alphaCompare==G_AC_THRESHOLD&&two_d::Rect(x0,y0,x1,y1,VI.width,VI.height)&&
      x0>=gDP.scissor.ulx-1&&y0>=gDP.scissor.uly-1&&x1<=gDP.scissor.lrx+1&&y1<=gDP.scissor.lry+1;
  if(!reserved&&!masked)return false;
 }
 const bool ui=HudRect(x0,y0,x1,y1,textured,false,feedback);
 if(ui)gSharedPhase.explicitUi=true;return ui;
}
// Kart pause/menu solid overlays are 1/2-cycle UI. FILL-cycle framebuffer and
// depth clears must never become an opaque HUD covering the native world.
// Original solid RDP rectangles do not consume an RSP projection. Only late
// main-color 1/2-cycle full-scene coverage is a veil; framebuffer/depth clears,
// early solids and bounded panels keep their existing routes.
// Preserve an original full-raster opaque color clear before world geometry.
// This is a framebuffer base color, not a HUD or reconstructed sky texture.
inline bool SourceColorClear(float x0,float y0,float x1,float y1,unsigned depthClearColor){
    if(!SharedCandidate()||gDP.otherMode.cycleType!=G_CYC_FILL||
       gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||
       gDP.colorImage.address==gDP.depthImageAddress||gDP.fillColor.color==depthClearColor||
       two_d::SourceOnlyTarget(VI.width,gDP.colorImage.width)||VI.width==0||VI.height==0||
       !std::isfinite(gDP.rectColor.a)||gDP.rectColor.a<.999f)return false;
    const float height=float(two_d::LogicalHeight(VI.height));
    // Partial clears and patterned alternating 16-bit fill pixels retain their
    // source-only behavior. Require a single opaque source color over the raster.
    if(gDP.colorImage.size==G_IM_SIZ_16b&&(gDP.fillColor.color>>16)!=(gDP.fillColor.color&0xffffU))return false;
    if(gDP.colorImage.size!=G_IM_SIZ_16b&&gDP.colorImage.size!=G_IM_SIZ_32b)return false;
    return std::isfinite(x0)&&std::isfinite(y0)&&std::isfinite(x1)&&std::isfinite(y1)&&
        x0>=-1&&x0<=0&&y0>=-1&&y0<=0&&x1>=VI.width&&x1<=VI.width+1.f&&
        y1>=height&&y1<=height+1.f&&gDP.scissor.ulx<=0&&gDP.scissor.uly<=0&&
        gDP.scissor.lrx>=VI.width-1.f&&gDP.scissor.lry>=height-1.f;
}
// Evidence of a complete solid visible canvas. Do not route this clear or
// mutate any source texture state. A frame is flat only after explicit sprites
// and after proving that no world/geometry was submitted in the source frame.
// Full source RGBA operation followed by decoded screen-image UI proves a
// complete raster menu, even when its base is a translucent temporal fade.
// Metadata only: retain original RGB/blending; never draw this as opaque HUD.
inline bool ObserveScreenColorCanvas(float x0,float y0,float x1,float y1){
 if(!SharedCandidate()||gSharedPhase.world||gSharedPhase.geometry||gSharedPhase.screenImageUiScope||
    gDP.otherMode.cycleType!=G_CYC_1CYCLE||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||
    gDP.colorImage.address==gDP.depthImageAddress||gDP.colorImage.width!=VI.width||VI.width<64||VI.height<64||
    (gDP.colorImage.size!=G_IM_SIZ_16b&&gDP.colorImage.size!=G_IM_SIZ_32b))return false;
 const auto mux=gDP.combine.mux;
 if(((mux>>32)&31)!=31||((mux>>6)&7)!=3||((mux>>18)&7)!=7||((mux&7)!=3&&(mux&7)!=6))return false;
 const float w=VI.width,h=two_d::LogicalHeight(VI.height),l=gDP.scissor.ulx,t=gDP.scissor.uly,r=gDP.scissor.lrx,b=gDP.scissor.lry;
 for(float v:{x0,y0,x1,y1,l,t,r,b,gDP.primColor.r,gDP.primColor.g,gDP.primColor.b,gDP.primColor.a})if(!std::isfinite(v))return false;
 for(float v:{gDP.primColor.r,gDP.primColor.g,gDP.primColor.b,gDP.primColor.a})if(v<0||v>1.001f)return false;
 if(std::abs(x0)>1||std::abs(y0)>1||std::abs(x1-w)>1||std::abs(y1-h)>1||
    std::abs(l)>1||std::abs(t)>1||std::abs(r-w)>1||std::abs(b-h)>1)return false;
 gSharedPhase.screenColorCanvasScope=DmaMenuScope();return true;
}
// An empty combined slot plus identity modelview is positive evidence that
// these RDP pixels do not use the old RSP camera. Whole-frame world/geometry
// evidence still vetoes menu presentation at publication.
inline bool InactiveRasterIntro(){
 if(!SharedCandidate()||gSharedPhase.world||gSharedPhase.geometry||gSP.texture.on||gSP.matrix.modelViewi>=32)return false;
 for(unsigned i=0;i<16;++i){const float c=(&gSP.matrix.combined[0][0])[i],m=(&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0])[i];
  if(!std::isfinite(c)||c!=0||!std::isfinite(m)||std::abs(m-(i%5==0?1.f:0.f))>.000001f)return false;}
 return true;
}
inline void ObserveRasterIntroClear(float x0,float y0,float x1,float y1,unsigned depthClear){
 if(!InactiveRasterIntro()||gDP.otherMode.cycleType!=G_CYC_FILL||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||
    gDP.colorImage.width!=VI.width||gDP.colorImage.address==gDP.depthImageAddress||gDP.fillColor.color==depthClear||
    !std::isfinite(gDP.rectColor.a)||gDP.rectColor.a<.999f||
    (gDP.colorImage.size!=G_IM_SIZ_16b&&gDP.colorImage.size!=G_IM_SIZ_32b)||
    (gDP.colorImage.size==G_IM_SIZ_16b&&(gDP.fillColor.color>>16)!=(gDP.fillColor.color&0xffffU)))return;
 gSharedPhase.rasterIntro.Clear(DmaMenuScope(),VI.width,two_d::LogicalHeight(VI.height),
    {float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)},x0,y0,x1,y1);
}
inline void ObserveRasterIntroRow(float x0,float y0,float x1,float y1,bool textured,bool background,bool framebuffer,const float*uv){
 if(!InactiveRasterIntro()||!textured||background||framebuffer||
    (gDP.textureImage.format!=G_IM_FMT_RGBA&&gDP.textureImage.format!=G_IM_FMT_CI)||
    two_d::SourceRasterGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),bool(gDP.otherMode.depthCompare),bool(gDP.otherMode.depthUpdate)})!=two_d::UiGate::Eligible)return;
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return;
 gSharedPhase.rasterIntro.Row(DmaMenuScope(),two_d::LogicalHeight(VI.height),
    {float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)},x0,y0,x1,y1,uv);
}
inline bool ObserveCanvasClear(float x0,float y0,float x1,float y1,unsigned depthClearColor){
 ObserveScreenColorCanvas(x0,y0,x1,y1);
 if(!SharedCandidate()||gSharedPhase.world||gDP.otherMode.cycleType!=G_CYC_FILL||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||
    gDP.colorImage.address==gDP.depthImageAddress||gDP.fillColor.color==depthClearColor||two_d::SourceOnlyTarget(VI.width,gDP.colorImage.width)||VI.width<64||VI.height<64||
    !std::isfinite(gDP.rectColor.a)||gDP.rectColor.a<.999f)return false;
 if(gDP.colorImage.size==G_IM_SIZ_16b&&(gDP.fillColor.color>>16)!=(gDP.fillColor.color&0xffffU))return false;
 if(gDP.colorImage.size!=G_IM_SIZ_16b&&gDP.colorImage.size!=G_IM_SIZ_32b)return false;
 const float w=VI.width,h=two_d::LogicalHeight(VI.height),l=gDP.scissor.ulx,t=gDP.scissor.uly,r=gDP.scissor.lrx,b=gDP.scissor.lry;
 for(float v:{x0,y0,x1,y1,l,t,r,b})if(!std::isfinite(v))return false;
 if(l<0||t<0||r>w||b>h||r-l<w*.9f||b-t<h*.85f||std::abs(l+r-w)>2||std::abs(t+b-h)>2||
    std::abs(x0-l)>1||std::abs(y0-t)>1||std::abs(x1-r)>1||std::abs(y1-b)>1)return false;
 gSharedPhase.canvasClear=true;return true;
}
inline bool SharedColorClear(float x0,float y0,float x1,float y1,unsigned depthClearColor){
 return !gSharedPhase.world&&SourceColorClear(x0,y0,x1,y1,depthClearColor);
}
// A centred visible-raster fill is recorded as frame metadata, never routed
// into an early eye draw. Keep SharedColorClear and its existing routes unchanged.
inline bool QueueLetterboxedBase(float x0,float y0,float x1,float y1,unsigned depthClearColor){
 if(!SharedCandidate()||gSharedPhase.world||gDP.otherMode.cycleType!=G_CYC_FILL||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||
    gDP.colorImage.address==gDP.depthImageAddress||gDP.fillColor.color==depthClearColor||two_d::SourceOnlyTarget(VI.width,gDP.colorImage.width)||!VI.width||!VI.height)return false;
 if(gDP.colorImage.size==G_IM_SIZ_16b&&(gDP.fillColor.color>>16)!=(gDP.fillColor.color&0xffffU))return false;
 if(gDP.colorImage.size!=G_IM_SIZ_16b&&gDP.colorImage.size!=G_IM_SIZ_32b)return false;
 const float height=float(two_d::LogicalHeight(VI.height)),top=float(gDP.scissor.uly),bottom=float(gDP.scissor.lry);
 if(!std::isfinite(x0)||!std::isfinite(y0)||!std::isfinite(x1)||!std::isfinite(y1)||x0< -1||x0>0||x1<VI.width||x1>VI.width+1.f||
    gDP.scissor.ulx>0||gDP.scissor.lrx<VI.width-1.f||!std::isfinite(top)||!std::isfinite(bottom)||top<=0||top>height*.125f||bottom<=top||bottom>height||
    std::abs(top-(height-bottom))>1.f||y0< -1||y0>top||y1<bottom||y1>height+1.f)return false;
 return frame_base::current.Queue(gDP.colorImage.address,{gDP.rectColor.r,gDP.rectColor.g,gDP.rectColor.b,gDP.rectColor.a});
}
// A displayed main image may clear a centred visible aperture inset on both
// axes. Its opaque uniform fill is the eye base, never a HUD or sky texture.
inline bool QueueInsetVisibleBase(float x0,float y0,float x1,float y1,unsigned depthClearColor,bool displayedTarget,bool stageOnly=false){
 if(!displayedTarget||!SharedCandidate()||gSharedPhase.world||gDP.otherMode.cycleType!=G_CYC_FILL||
    gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||gDP.colorImage.address==gDP.depthImageAddress||
    gDP.fillColor.color==depthClearColor||gDP.colorImage.width!=VI.width||VI.width<64||VI.height<64)return false;
 if(gDP.colorImage.size==G_IM_SIZ_16b&&(gDP.fillColor.color>>16)!=(gDP.fillColor.color&0xffffU))return false;
 if(gDP.colorImage.size!=G_IM_SIZ_16b&&gDP.colorImage.size!=G_IM_SIZ_32b)return false;
 const float w=float(VI.width),h=float(two_d::LogicalHeight(VI.height));
 const float l=gDP.scissor.ulx,t=gDP.scissor.uly,r=gDP.scissor.lrx,b=gDP.scissor.lry;
 for(float v:{x0,y0,x1,y1,l,t,r,b})if(!std::isfinite(v))return false;
 // A full origin-aligned source viewport can include cropped VI scanlines.
 // Prove both axes independently before extending the permitted fill height;
 // use the same 1/16 crop bound as LogicalHeight, without changing VI metadata.
 bool viewportVisible=l==0&&t==0&&r>=w*.875f&&b>=h*.875f;
 for(unsigned axis=0;axis<2&&viewportVisible;++axis){
  const float scale=gSP.viewport.vscale[axis],centre=gSP.viewport.vtrans[axis],extent=axis?b:r;
  viewportVisible=std::isfinite(scale)&&std::isfinite(centre)&&scale>0&&
      std::abs(centre-scale)<=.5f&&std::abs(2*scale-extent)<=1;
 }
 const float rasterHeight=viewportVisible&&b>h&&b-h<=b/16.f?b:h;
 // Uniform opaque fills are clipped to this aperture. A lower/right
 // overshoot within the proven source raster does not change its visible color.
 if(l<0||t<0||r<=l||r>w||b<=t||b>rasterHeight||x0<l-1||x0>l||y0<t-1||y0>t||
    x1<r||x1>w+1||y1<b||y1>rasterHeight+1)return false;
 // Centred apertures retain the original VI-relative symmetry requirement.
 const bool centred=l>0&&l<=w*.125f&&t<=h*.125f&&std::abs(l+r-w)<=1&&std::abs(t+b-h)<=1;
 if(!centred&&!viewportVisible)return false;
 const std::array<float,4>color{gDP.rectColor.r,gDP.rectColor.g,gDP.rectColor.b,gDP.rectColor.a};
 return stageOnly?frame_base::current.Stage(gDP.colorImage.address,color):frame_base::current.Queue(gDP.colorImage.address,color);
}
// A dominant top or bottom clear can reserve the opposite edge for textured
// sky rows. Prove the parent viewport, observed width and edge attachment.
// Original partial rectangle stays unchanged; only scalar base color is queued.
inline bool QueueViewportEdgeBase(float x0,float y0,float x1,float y1,unsigned depthClearColor,bool displayedTarget,bool stageOnly=false){
 const float top=gDP.scissor.uly,bottom=gDP.scissor.lry;
 if(!std::isfinite(y0)||!std::isfinite(y1)||!std::isfinite(top)||!std::isfinite(bottom)||
    top!=0||bottom<=0||gDP.scissor.ulx!=0)return false;
 const bool lower=y0>top&&y0<bottom&&(stageOnly||y0<=bottom*.25f)&&y1>=bottom&&y1<=bottom+1;
 const bool upper=y0==top&&y1>top&&(stageOnly||y1>=bottom*.75f)&&y1<bottom;
 if(!lower&&!upper)return false;
 for(unsigned axis=0;axis<2;++axis){
  const float scale=gSP.viewport.vscale[axis],centre=gSP.viewport.vtrans[axis];
  const float extent=axis?bottom:float(gDP.scissor.lrx);
  if(!std::isfinite(scale)||!std::isfinite(centre)||scale<=0||std::abs(centre-scale)>.5f||std::abs(2*scale-extent)>1)return false;
 }
 return QueueInsetVisibleBase(x0,top,x1,bottom,depthClearColor,displayedTarget,stageOnly);
}
inline bool QueueViewportBottomBase(float x0,float y0,float x1,float y1,unsigned depthClearColor,bool displayedTarget,bool stageOnly=false){
 return y0>0&&QueueViewportEdgeBase(x0,y0,x1,y1,depthClearColor,displayedTarget);
}
inline bool SharedVeil(float x0,float y0,float x1,float y1){
    if(!SharedCandidate()||!gSharedPhase.world||!GenericUiTarget())return false;
    const float height=float(two_d::LogicalHeight(VI.height));
    if(!std::isfinite(x0)||!std::isfinite(y0)||!std::isfinite(x1)||!std::isfinite(y1))return false;
    const bool full=x0>=-1&&x0<=1&&y0>=-1&&y0<=1&&x1>=VI.width-1.f&&x1<=VI.width+1.f&&y1>=height-1.f&&y1<=height+1.f;
    const std::array<float,4>clip{float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)};
    const bool visible=raster_mapping::BoundedVisibleScissor(VI.width,height,clip)&&x0>=-1&&y0>=-1&&x1<=VI.width+1.f&&y1<=height+4.f&&x0<=clip[0]&&y0<=clip[1]&&x1>=clip[2]&&y1>=clip[3];
    return full||visible;
}
// Solid screen masks can finish a proved complete near-depth image canvas,
// even when the game returns to pixel-source depth and keeps depth writes.
inline bool ForegroundCanvasFill(float x0,float y0,float x1,float y1,bool opaquePrimitive){
 const auto&phase=gSharedPhase;const auto&bounds=phase.primitiveUiBounds;
 if(!SharedCandidate()||!opaquePrimitive||!phase.primitiveUiBoundsValid||phase.primitiveUiScope!=DmaMenuScope()||
    gDP.otherMode.depthSource!=G_ZS_PIXEL||!gDP.otherMode.depthCompare||
    bounds[0]>1||bounds[1]>1||bounds[2]<VI.width-1.f||bounds[3]<two_d::LogicalHeight(VI.height)-1.f)return false;
 if(two_d::SourceRasterGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,
    unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible)return false;
 if(!std::isfinite(gSP.viewport.vscale[2])||!std::isfinite(gSP.viewport.vtrans[2])||gSP.viewport.vscale[2]<=.00001f||
    std::abs(gSP.viewport.vtrans[2]-gSP.viewport.vscale[2])>.00001f)return false;
 return two_d::Rect(x0,y0,x1,y1,VI.width,two_d::LogicalHeight(VI.height))&&x0>=gDP.scissor.ulx&&y0>=gDP.scissor.uly&&x1<=gDP.scissor.lrx&&y1<=gDP.scissor.lry;
}
// A source COPY texrect can supply the frame of a HUD meter. Subsequent
// opaque, thin FILL strips wholly inside that frame share the same HUD plane.
inline void ObserveHudMeterArtwork(float x0,float y0,float x1,float y1,bool hudCopyTexture)
{
 auto& meter=gSharedPhase.hudMeter;
 if(meter.remaining)--meter.remaining;
 if(!hudCopyTexture||!gSharedPhase.world||gDP.otherMode.cycleType!=G_CYC_COPY||
    !SharedCandidate()||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||
    gDP.otherMode.depthSource!=G_ZS_PIXEL||VI.width!=gDP.colorImage.width||
    gDP.colorImage.address==gDP.depthImageAddress||gSharedPhase.BeforeTargetWorld(DmaMenuScope()))return;
 const float w=x1-x0,h=y1-y0;
 const std::array<float,4> clip{float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)};
 if(!two_d::Rect(x0,y0,x1,y1,VI.width,VI.height)||w<VI.width*.08f||w>VI.width*.4f||
    h<6||h>two_d::LogicalHeight(VI.height)*.125f||w<3*h||
    x0<clip[0]||x1>clip[2]||y0<clip[1]||y1>clip[3])return;
 meter={DmaMenuScope(),{x0,y0,x1,y1},clip,12};
}
inline bool HudMeterFill(float x0,float y0,float x1,float y1,bool sourceClear)
{
 auto& meter=gSharedPhase.hudMeter;
 if(!meter.remaining)return false;
 --meter.remaining;
 if(sourceClear||gDP.otherMode.cycleType!=G_CYC_FILL||!SharedCandidate()||
    gDP.colorImage.address==gDP.depthImageAddress||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||
    gDP.otherMode.depthSource!=G_ZS_PIXEL||DmaMenuScope()!=meter.scope)return false;
 if(meter.clip!=std::array<float,4>{float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)})
  return false;
 const auto& b=meter.bounds;
 if(!(x0>=b[0]+.5f&&x1<=b[2]-.5f&&y0>=b[1]+.5f&&y1<=b[3]-.5f&&
      x1>x0&&y1>y0&&y1-y0<=std::max(2.f,two_d::LogicalHeight(VI.height)*.01f)))return false;
 const auto color=gDP.fillColor.color;
 if(gDP.colorImage.size==G_IM_SIZ_16b)return (color&0x10001U)==0x10001U;
 return gDP.colorImage.size==G_IM_SIZ_32b&&(color&0xffU)==0xffU;
}
inline bool HudFillRect(float x0,float y0,float x1,float y1){
    if(PrimitiveForegroundRect(x0,y0,x1,y1,false))return true;
    const auto mux=gDP.combine.mux;
    const bool primitiveOpaque=((mux>>32)&31)==31&&((mux>>6)&7)==3&&((mux>>18)&7)==7&&(mux&7)==6;
    const bool primitiveAlphaOpaque=((mux>>32)&31)==31&&((mux>>6)&7)==3&&((mux>>18)&7)==7&&(mux&7)==3&&
        std::isfinite(gDP.primColor.a)&&gDP.primColor.a>=.999f;
    if(ForegroundCanvasFill(x0,y0,x1,y1,primitiveOpaque||primitiveAlphaOpaque))return true;
    if(SharedCandidate()&&!gSharedPhase.world&&SharedUiGate()==two_d::UiGate::Eligible&&gDP.otherMode.cycleType==G_CYC_1CYCLE&&
       primitiveOpaque&&gDP.otherMode.depthSource==G_ZS_PIXEL&&!(gSP.geometryMode&(G_ZBUFFER|G_LIGHTING|G_FOG))&&
       gDP.scissor.ulx>=0&&gDP.scissor.ulx<=VI.width/16.f&&gDP.scissor.lrx<=VI.width&&gDP.scissor.lrx>=VI.width*15.f/16&&
       std::abs(float(gDP.scissor.ulx)+gDP.scissor.lrx-VI.width)<=2&&gDP.scissor.uly>=0&&gDP.scissor.uly<=two_d::LogicalHeight(VI.height)/8.f&&
       gDP.scissor.lry<=two_d::LogicalHeight(VI.height)&&gDP.scissor.lry>=two_d::LogicalHeight(VI.height)*.75f)
    {const auto before=gSharedPhase.solidGradient.rows;gSharedPhase.solidGradient.Observe(DmaMenuScope(),gDP.scissor.lrx-gDP.scissor.ulx,gDP.scissor.lry-gDP.scissor.uly,
      std::max(x0,float(gDP.scissor.ulx))-gDP.scissor.ulx,std::max(y0,float(gDP.scissor.uly))-gDP.scissor.uly,
      std::min(x1,float(gDP.scissor.lrx))-gDP.scissor.ulx,std::min(y1,float(gDP.scissor.lry))-gDP.scissor.uly,{gDP.primColor.r,gDP.primColor.g,gDP.primColor.b});
     if(gSharedPhase.solidGradient.rows>before){auto&sky=gSharedPhase.solidGradient;
      sky.clip={float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)};
      sky.rasterWidth=VI.width;sky.rasterHeight=two_d::LogicalHeight(VI.height);
      if(sky.complete)return true;}}



    if(SharedCandidate()){
        if(SharedUiGate()!=two_d::UiGate::Eligible){
            // RDP solid rectangles already carry pixel coordinates. A late,
            // bounded, depth-free color draw need not inherit an RSP UI lens.
            return gSharedPhase.world&&GenericTargetGate()==two_d::UiGate::Eligible&&
                gDP.otherMode.depthSource==G_ZS_PIXEL&&two_d::Rect(x0,y0,x1,y1,VI.width,VI.height);
        }
        if(two_d::Rect(x0,y0,x1,y1,VI.width,VI.height))return true;
        // A late authored solid can shade the whole scene for Pause/fades.
        // Early clears, FILL/COPY and actual depth targets remain excluded.
        const float height=float(two_d::LogicalHeight(VI.height));
        return gSharedPhase.world&&std::isfinite(x0)&&std::isfinite(y0)&&
            std::isfinite(x1)&&std::isfinite(y1)&&x0>=-1&&y0>=-1&&x0<=1&&y0<=1&&
            x1>=VI.width*.98f&&x1<=VI.width+1.f&&y1>=height*.98f&&y1<=height+1;
    }
    return false;
}
// Early coplanar screen mesh covering the visible raster; original clipping
// may trim its authored overscan. Small UI and screen-modified sprites stay out.
// Explicit S2DEX COPY or filtered 1-cycle image, not an internal framebuffer resolve.
// This command may intentionally replace earlier proxy colors after world draws.
// Legacy Sprite2D can emit a complete BGIMAGE screen quad without the newer
// explicit-background command tag. Prove its image coverage before world.
template<typename Params> bool EarlySpriteImageCanvas(const Params&p){
 if(gSharedPhase.world||!p.rmgxrScreenSpace||!p.vertices||p.verticesCount!=4||p.elements||VI.width<64||VI.height<64)return false;
 const float w=float(VI.width),h=float(two_d::LogicalHeight(VI.height));
 float left=1e9f,top=1e9f,right=-1e9f,bottom=-1e9f;
 for(unsigned i=0;i<4;++i){const auto&v=p.vertices[i];
  if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w)||
     std::abs(v.w-1)>.00001f||std::abs(v.z)>.00001f||(v.modify&(MODIFY_XY|MODIFY_Z))!=(MODIFY_XY|MODIFY_Z))return false;
  left=std::min(left,v.x);right=std::max(right,v.x);top=std::min(top,v.y);bottom=std::max(bottom,v.y);
 }
 // Small source-image offsets/overscan keep their original geometry/scissor.
 // Authored overscan is clipped by the unchanged source scissor; do not resize
 // the rectangle or its UVs to the nominal raster edges.
 if(right-left<w-1||bottom-top<h-1||left< -w/16||left>w/16||top< -h/16||top>h/16||
    right<w-w/16||right>w+w/16||bottom<h-h/16||bottom>h+h/16)return false;
 const float l=gDP.scissor.ulx,t=gDP.scissor.uly,r=gDP.scissor.lrx,b=gDP.scissor.lry;
 for(float value:{l,t,r,b})if(!std::isfinite(value))return false;
 if(l<0||t<0||r>w+1||b>h+1||r<=l||b<=t)return false;
 const bool full=l<=1&&t<=1&&r>=w-1&&b>=h-1;
 const bool inset=l<=w/16&&t<=h/16&&r>=w*15/16&&b>=h*15/16&&std::abs(l+r-w)<=2&&std::abs(t+b-h)<=2;
 if(!full&&!inset)return false;
 unsigned corners=0;
 for(unsigned i=0;i<4;++i){const auto&v=p.vertices[i];const bool x=std::abs(v.x-right)<.001f,y=std::abs(v.y-bottom)<.001f;
  if((!x&&std::abs(v.x-left)>.001f)||(!y&&std::abs(v.y-top)>.001f))return false;
  const unsigned bit=1U<<(unsigned(x)+2*unsigned(y));if(corners&bit)return false;corners|=bit;
 }
 return corners==15;
}

template<typename Params> bool SharedImageBackground(const Params&p){
    if(!SharedCandidate()||!p.rmgxrScreenSpace||(!p.rmgxrScreenBackdrop&&!EarlySpriteImageCanvas(p))||!p.vertices||p.verticesCount!=4||p.elements||(gDP.otherMode.cycleType!=G_CYC_COPY&&gDP.otherMode.cycleType!=G_CYC_1CYCLE))return false;
    if(two_d::SourceRasterGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),bool(gDP.otherMode.depthCompare),bool(gDP.otherMode.depthUpdate)})!=two_d::UiGate::Eligible)return false;
    const auto*tile=gSP.textureTile[0];if(!tile||tile->textureMode!=TEXTUREMODE_BGIMAGE)return false;
    for(unsigned i=0;i<4;++i){const auto&v=p.vertices[i];if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w)||std::abs(v.w-1)>.001f||v.x<-2048||v.x>2048||v.y<-2048||v.y>2048||v.z< -1.001f||v.z>1.001f||(v.modify&(MODIFY_XY|MODIFY_Z))!=(MODIFY_XY|MODIFY_Z))return false;}
    return true;
}
// Explicit decoded BGIMAGE rectangle proof shared by screen UI and far art.
template<typename Params> bool ScreenImageRectBounds(const Params&p,std::array<float,5>&bounds,unsigned textureMode,bool decodedRaster=false){
 if(!SharedCandidate()||!p.rmgxrScreenSpace||!p.vertices||p.verticesCount!=4||p.elements||
    (!decodedRaster&&(gSP.geometryMode&(G_LIGHTING|G_FOG))))return 0;
 if(two_d::TargetGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible)return 0;
 if(!gSP.textureTile[0]||gSP.textureTile[0]->textureMode!=textureMode)return 0;
 const float w=VI.width,h=two_d::LogicalHeight(VI.height);float l=1e9f,t=1e9f,r=-1e9f,b=-1e9f,z=p.vertices[0].z;
 for(unsigned i=0;i<4;++i){const auto&v=p.vertices[i];if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w)||
  std::abs(v.w-1)>.00001f||v.z<0||v.z>1||std::abs(v.z-z)>.00001f||(v.modify&(MODIFY_XY|MODIFY_Z))!=(MODIFY_XY|MODIFY_Z))return 0;
  l=std::min(l,v.x);r=std::max(r,v.x);t=std::min(t,v.y);b=std::max(b,v.y);}
 if(l< -1||t< -1||r>w+1||b>h+4||r<=l||b<=t)return 0;
 unsigned corners=0;for(unsigned i=0;i<4;++i){const auto&v=p.vertices[i];const bool right=std::abs(v.x-r)<.001f,bottom=std::abs(v.y-b)<.001f;
  if((!right&&std::abs(v.x-l)>.001f)||(!bottom&&std::abs(v.y-t)>.001f))return 0;const unsigned bit=1U<<(unsigned(right)+2*unsigned(bottom));if(corners&bit)return 0;corners|=bit;}
 if(corners!=15)return 0;
 bounds={l,t,r,b,z};return true;
}
template<typename Params> bool ScreenBgImageBounds(const Params&p,std::array<float,5>&bounds){
 return ScreenImageRectBounds(p,bounds,TEXTUREMODE_BGIMAGE);
}
// A decoded four-corner raster command owns pixel XY and Z/W, even if it
// inherits the preceding model's lighting/Z-buffer flags and perspective slot.
// Far, depth-tested RGBA image tiles belong behind world/HUD, independently
// of source depth writes. Do not
// broaden ordinary RSP meshes, near icons, masks or framebuffer consumers.
template<typename Params> bool DepthRasterImageBackdrop(const Params&p){
 if(!SharedCandidate()||!gSP.texture.on||!gDP.otherMode.depthCompare||
    gDP.textureImage.format!=G_IM_FMT_RGBA||
    unsigned(p.mode)!=5U)return false;
 for(unsigned i=0;i<2;++i)if(gSP.textureTile[i]&&gSP.textureTile[i]->textureMode!=TEXTUREMODE_NORMAL)return false;
 const float w=VI.width,h=two_d::LogicalHeight(VI.height);
 for(float value:{float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)})if(!std::isfinite(value))return false;
 if(gDP.scissor.ulx<0||gDP.scissor.uly<0||gDP.scissor.ulx>1||gDP.scissor.uly>1||
    gDP.scissor.lrx<w-1||gDP.scissor.lrx>w+1||gDP.scissor.lry<h-1||gDP.scissor.lry>h+1)return false;
 std::array<float,5>bounds;
 if(!ScreenImageRectBounds(p,bounds,TEXTUREMODE_NORMAL,true)||bounds[4]<.9f)return false;
 // Decoded screen rectangles may bake the RDP primitive depth into all corners.
 // Require the live primitive value to agree; stale or unrelated depth declines.
 return gDP.otherMode.depthSource==G_ZS_PIXEL||
     (gDP.otherMode.depthSource==G_ZS_PRIM&&std::isfinite(gDP.primDepth.z)&&std::abs(gDP.primDepth.z-bounds[4])<=.00001f);
}
// Decoded screen-space object rectangles carry their own pixel XY/Z/W.
// With no depth test/write and Z=0, a stale RSP lens or unused primitive-depth
// selector cannot turn them into world geometry. Keep explicit backgrounds,
// framebuffer textures, real depth, and nonrectangular meshes on their routes.
template<typename Params> bool ScreenObjectUI(const Params&p,bool includeOffscreen=false){
 if(!SharedCandidate()||p.rmgxrScreenBackdrop||!GenericUiTarget()||(gSP.geometryMode&G_ZBUFFER))return false;
 for(unsigned i=0;i<2;++i)if(gSP.textureTile[i]&&gSP.textureTile[i]->textureMode!=TEXTUREMODE_NORMAL)return false;
 if(!p.rmgxrScreenSpace||!p.vertices||p.verticesCount!=4||p.elements||
    (gSP.geometryMode&(G_LIGHTING|G_FOG))||!gSP.textureTile[0])return false;
 float l=1e9f,t=1e9f,r=-1e9f,b=-1e9f;
 for(unsigned i=0;i<4;++i){const auto&v=p.vertices[i];
  if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w)||std::abs(v.w-1)>.00001f||
     std::abs(v.z)>.00001f||(v.modify&(MODIFY_XY|MODIFY_Z))!=(MODIFY_XY|MODIFY_Z))return false;
  l=std::min(l,v.x);t=std::min(t,v.y);r=std::max(r,v.x);b=std::max(b,v.y);
 }
 // Decoded object strip order is TL,TR,BL,BR, including affine rotations.
 const auto*v=p.vertices;
 if(std::abs(v[0].x+v[3].x-v[1].x-v[2].x)>.001f||std::abs(v[0].y+v[3].y-v[1].y-v[2].y)>.001f)return false;
 const float area=std::abs((v[1].x-v[0].x)*(v[2].y-v[0].y)-(v[2].x-v[0].x)*(v[1].y-v[0].y));
 return area>.0001f&&area<VI.width*two_d::LogicalHeight(VI.height)*.5f&&(includeOffscreen||(r>0&&b>0&&l<VI.width&&t<two_d::LogicalHeight(VI.height)))&&
    l>=-float(VI.width)&&r<=VI.width*2.f&&t>=-float(two_d::LogicalHeight(VI.height))&&b<=two_d::LogicalHeight(VI.height)*2.f;
}
template<typename Params> void ObserveScreenObjectNative(const Params&p){
 auto&phase=gSharedPhase;auto&plane=phase.screenObjects;
 if(!SharedCandidate()||!phase.ScreenObjectBackdrop()||p.rmgxrScreenSpace||
    two_d::SourceOnlyTarget(VI.width,gDP.colorImage.width,gDP.colorImage.address,gDP.depthImageAddress))return;
 // A planar prop can be the first world draw. Only a previously proved
 // HUD boundary permits this ordering, and there is no HUD prefix to drain.
 const bool first=!plane.pending&&!plane.active;
 if(first&&(phase.world||phase.geometry||plane.configured||!gScreenObjectRows.known||
    !gScreenObjectRows.style||gScreenObjectRows.game!=ScreenObjectGame()||
    gScreenObjectRows.width!=VI.width||gScreenObjectRows.height!=two_d::LogicalHeight(VI.height)||
    !screen_object::CompatibleLens(gScreenObjectRows.projection.data(),&gSP.matrix.projection[0][0],true)))return;
 const auto stop=[&]{if(first)return;plane.planarInvalid=true;if(plane.active)plane.closed=true;};
 if(!GenericUiTarget()||(gSP.geometryMode&(G_ZBUFFER|G_LIGHTING|G_FOG))||!p.vertices||!p.verticesCount||p.verticesCount>65536U){stop();return;}
 if(!gSP.texture.on){stop();return;}
 for(unsigned i=0;i<2;++i)if(gSP.textureTile[i]&&gSP.textureTile[i]->textureMode!=TEXTUREMODE_NORMAL){stop();return;}
 const unsigned count=p.elements?p.elementsCount:p.verticesCount;
 if(count<3||count>128||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U)){stop();return;}
 const float*projection=&gSP.matrix.projection[0][0];if(projection[11]>=-.00001f){stop();return;}
 camera::Matrix inverse;if(!camera::InversePerspective(projection,inverse)&&!camera::InverseCameraProjection(projection,inverse,true)){stop();return;}
 float top=1e9f,bottom=-1e9f,z=0,w=0;
 for(unsigned i=0;i<count;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?unsigned(static_cast<const u8*>(p.elements)[i]):unsigned(static_cast<const u16*>(p.elements)[i]);
  if(j>=p.verticesCount){stop();return;}const auto&v=p.vertices[j];
  if(v.modify||!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w)||v.w<=.00001f){stop();return;}
  if(!i){z=v.z/v.w;w=v.w;}else if(std::abs(v.z/v.w-z)>.00001f||std::abs(v.w-w)>w*.00001f){stop();return;}
  const float y=gSP.viewport.vtrans[1]-v.y/v.w*gSP.viewport.vscale[1];top=std::min(top,y);bottom=std::max(bottom,y);
 }
 if(!std::isfinite(top)||!std::isfinite(bottom)||bottom<=top)return;
 if(first){
  if(std::abs(z)>1||PixelUI())return;
  gScreenObjectRows.Configure(plane,ScreenObjectGame(),VI.width,two_d::LogicalHeight(VI.height),projection);
  plane.scope=DmaMenuScope();std::copy(projection,projection+16,plane.projection.begin());
  plane.active=plane.drained=true;
  plane.Witness();
  plane.depth=z;plane.top=top;plane.bottom=bottom;
  return;
 }
 plane.Native(DmaMenuScope(),projection,z,top,bottom,float(two_d::LogicalHeight(VI.height))/30.f);
}
// Structural style of decoded source artwork, learned from its repeated UI
// row. Never key this role on ROM IDs, image contents or texture addresses.
inline std::uint64_t ScreenObjectStyle(){
 std::uint64_t hash=1469598103934665603ULL;
 for(auto value:{std::uint64_t(gDP.combine.mux),std::uint64_t(gDP.otherMode._u64),std::uint64_t(gDP.textureImage.width),
   std::uint64_t(gDP.textureImage.format),std::uint64_t(gDP.textureImage.size),std::uint64_t(gSP.geometryMode)})hash=(hash^value)*1099511628211ULL;
 return hash?hash:1;
}
template<typename Params> bool ScreenObjectWorld(const Params&p){
 // Observe the authored pass boundary even when its first UI cells are outside
 // the visible raster during a zoom animation. Invisible draws stay source-only.
 if(!ScreenObjectUI(p,true))return false;
 float top=1e9f,bottom=-1e9f,left=1e9f,right=-1e9f;
 for(unsigned i=0;i<4;++i){const auto&v=p.vertices[i];
  top=std::min(top,v.y);bottom=std::max(bottom,v.y);left=std::min(left,v.x);right=std::max(right,v.x);}
 auto&phase=gSharedPhase;const float*projection=&gSP.matrix.projection[0][0];
 const bool visible=right>0&&bottom>0&&left<VI.width&&top<two_d::LogicalHeight(VI.height);
 // A clipped prefix has no HUD pixels to drain. Do not let its inherited
 // projection reset history or disqualify a native-first scene.
 if(!visible&&!phase.screenObjects.planarWitness)return false;
 if(!phase.screenObjects.configured)gScreenObjectRows.Configure(phase.screenObjects,ScreenObjectGame(),VI.width,two_d::LogicalHeight(VI.height),projection);
 phase.screenObjects.Record({left,top,right,bottom},ScreenObjectStyle());
 if(!visible)return false;
 if(!phase.world&&phase.ScreenObjectBackdrop()&&!phase.geometry&&!PixelUI())phase.screenObjects.Pending(DmaMenuScope(),projection,top,bottom);
 return phase.screenObjects.Object(DmaMenuScope(),projection,top,bottom,float(two_d::LogicalHeight(VI.height))/30.f);
}

template<typename Params> unsigned LateDepthScreenImage(const Params&p){
 if(!gSharedPhase.world||!gDP.otherMode.depthCompare||!gDP.otherMode.depthUpdate)return 0;
 std::array<float,5>b;if(!ScreenBgImageBounds(p,b))return 0;
 return b[4]>=.999f&&b[0]<=1&&b[1]<=1&&b[2]>=VI.width-1.f&&b[3]>=two_d::LogicalHeight(VI.height)-1.f?2:1;
}
// Decoded COPY of a separate framebuffer image has authored screen pixels.
// Its cached producer row count is not its live texture storage capacity.
// Preserve original sampling/scissor instead of depending on a window resize.
template<typename Params> bool SampledCopyBackground(const Params&p){
 if(!SharedCandidate()||gSharedPhase.world||gSharedPhase.geometry||!p.rmgxrScreenSpace||!p.vertices||p.verticesCount!=4||p.elements||
    gDP.otherMode.cycleType!=G_CYC_COPY||gDP.otherMode.depthSource!=G_ZS_PIXEL||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||
    (gSP.geometryMode&(G_ZBUFFER|G_LIGHTING|G_FOG)))return false;
 if(two_d::SourceRasterGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible)return false;
 const auto*tile=gSP.textureTile[0];if(!tile||tile->textureMode!=TEXTUREMODE_FRAMEBUFFER_BG||!tile->frameBufferAddress||tile->frameBufferAddress==gDP.colorImage.address||tile->frameBufferAddress==gDP.depthImageAddress)return false;
 const float w=VI.width,h=two_d::LogicalHeight(VI.height),l=gDP.scissor.ulx,t=gDP.scissor.uly,r=gDP.scissor.lrx,b=gDP.scissor.lry;
 if(l<0||t<0||r>w||b>h||l>w/16||t>h/16||r<w*15/16||b<h*15/16)return false;
 float x0=1e9f,y0=1e9f,x1=-1e9f,y1=-1e9f;
 for(unsigned i=0;i<4;++i){const auto&v=p.vertices[i];for(float f:{v.x,v.y,v.z,v.w,v.s,v.t})if(!std::isfinite(f))return false;
  if(std::abs(v.w-1)>.00001f||std::abs(v.z)>.00001f||(v.modify&(MODIFY_XY|MODIFY_Z))!=(MODIFY_XY|MODIFY_Z))return false;
  x0=std::min(x0,v.x);x1=std::max(x1,v.x);y0=std::min(y0,v.y);y1=std::max(y1,v.y);
 }
 if(x0< -1||y0< -1||x1>w+1||y1>h+4||x0>l+1||y0>t+1||x1<r-1||y1<b-1||x1<=x0||y1<=y0)return false;
 unsigned corners=0;const auto&origin=p.vertices[0];
 for(unsigned i=0;i<4;++i){const auto&v=p.vertices[i];const bool right=std::abs(v.x-x1)<.001f,bottom=std::abs(v.y-y1)<.001f;
  if((!right&&std::abs(v.x-x0)>.001f)||(!bottom&&std::abs(v.y-y0)>.001f)||std::abs((v.s-origin.s)-(v.x-origin.x))>.02f||std::abs((v.t-origin.t)-(v.y-origin.y))>.02f)return false;
  const unsigned bit=1U<<(unsigned(right)+2*unsigned(bottom));if(corners&bit)return false;corners|=bit;
 }
 return corners==15;
}
template<typename Params> bool ScreenBgImageUI(const Params&p){

 if(p.rmgxrScreenBackdrop||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate)return false;
 std::array<float,5>b;if(!ScreenBgImageBounds(p,b)||std::abs(b[4])>.00001f)return false;
 // Whole images retain the earlier background proof; only partial artwork seeds UI.
 return b[2]-b[0]<VI.width*.9f||b[3]-b[1]<two_d::LogicalHeight(VI.height)*.9f;
}
// A bounded filtered image after world geometry with explicit alpha/blend
// semantics is a screen overlay, not an opaque background replacement.
template<typename Params> bool FilteredImageOverlay(const Params&p){
 if(!gSharedPhase.world||gDP.otherMode.cycleType!=G_CYC_1CYCLE||
    (gDP.otherMode.alphaCompare==G_AC_NONE&&!gDP.otherMode.forceBlender)||!SharedImageBackground(p))return false;
 float x0=1e9f,y0=1e9f,x1=-1e9f,y1=-1e9f;
 for(unsigned i=0;i<4;++i){const auto&v=p.vertices[i];x0=std::min(x0,v.x);x1=std::max(x1,v.x);y0=std::min(y0,v.y);y1=std::max(y1,v.y);}
 return two_d::Rect(x0,y0,x1,y1,VI.width,VI.height);
}
// Explicit source-pixel sprite quads may inherit an unrelated world P slot.
// Negative/zero near-plane depth, no RDP depth, normal texture and late-world
// provenance distinguish these bounded screen sprites from world/depth planes.
template<typename Params> bool ScreenQuadUI(const Params&p){
 if(ScreenObjectUI(p))return true;
 if(!SharedCandidate()||!gSharedPhase.world||!p.rmgxrScreenSpace||p.rmgxrScreenBackdrop||!GenericUiTarget()||
    gDP.otherMode.depthSource!=G_ZS_PIXEL||!p.vertices||p.verticesCount!=4||p.elements)return false;
 const auto*tile=gSP.textureTile[0];if(!tile||tile->textureMode!=TEXTUREMODE_NORMAL)return false;
 float x0=1e9f,y0=1e9f,x1=-1e9f,y1=-1e9f,z=p.vertices[0].z;
 for(unsigned i=0;i<4;++i){const auto&v=p.vertices[i];
  if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w)||std::abs(v.w-1)>.00001f||
     v.z< -1.001f||v.z>.00001f||std::abs(v.z-z)>.00001f||(v.modify&(MODIFY_XY|MODIFY_Z))!=(MODIFY_XY|MODIFY_Z))return false;
  x0=std::min(x0,v.x);x1=std::max(x1,v.x);y0=std::min(y0,v.y);y1=std::max(y1,v.y);
 }
 return two_d::Rect(x0,y0,x1,y1,VI.width,VI.height);
}

template<typename Params> bool FullImageBackground(const Params&p){
    if(SampledCopyBackground(p))return true;
    // Only the established full COPY path replaces prior proxy colors.
    // Filtered/blended 1-cycle images keep authored order and transparency.
    if(gDP.otherMode.cycleType!=G_CYC_COPY||!SharedImageBackground(p))return false;
    float x0=1e9f,y0=1e9f,x1=-1e9f,y1=-1e9f;
    for(unsigned i=0;i<4;++i){const auto&v=p.vertices[i];x0=std::min(x0,v.x);y0=std::min(y0,v.y);x1=std::max(x1,v.x);y1=std::max(y1,v.y);}
    return x0>=-1&&x0<=1&&y0>=-1&&y0<=1&&x1>=VI.width-1.f&&x1<=VI.width+1.f&&y1>=two_d::LogicalHeight(VI.height)-1.f&&y1<=two_d::LogicalHeight(VI.height)+1.f;
}
// Late depth-free drawing in a small contained viewport with its own canonical
// perspective lens is a local presentation element, not the main world camera.
inline bool LocalPerspectiveUI(){
    if(!SharedCandidate()||!gSharedPhase.world||!GenericUiTarget())return false;
    const float w=2*std::abs(gSP.viewport.vscale[0]),h=2*std::abs(gSP.viewport.vscale[1]),cx=gSP.viewport.vtrans[0],cy=gSP.viewport.vtrans[1];
    if(!std::isfinite(w)||!std::isfinite(h)||!std::isfinite(cx)||!std::isfinite(cy)||w<8||h<8||w>VI.width/3.f||h>VI.height/3.f||cx-w/2<0||cy-h/2<0||cx+w/2>VI.width||cy+h/2>two_d::LogicalHeight(VI.height))return false;
    if(std::abs(gDP.scissor.ulx-(cx-w/2))>1||std::abs(gDP.scissor.uly-(cy-h/2))>1||std::abs(gDP.scissor.lrx-(cx+w/2))>1||std::abs(gDP.scissor.lry-(cy+h/2))>1)return false;
    const auto*tile=gSP.textureTile[0];if(!tile||tile->textureMode!=TEXTUREMODE_NORMAL)return false;
    const float*p=&gSP.matrix.projection[0][0];for(unsigned i=0;i<16;++i)if(!std::isfinite(p[i]))return false;
    for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,12U,13U,15U})if(std::abs(p[i])>.001f)return false;
    return p[0]>0&&p[5]>0&&p[10]<-1&&p[14]<0&&std::abs(p[11]+1)<.001f;
}
// Screen-staged 3D presentation retains source viewport, clipping and depth.
// A contained off-centre scene aperture differs from the main HMD world camera.
// A full-raster UI canvas followed by a small scissored depth-tested model is a menu
// preview even when its camera is baked into P and the viewport stays centred.
template<typename Params> bool RasterModelPanelUI(const Params&p){
 if(!RasterHudCanvasActive()||!p.vertices||!p.verticesCount||!gDP.otherMode.depthCompare||!gDP.otherMode.depthUpdate||
    gDP.otherMode.depthSource!=G_ZS_PIXEL||
    two_d::TargetGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible)return false;
 const float w=VI.width,h=two_d::LogicalHeight(VI.height),l=gDP.scissor.ulx,t=gDP.scissor.uly,r=gDP.scissor.lrx,b=gDP.scissor.lry;
 if(w<64||h<64||l<0||t<0||r>w||b>h||r-l<16||b-t<32||r-l>w*.25f||b-t>h*.6f||std::abs((l+r)*.5f-w*.5f)<w*.05f)return false;
 for(unsigned i=0;i<2;++i){const float half=(i?h:w)*.5f;if(!std::isfinite(gSP.viewport.vscale[i])||!std::isfinite(gSP.viewport.vtrans[i])||std::abs(gSP.viewport.vscale[i]-half)>1||std::abs(gSP.viewport.vtrans[i]-half)>1)return false;}
 for(unsigned i=0;i<2;++i)if(gSP.textureTile[i]&&gSP.textureTile[i]->textureMode!=TEXTUREMODE_NORMAL)return false;
 camera::Matrix lens;if(!camera::InverseCameraProjection(&gSP.matrix.projection[0][0],lens,true))return false;
 const float*m=&gSP.matrix.projection[0][0];if(std::abs(m[3])+std::abs(m[7])+std::abs(m[11])<.1f)return false;
 const unsigned n=p.elements?p.elementsCount:p.verticesCount;if(n<3||n>4096||n%3||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return false;
 for(unsigned i=0;i<n;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?unsigned(static_cast<const u8*>(p.elements)[i]):unsigned(static_cast<const u16*>(p.elements)[i]);if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
  if(v.modify||!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w)||v.w<=0||!std::isfinite(v.a)||v.a<0||v.a>1.01f)return false;
 }
 return true;
}
template<typename Params> bool StagedPerspectiveUI(const Params&p){
 // A complete raster menu can place a narrow-camera model directly in
 // the full source viewport (for example a rotating map preview).
 if(SharedCandidate()&&VI.width>=512&&gDP.colorImage.width==VI.width&&gDP.colorImage.address!=gDP.depthImageAddress&&
    !gSharedPhase.world&&!gSharedPhase.geometry&&gSharedPhase.retainedMenuUi.draws>=16&&gSharedPhase.retainedMenuUi.cells.count()>=154&&
    gDP.otherMode.depthCompare&&gDP.otherMode.depthUpdate&&p.vertices&&p.verticesCount){
  const float*m=&gSP.matrix.projection[0][0];bool lens=m[0]>2&&m[5]>2&&m[10]<-1&&std::abs(m[11]+1)<.0001f&&m[14]<0;
  for(unsigned i=0;i<16;++i)lens&=std::isfinite(m[i]);for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,12U,13U,15U})lens&=std::abs(m[i])<.0001f;
  const float w=VI.width,h=two_d::LogicalHeight(VI.height);const bool viewport=std::abs(2*gSP.viewport.vscale[0]-w)<=2&&std::abs(2*gSP.viewport.vscale[1]-h)<=2&&std::abs(gSP.viewport.vtrans[0]-w/2)<=2&&std::abs(gSP.viewport.vtrans[1]-h/2)<=2;
  const bool clip=gDP.scissor.ulx>=0&&gDP.scissor.uly>=0&&gDP.scissor.lrx<=w&&gDP.scissor.lry<=h&&gDP.scissor.lrx-gDP.scissor.ulx>=w*.9f&&gDP.scissor.lry-gDP.scissor.uly>=h*.9f;
  const unsigned n=p.elements?p.elementsCount:p.verticesCount;bool valid=lens&&viewport&&clip&&n>=3&&n<=4096&&n%3==0&&(!p.elements||unsigned(p.elementsType)==0x1401U||unsigned(p.elementsType)==0x1403U);
  for(unsigned i=0;i<n&&valid;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];if(j>=p.verticesCount){valid=false;break;}const auto&v=p.vertices[j];valid=!v.modify&&std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z)&&std::isfinite(v.w)&&v.w>0&&std::abs(v.x/v.w)<1.25f&&std::abs(v.y/v.w)<1.25f;}
  if(valid){gSharedPhase.screenModelMenu=true;return true;}
 }
 // A menu can use its own inset viewport, not only a translated full-size
 // viewport. Preserve the source aperture and per-surface depth on HUD.
 if(ShiftedScreenStageLens()&&gSharedPhase.explicitUi&&p.vertices&&p.verticesCount&&
    two_d::TargetGate({VI.width,VI.height,gDP.colorImage.width,false,unsigned(gDP.otherMode.cycleType),false,false})==two_d::UiGate::Eligible){
  const float w=VI.width,h=two_d::LogicalHeight(VI.height),sx=gSP.viewport.vscale[0],sy=gSP.viewport.vscale[1],cx=gSP.viewport.vtrans[0],cy=gSP.viewport.vtrans[1];
  const float l=gDP.scissor.ulx,t=gDP.scissor.uly,r=gDP.scissor.lrx,b=gDP.scissor.lry;
  const bool aperture=sx>=16&&sy>=16&&sx<=w*.25f&&sy<=h*.3f&&l>=0&&t>=0&&r<=w&&b<=h&&
   std::abs(l-(cx-sx))<=1&&std::abs(r-(cx+sx))<=1&&std::abs(t-(cy-sy))<=1&&std::abs(b-(cy+sy))<=1;
  const unsigned n=p.elements?p.elementsCount:p.verticesCount;
  if(aperture&&n>=3&&n<=4096&&n%3==0&&(!p.elements||unsigned(p.elementsType)==0x1401U||unsigned(p.elementsType)==0x1403U)){
   bool valid=true;for(unsigned i=0;i<n&&valid;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];if(j>=p.verticesCount){valid=false;break;}const auto&v=p.vertices[j];valid=!v.modify&&std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z)&&std::isfinite(v.w)&&v.w>0;}
   if(valid)return true;
  }
 }

 if(!SharedCandidate()||(!gSharedPhase.background&&!gSharedPhase.world)||!p.vertices||!p.verticesCount||
    two_d::TargetGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,
        unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible)return false;
 const float w=VI.width,h=two_d::LogicalHeight(VI.height),sx=gSP.viewport.vscale[0],sy=gSP.viewport.vscale[1],cx=gSP.viewport.vtrans[0],cy=gSP.viewport.vtrans[1];
 for(float v:{w,h,sx,sy,cx,cy})if(!std::isfinite(v))return false;
 if(w<64||h<64||std::abs(2*sx-w)>1||std::abs(2*sy-h)>4||cx<=0||cx>=w||cy<=0||cy>=h||
    (std::abs(cx-w/2)<w*.1f&&std::abs(cy-h/2)<h*.1f))return false;
 const float left=gDP.scissor.ulx,top=gDP.scissor.uly,right=gDP.scissor.lrx,bottom=gDP.scissor.lry;
 if(left<0||top<0||right>w||bottom>h||right<=left||bottom<=top)return false;
 // Scene panel: full lens rendered only through a small centred aperture.
 const bool panel=right-left>=32&&bottom-top>=32&&right-left<=w*.5f&&bottom-top<=h*.55f&&
    std::abs((left+right)*.5f-cx)<=2&&std::abs((top+bottom)*.5f-cy)<=2;
 const float*m=&gSP.matrix.projection[0][0];for(unsigned i=0;i<16;++i)if(!std::isfinite(m[i]))return false;
 // A perspective W axis (canonical or camera baked), never orthographic UI.
 if(std::abs(m[3])+std::abs(m[7])+std::abs(m[11])<.1f)return false;
 if(panel){
  const unsigned n=p.elements?p.elementsCount:p.verticesCount;if(n<3||n>4096||n%3)return false;
  for(unsigned i=0;i<n;++i){unsigned j=i;if(p.elements){if(unsigned(p.elementsType)==0x1401U)j=static_cast<const u8*>(p.elements)[i];else if(unsigned(p.elementsType)==0x1403U)j=static_cast<const u16*>(p.elements)[i];else return false;}
   if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
   if((v.modify&(MODIFY_XY|MODIFY_Z))||!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w))return false;
  }
  return true;
 }
 if(!gSharedPhase.background)return false; // Full-raster thumbnails still need an authored menu backdrop.
 // Small lit models staged with translated full-size viewports on a menu.
 // Require a canonical narrow lens; camera-baked world cameras cannot use this.
 if(!(gSP.geometryMode&G_LIGHTING)||m[0]<2||m[5]<2||m[10]>=-1||m[14]>=0||std::abs(m[11]+1)>.001f)return false;
 for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,12U,13U,15U})if(std::abs(m[i])>.001f)return false;
 const unsigned n=p.elements?p.elementsCount:p.verticesCount;if(!n||n>192)return false;
 for(unsigned i=0;i<n;++i){unsigned j=i;if(p.elements){if(unsigned(p.elementsType)==0x1401U)j=static_cast<const u8*>(p.elements)[i];else if(unsigned(p.elementsType)==0x1403U)j=static_cast<const u16*>(p.elements)[i];else return false;}
  if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
  if((v.modify&(MODIFY_XY|MODIFY_Z))||!std::isfinite(v.w)||v.w<=.001f||!std::isfinite(v.x)||!std::isfinite(v.y)||std::abs(v.x/v.w)>.4f||std::abs(v.y/v.w)>.4f)return false;
 }
 return true;
}
// A scrolling raster canvas keeps pixel-sized orthographic axes but changes
// its origin with the game camera. Do not broaden the global HUD ortho gate.
template<typename Params> bool ScrollingRasterBackdrop(const Params&p,bool explicitScreenSpace=false,bool lle=false){
    if(!SharedCandidate()||gSharedPhase.world||explicitScreenSpace||lle||!GenericUiTarget()||!gSP.texture.on||
       (gSP.geometryMode&(G_ZBUFFER|G_LIGHTING|G_FOG))||!p.vertices||p.verticesCount>65536U)return false;
    for(unsigned tile=0;tile<2;++tile)if(gSP.textureTile[tile]&&gSP.textureTile[tile]->textureMode!=TEXTUREMODE_NORMAL)return false;
    const float*m=&gSP.matrix.projection[0][0];const float*c=&gSP.matrix.combined[0][0];
    for(unsigned i=0;i<16;++i)if(!std::isfinite(m[i])||c[i]!=m[i])return false;
    for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,11U})if(std::abs(m[i])>.000001f)return false;
    if(std::abs(m[15]-1)>.000001f||std::abs(m[0]*VI.width-2)>.02f||
       std::abs(m[5]*two_d::LogicalHeight(VI.height)-2)>.02f||std::abs(m[12])>64||std::abs(m[13])>64)return false;
    // An ordinary origin is already handled by the established canvas path.
    if(two_d::UnitOrigin(m[12])&&two_d::UnitOrigin(m[13]))return false;
    const unsigned count=p.elements?p.elementsCount:p.verticesCount;
    if(count<3||count>36||count%3||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return false;
    float z=0;
    for(unsigned i=0;i<count;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];
        if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
        if((v.modify&(MODIFY_XY|MODIFY_Z))||!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w)||
           std::abs(v.w-1)>.00001f||std::abs(v.x)>1.01f||std::abs(v.y)>1.01f||std::abs(v.z)>1.001f)return false;
        if(i==0)z=v.z;else if(std::abs(v.z-z)>.00001f)return false;
    }
    return true;
}

template<typename Params> bool SharedBackdropTriangles(const Params&p){
    if(!SharedCandidate()||gSharedPhase.world||!PixelUI()||!GenericUiTarget()||
       (gSP.geometryMode&G_ZBUFFER)||!p.vertices||!p.verticesCount)return false;
    // A clipped/rotating sprite may emit one triangle. Continue the proved
    // source backdrop in painter order; a lone triangle cannot seed it.
    const unsigned count=p.elements?p.elementsCount:p.verticesCount;
    if(count<3||count>4096||count%3||(count==3&&!gSharedPhase.background))return false;
    float loX=1e9f,loY=1e9f,hiX=-1e9f,hiY=-1e9f,firstZ=0;
    bool flat=true;std::array<std::array<float,4>,6>panel{};
    for(unsigned i=0;i<count;++i){
        unsigned j=i;if(p.elements){if(unsigned(p.elementsType)==0x1403)j=static_cast<const u16*>(p.elements)[i];else if(unsigned(p.elementsType)==0x1401)j=static_cast<const u8*>(p.elements)[i];else return false;}
        if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
        if((v.modify&(MODIFY_XY|MODIFY_Z))||!std::isfinite(v.w)||v.w<=.00001f)return false;
        const float x=v.x/v.w,y=v.y/v.w,z=v.z/v.w;
        if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||std::abs(x)>8||std::abs(y)>8||std::abs(z)>1.01f)return false;
        if(i==0)firstZ=z;else if(std::abs(z-firstZ)>.0001f)flat=false;
        if(count==6)panel[i]={x,y,z,v.w};
        loX=std::min(loX,x);loY=std::min(loY,y);hiX=std::max(hiX,x);hiY=std::max(hiY,y);
    }
    if(!flat)for(unsigned tile=0;tile<2;++tile)if(gSP.textureTile[tile]&&gSP.textureTile[tile]->textureMode!=TEXTUREMODE_NORMAL)return false;
    if(!flat&&(!gSharedPhase.background||count!=6||(gSP.geometryMode&(G_LIGHTING|G_FOG))||!shared_raster::TiltedRasterQuad(panel)))return false;
    // Quantized raster edges need a small tolerance. A wide horizontal or
    // tall vertical band can seed a multi-draw backdrop; later early sprites
    // stay in that phase until actual perspective/world geometry begins.
    bool canvas=false;
    // Repeated opaque screen quads can form a full canvas even when no single
    // draw spans it. Addresses and per-object model transforms are not keys.
    const auto*tile=gSP.textureTile[0];
    bool rectangular=true;
    if(count==6&&gSP.texture.on&&gDP.otherMode.alphaCompare==G_AC_NONE&&!gDP.otherMode.forceBlender&&
       (!tile||(tile->textureMode!=TEXTUREMODE_FRAMEBUFFER&&tile->textureMode!=TEXTUREMODE_FRAMEBUFFER_BG))&&
       gDP.scissor.lrx-gDP.scissor.ulx>=VI.width*.85f&&gDP.scissor.lry-gDP.scissor.uly>=VI.height*.85f){
        unsigned corners[2]{};
        for(unsigned i=0;i<count;++i){unsigned j=i;if(p.elements)j=unsigned(p.elementsType)==0x1403?static_cast<const u16*>(p.elements)[i]:static_cast<const u8*>(p.elements)[i];
            const auto&v=p.vertices[j];const float x=v.x/v.w,y=v.y/v.w;
            if(!std::isfinite(v.a)||v.a<.99f||v.a>1.01f||
               (std::abs(x-loX)>.0001f&&std::abs(x-hiX)>.0001f)||
               (std::abs(y-loY)>.0001f&&std::abs(y-hiY)>.0001f)){rectangular=false;break;}
            corners[i/3]|=1U<<((std::abs(x-hiX)<.0001f?1:0)+(std::abs(y-hiY)<.0001f?2:0));}
        const unsigned diagonal=corners[0]&corners[1];
        if(rectangular&&(corners[0]|corners[1])==15&&(diagonal==6||diagonal==9)&&hiX>loX&&hiY>loY)
            canvas=gSharedCanvas.Observe(ScreenFamily(),loX,loY,hiX,hiY);
    }
    // An original pixel-camera image may be streamed as opaque overscan rows
    // under a letterboxed scissor. Its first visible row need not span the whole
    // NDC screen; source clipping, not world perspective, trims the image.
    bool clippedRow=false;
    if(count==6&&flat&&gSP.texture.on&&!(gSP.geometryMode&(G_LIGHTING|G_FOG))&&
       gDP.otherMode.alphaCompare==G_AC_NONE&&(!gDP.otherMode.forceBlender||
        (gDP.otherMode.c1_m1a==0&&gDP.otherMode.c1_m1b==3&&gDP.otherMode.c1_m2a==0&&gDP.otherMode.c1_m2b==2))&&firstZ<=0){
        const float sx=gSP.viewport.vscale[0],sy=gSP.viewport.vscale[1],cx=gSP.viewport.vtrans[0],cy=gSP.viewport.vtrans[1];
        const float l=gDP.scissor.ulx,t=gDP.scissor.uly,r=gDP.scissor.lrx,b=gDP.scissor.lry;
        const float x0=loX*sx+cx,x1=hiX*sx+cx,y0=cy-hiY*sy,y1=cy-loY*sy;
        bool normal=true;for(unsigned i=0;i<2;++i)if(gSP.textureTile[i]&&gSP.textureTile[i]->textureMode!=TEXTUREMODE_NORMAL)normal=false;
        clippedRow=normal&&std::isfinite(sx)&&std::isfinite(sy)&&std::isfinite(cx)&&std::isfinite(cy)&&
            std::abs(2*sx-VI.width)<=2&&std::abs(2*sy-two_d::LogicalHeight(VI.height))<=2&&std::abs(sx-cx)<=1&&std::abs(sy-cy)<=1&&
            l>=0&&t>=0&&r<=VI.width&&b<=two_d::LogicalHeight(VI.height)&&r-l>=VI.width*.85f&&b-t>=VI.height*.5f&&
            (loX< -1.01f||hiX>1.01f)&&x1>x0&&y1>y0&&x1-x0>=(r-l)*.5f&&y1-y0<=(b-t)*.125f&&
            x1>l&&x0<r&&y1>t&&y0<b;
        unsigned corners[2]{};
        for(unsigned i=0;i<6&&clippedRow;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1403?static_cast<const u16*>(p.elements)[i]:static_cast<const u8*>(p.elements)[i];const auto&v=p.vertices[j];const auto&q=panel[i];
            if(!std::isfinite(v.a)||v.a<.999f||v.a>1.001f||std::abs(v.w-1)>.00001f||
               (std::abs(q[0]-loX)>.00001f&&std::abs(q[0]-hiX)>.00001f)||
               (std::abs(q[1]-loY)>.00001f&&std::abs(q[1]-hiY)>.00001f)){clippedRow=false;break;}
            corners[i/3]|=1U<<((std::abs(q[0]-hiX)<.00001f?1:0)+(std::abs(q[1]-hiY)<.00001f?2:0));
        }
        const unsigned diagonal=corners[0]&corners[1];clippedRow=clippedRow&&(corners[0]|corners[1])==15&&(diagonal==6||diagonal==9);
    }
    if(clippedRow){gSharedPhase.pixelImageScope=DmaMenuScope();gSharedPhase.pixelImageDepth=firstZ;
        std::copy(&gSP.matrix.projection[0][0],&gSP.matrix.projection[0][0]+16,gSharedPhase.pixelImageProjection.begin());}
    return clippedRow||canvas||gSharedPhase.background||
        (loX<=-.98f&&hiX>=.98f&&hiY-loY>=.35f)||
        (loY<=-.98f&&hiY>=.98f&&hiX-loX>=.35f);
}
// Only shade-only, opaque, full-width horizontal bands qualify. Textured
// artwork/clouds keep their authored angular extent and the original shader.
template<typename Params> gradient::Band GradientBackdrop(const Params&p,bool candidate){
 // Exact captured DK64 shade-only overscanned sky, not a generic background.
 // The separate user-created custom screen is not a game-world sky.
 static const bool worldSky=[](){const char*f=std::getenv("RMG_XR_DK64_SKY_WORLD");return f&&f[0]=='1'&&!f[1];}();
 const std::uint64_t raw=gDP.combine.mux,key=p.combiner?p.combiner->getKey().getMux():0;
 // CombinerKey stores the renderer flags in the upper eight bits. RDP.cpp
 // masks muxs0 to 24 bits before assigning gDP.combine, so the raw mux and
 // the program key are deliberately distinct and separately witnessed.
 bool exactTitle=false;
 if((worldSky||inspector::CurrentRoute())&&(raw==0x00fffffffffe793cULL||key==0x38fffffffffe793cULL)){
  std::uint32_t a=0,b=0;if(HEADER){std::memcpy(&a,HEADER+0x10,4);std::memcpy(&b,HEADER+0x14,4);}
  const std::uint64_t rom=(std::uint64_t(a)<<32)|b;
  const bool known=rom==0xec58eabfad7c7169ULL||rom==0x11936d8c6f2c4b43ULL;
  exactTitle=known;
  const bool rdp=gDP.otherMode._u64==0x00882c0f00552048ULL&&gSP.geometryMode==0x00200004U&&
     !gSP.texture.on&&!gDP.otherMode.depthCompare&&!gDP.otherMode.depthUpdate;
  const bool shared=SharedCandidate()&&PixelUI()&&GenericUiTarget();
  const bool position=known&&rdp&&candidate&&gradient::Dk64SkyPosition(p);
  const std::uint32_t mask=unsigned(worldSky)|(unsigned(raw==0x00fffffffffe793cULL)<<1)|
     (unsigned(key==0x38fffffffffe793cULL)<<2)|(unsigned(rdp)<<3)|(unsigned(known)<<4)|
     (unsigned(candidate)<<5)|(unsigned(!gSharedPhase.world)<<6)|(unsigned(shared)<<7)|(unsigned(position)<<8);
  inspector::RouteOutcome::SkyAudit audit;audit.rawMux=raw;audit.programKey=key;audit.rom=rom;
  audit.refs=p.elements?p.elementsCount:p.verticesCount;audit.classification=mask;
  inspector::RouteSkyClass(audit);
  if(mask==0x1ffU){
   gradient::Band result;result.dk64World=true;
   result.surround=gradient::SurroundMesh(p,result.horizon);
   return result;
  }
 }

 // Non-textured angular skies from other titles. Leave the ordinary
 // horizontal two-triangle band path below in charge of simple skies.
 gradient::Band mesh;
 if(candidate&&!exactTitle&&!gSharedPhase.world&&SharedCandidate()&&PixelUI()&&GenericUiTarget()&&
    p.combiner&&!p.combiner->usesTexture()&&!gSP.texture.on&&!gDP.otherMode.depthCompare&&!gDP.otherMode.depthUpdate&&
    !(gSP.geometryMode&(G_ZBUFFER|G_LIGHTING|G_FOG))&&
    gDP.otherMode.cycleType==G_CYC_1CYCLE&&gDP.otherMode.alphaCompare==G_AC_NONE&&
    !gDP.otherMode.forceBlender&&gradient::ShadeOnly(raw)&&
    gDP.scissor.lrx-gDP.scissor.ulx>=.75f*VI.width&&gDP.scissor.lry-gDP.scissor.uly>=.60f*VI.height&&
    gradient::SurroundMesh(p,mesh.horizon)&&!gradient::ReadBand(p).active){
  mesh.surround=true;return mesh;
 }
 if(!candidate||gSharedPhase.world||!SharedCandidate()||!PixelUI()||!GenericUiTarget()||
    gDP.otherMode.cycleType!=G_CYC_1CYCLE||gDP.otherMode.alphaCompare!=G_AC_NONE||
    (gSP.geometryMode&(G_ZBUFFER|G_LIGHTING|G_FOG))||!gradient::ShadeOnly(gDP.combine.mux)||
    gDP.scissor.ulx>1||gDP.scissor.uly>1||gDP.scissor.lrx<VI.width-1.f||gDP.scissor.lry<VI.height-1.f)return {};
 if(gDP.otherMode.forceBlender&&!(gDP.otherMode.c1_m1a==0&&gDP.otherMode.c1_m1b==3&&gDP.otherMode.c1_m2a==0&&gDP.otherMode.c1_m2b==2))return {};
 return gradient::ReadBand(p);
}

inline bool CloudOverscanEnabled(){const char*flag=::rmgxr::frame_environment::Get(::rmgxr::frame_environment::Key::CLOUD_OVERSCAN);return flag&&flag[0]=='1';}
inline bool SkySpriteState(bool textured){
 if(gSharedPhase.world||!gSharedPhase.sky||!SharedCandidate()||!PixelUI()||!GenericUiTarget()||!textured||gDP.otherMode.cycleType>G_CYC_2CYCLE||(gSP.geometryMode&(G_ZBUFFER|G_LIGHTING|G_FOG)))return false;
 const auto*tile=gSP.textureTile[0];return !tile||(tile->textureMode!=TEXTUREMODE_FRAMEBUFFER&&tile->textureMode!=TEXTUREMODE_FRAMEBUFFER_BG);
}
// Admission only: retain an emitted cloud-like triangle until the normal batch
// stage can prove complete quads and split native eyes from desktop clipping.
// This never renders a partial triangle or retains an old image/callback.
template<class Vertex>bool KeepSkyTriangle(const Vertex&a,const Vertex&b,const Vertex&c,bool nativeReady){
 if(!nativeReady||!SkySpriteState(gSP.texture.on!=0)||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||!CloudOverscanEnabled())return false;
 std::array<std::array<float,2>,3>xy{};float x0=1e9f,x1=-1e9f,y0=1e9f,y1=-1e9f;
 const std::array<const Vertex*,3>v{&a,&b,&c};
 for(unsigned i=0;i<3;++i){const auto&p=*v[i];if(p.modify||!std::isfinite(p.w)||p.w<=.00001f||std::abs(p.w-a.w)>std::max(1.f,std::abs(a.w))*.0001f)return false;
  const float x=p.x/p.w,y=p.y/p.w,z=p.z/p.w;if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||std::abs(x)>4||std::abs(y)>4||std::abs(z-a.z/a.w)>.0001f)return false;xy[i]={x,y};x0=std::min(x0,x);x1=std::max(x1,x);y0=std::min(y0,y);y1=std::max(y1,y);
 }
 const float width=x1-x0,height=y1-y0;if(width<=0||height<=0||width>.8f||height>.8f)return false;
 unsigned corners=0;for(const auto&p:xy){const bool r=std::abs(p[0]-x1)<=width*.0001f+.00001f,u=std::abs(p[1]-y1)<=height*.0001f+.00001f;if((!r&&std::abs(p[0]-x0)>width*.0001f+.00001f)||(!u&&std::abs(p[1]-y0)>height*.0001f+.00001f))return false;const unsigned bit=1U<<((r?1:0)+(u?2:0));if(corners&bit)return false;corners|=bit;}
 const float area=std::abs((xy[1][0]-xy[0][0])*(xy[2][1]-xy[0][1])-(xy[1][1]-xy[0][1])*(xy[2][0]-xy[0][0]))*.5f;
 return std::abs(area-width*height*.5f)<=width*height*.001f;
}

template<typename Params> gradient::Band SkySprite(const Params&p,bool candidate){
 gradient::Band out;
 if(!candidate||!p.vertices||!p.verticesCount||!SkySpriteState(p.combiner&&p.combiner->usesTexture()))return out;
 const unsigned count=p.elements?p.elementsCount:p.verticesCount;
 const bool overscan=CloudOverscanEnabled();
 if(overscan?(count<6||count>96||count%6):(count!=6))return out;
 std::array<float,4>bounds{1e9f,1e9f,-1e9f,-1e9f};float z0=0;
 for(unsigned begin=0;begin<count;begin+=6){
  float x0=1e9f,x1=-1e9f,y0=1e9f,y1=-1e9f,w0=0;std::array<std::array<float,2>,6>xy{};
  for(unsigned i=0;i<6;++i){unsigned j=begin+i;if(p.elements){if(unsigned(p.elementsType)==0x1403)j=static_cast<const u16*>(p.elements)[begin+i];else if(unsigned(p.elementsType)==0x1401)j=static_cast<const u8*>(p.elements)[begin+i];else return out;}
   if(j>=p.verticesCount)return out;const auto&v=p.vertices[j];if(v.modify||!std::isfinite(v.w)||v.w<=.00001f)return out;
   const float x=v.x/v.w,y=v.y/v.w,z=v.z/v.w;if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||std::abs(x)>(overscan?4.f:2.f)||std::abs(y)>(overscan?4.f:1.02f))return out;
   xy[i]={x,y};if(i==0)w0=v.w;else if(overscan&&std::abs(v.w-w0)>std::max(1.f,std::abs(w0))*.0001f)return out;
   if(begin==0&&i==0)z0=z;else if(std::abs(z-z0)>.0001f)return out;x0=std::min(x0,x);x1=std::max(x1,x);y0=std::min(y0,y);y1=std::max(y1,y);
  }
  if(x1-x0>.8f||y1-y0>.8f||x1<=x0||y1<=y0)return out;
  if(overscan){
   // Prove each complete live quad before source clipping. A clipped fan or
   // an arbitrary mixed batch must not enter the cylindrical sprite path.
   unsigned corners=0;float area=0;const float width=x1-x0,height=y1-y0;
   for(const auto&v:xy){const bool right=std::abs(v[0]-x1)<=width*.0001f+.00001f,top=std::abs(v[1]-y1)<=height*.0001f+.00001f;if((!right&&std::abs(v[0]-x0)>width*.0001f+.00001f)||(!top&&std::abs(v[1]-y0)>height*.0001f+.00001f))return out;corners|=1U<<((right?1:0)+(top?2:0));}
   for(unsigned i=0;i<6;i+=3)area+=std::abs((xy[i+1][0]-xy[i][0])*(xy[i+2][1]-xy[i][1])-(xy[i+1][1]-xy[i][1])*(xy[i+2][0]-xy[i][0]))*.5f;
   if(corners!=15||std::abs(area-width*height)>width*height*.001f)return out;
  }
  bounds[0]=std::min(bounds[0],x0);bounds[1]=std::min(bounds[1],y0);bounds[2]=std::max(bounds[2],x1);bounds[3]=std::max(bounds[3],y1);
 }
 out.cloud=true;out.cloudSprites=count/6;out.sprite=bounds;out.material=std::uint64_t(gDP.textureImage.address)^(gDP.combine.mux*1099511628211ULL);return out;
}

// G_MWO_POINT_XYSCREEN and ZSCREEN explicitly replace projection output.
// A constant old homogeneous W is NOT a new UI distance: the source shader
// multiplies screen XY/Z by W before its ordinary raster normalization.
// Keep explicit S2DEX/world images, LLE, depth-backed sprites and FB samples out.
template<typename Params> bool ModifiedRasterUI(const Params&p,bool explicitScreenSpace=false,bool lle=false){
    if(!SharedCandidate()||explicitScreenSpace||lle||!GenericUiTarget()||
       gDP.otherMode.depthSource!=G_ZS_PIXEL||(gSP.geometryMode&(G_ZBUFFER|G_LIGHTING|G_FOG))||
       !p.vertices||!p.verticesCount||p.verticesCount>65536U)return false;
    for(unsigned tile=0;tile<2;++tile){const auto*t=gSP.textureTile[tile];
        if(t&&t->textureMode!=TEXTUREMODE_NORMAL)return false;
    }
    const unsigned count=p.elements?p.elementsCount:p.verticesCount;
    if(count<3||count>4096U)return false;
    if(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U)return false;
    float firstW=0,firstZ=0;
    for(unsigned i=0;i<count;++i){
        const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?
            static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];
        if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
        if((v.modify&(MODIFY_XY|MODIFY_Z))!=(MODIFY_XY|MODIFY_Z)||
           !std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w)||
           v.w<=.00001f||v.x< -1||v.x>VI.width+1.f||v.y< -1||v.y>two_d::LogicalHeight(VI.height)+1.f||
           v.z< -1.001f||v.z>1.001f)return false;
        if(i==0){firstW=v.w;firstZ=v.z;}
        else if(std::abs(v.w-firstW)>std::max(1.f,std::abs(firstW))*.00001f||std::abs(v.z-firstZ)>.00001f)return false;
    }
    return true;
}

// Explicit XYSCREEN rectangles can retain clip Z/W and RDP depth layering.
// Require rectangular topology and a constant screen-depth band rather than
// treating every XY-modified world primitive as UI. No projection inference.
template<typename Params> bool ModifiedXYQuad(const Params&p,bool explicitScreenSpace=false,bool lle=false,unsigned depthBand=0){
    if(!SharedCandidate()||explicitScreenSpace||lle||
       (gSP.geometryMode&(G_LIGHTING|G_FOG))||!p.vertices||p.verticesCount>65536U||
       two_d::TargetGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,
          unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible)return false;
    for(unsigned tile=0;tile<2;++tile)if(gSP.textureTile[tile]&&gSP.textureTile[tile]->textureMode!=TEXTUREMODE_NORMAL)return false;
    const unsigned count=p.elements?p.elementsCount:p.verticesCount;
    if(count!=6||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return false;
    float x[6]{},y[6]{},x0=1e9f,y0=1e9f,x1=-1e9f,y1=-1e9f,w0=0,z0=0;
    for(unsigned i=0;i<6;++i){
        const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];
        if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
        if((v.modify&MODIFY_XY)!=MODIFY_XY||(v.modify&MODIFY_Z)||!std::isfinite(v.x)||!std::isfinite(v.y)||
           !std::isfinite(v.z)||!std::isfinite(v.w)||v.w<=.00001f||v.x<-float(VI.width)||v.x>2.f*VI.width||
           v.y<-float(two_d::LogicalHeight(VI.height))||v.y>2.f*two_d::LogicalHeight(VI.height))return false;
        const float z=v.z/v.w;if(depthBand==1?(z<.9f||z>1.001f):depthBand==2?(z<0||z>1.001f):(z<0||z>.01f))return false;
        if(i==0){w0=v.w;z0=z;}else if(std::abs(v.w-w0)>std::max(1.f,w0)*.00001f||std::abs(z-z0)>.000001f)return false;
        x[i]=v.x;y[i]=v.y;x0=std::min(x0,v.x);x1=std::max(x1,v.x);y0=std::min(y0,v.y);y1=std::max(y1,v.y);
    }
    if(x1<=x0||y1<=y0)return false;unsigned corners=0,frequency[4]{};
    for(unsigned i=0;i<6;++i){if((x[i]!=x0&&x[i]!=x1)||(y[i]!=y0&&y[i]!=y1))return false;const unsigned corner=(x[i]==x1?1:0)+(y[i]==y1?2:0);corners|=1U<<corner;++frequency[corner];}
    if(!((frequency[0]==2&&frequency[3]==2&&frequency[1]==1&&frequency[2]==1)||
         (frequency[1]==2&&frequency[2]==2&&frequency[0]==1&&frequency[3]==1)))return false;
    // Both triangles must have nonzero area, preventing two disconnected edges.
    for(unsigned i:{0U,3U})if((x[i+1]-x[i])*(y[i+2]-y[i])==(x[i+2]-x[i])*(y[i+1]-y[i]))return false;
    return corners==15;
}

template<typename Params> bool ModifiedXYQuadUI(const Params&p,bool explicitScreenSpace=false,bool lle=false){
    return ModifiedXYQuad(p,explicitScreenSpace,lle,false);
}
// Original far screen-depth artwork belongs behind the world, not on HUD.
// Keep sparse mid-depth overlays and anything issued after the world excluded.
template<typename Params> bool ModifiedXYQuadBackdrop(const Params&p,bool explicitScreenSpace=false,bool lle=false){
    return !gSharedPhase.world&&gSP.texture.on&&
        gDP.scissor.ulx<=1&&gDP.scissor.uly<=1&&gDP.scissor.lrx>=VI.width-1.f&&
        gDP.scissor.lry>=two_d::LogicalHeight(VI.height)-1.f&&ModifiedXYQuad(p,explicitScreenSpace,lle,true);
}

// A pixel-addressed startup image may retain an ordinary geometric Z/W.
// Admit only complete opaque image tiles before any world geometry, under an
// identity model and canonical lens. XYSCREEN is authoritative; no world mesh
// or later depth-bearing overlay can enter this finite source-art route.
template<typename Params> bool ModifiedImageCanvasBackdrop(const Params&p,bool lle=false){
 if(gSharedPhase.world||gSharedPhase.geometry||lle||!gSP.texture.on||gSP.matrix.modelViewi>=32||gSP.matrix.rmgxrForcedCombined||
    !gDP.otherMode.depthCompare||!gDP.otherMode.depthUpdate||gDP.otherMode.depthSource!=G_ZS_PIXEL||gDP.otherMode.cycleType>G_CYC_2CYCLE||
    (gDP.textureImage.format!=G_IM_FMT_CI&&gDP.textureImage.format!=G_IM_FMT_RGBA)||!ModifiedXYQuad(p,p.rmgxrScreenSpace,lle,2))return false;
 const float*model=&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0];
 for(unsigned i=0;i<16;++i)if(!std::isfinite(model[i])||std::abs(model[i]-(i%5==0?1.f:0.f))>1e-5f)return false;
 const float*projection=&gSP.matrix.projection[0][0];camera::Matrix inverse;
 if(!camera::InversePerspective(projection,inverse))return false;
 for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,12U,13U,15U})if(std::abs(projection[i])>1e-5f)return false;
 if(gDP.scissor.ulx>1||gDP.scissor.uly>1||gDP.scissor.lrx<VI.width-1.f||gDP.scissor.lry<two_d::LogicalHeight(VI.height)-1.f)return false;
 const unsigned count=p.elements?p.elementsCount:p.verticesCount;float left=1e9f,top=1e9f,right=-1e9f,bottom=-1e9f;
 for(unsigned i=0;i<count;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];const auto&v=p.vertices[j];
  if(v.x<0||v.y<0||v.x>VI.width*1.25f||v.y>two_d::LogicalHeight(VI.height)*1.25f||!std::isfinite(v.a)||v.a<.999f||v.a>1.001f)return false;left=std::min(left,v.x);top=std::min(top,v.y);right=std::max(right,v.x);bottom=std::max(bottom,v.y);
 }
 return left<VI.width&&top<two_d::LogicalHeight(VI.height)&&right>0&&bottom>0;
}

// CPU-pretransformed UI can use clip XY without issuing XYSCREEN edits.
// Require identity modelview, exact live lens recombination, a rectangular
// near-depth quad whose Z deliberately does NOT obey that perspective lens.
template<typename Params> bool PretransformedQuadUI(const Params&p,bool explicitScreenSpace=false,bool lle=false){
    if(!SharedCandidate()||!gSharedPhase.world||explicitScreenSpace||lle||!gSP.texture.on||
       (gSP.geometryMode&(G_LIGHTING|G_FOG))||gSP.matrix.modelViewi>=32||(gSP.changed&CHANGED_MATRIX)||
       !p.vertices||p.verticesCount>65536U||
       two_d::TargetGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,
           unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible)return false;
    for(unsigned tile=0;tile<2;++tile)if(gSP.textureTile[tile]&&gSP.textureTile[tile]->textureMode!=TEXTUREMODE_NORMAL)return false;
    const float*projection=&gSP.matrix.projection[0][0];const float*combined=&gSP.matrix.combined[0][0];
    const float*model=&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0];
    for(unsigned i=0;i<16;++i)if(!std::isfinite(projection[i])||combined[i]!=projection[i]||model[i]!=(i%5==0?1.f:0.f))return false;
    for(unsigned i:{1U,2U,3U,4U,6U,7U,12U,13U,15U})if(std::abs(projection[i])>.000001f)return false;
    if(projection[0]<=0||projection[5]<=0||projection[10]>=-.9f||projection[11]>=-.00001f||projection[14]>=0)return false;
    const unsigned count=p.elements?p.elementsCount:p.verticesCount;
    if(count!=6||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return false;
    float x[6]{},y[6]{},x0=1e9f,y0=1e9f,x1=-1e9f,y1=-1e9f,w0=0,z0=0;
    for(unsigned i=0;i<6;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];
        if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
        if((v.modify&(MODIFY_XY|MODIFY_Z))||!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w)||v.w<=.00001f)return false;
        const float z=v.z/v.w;if(z<0||z>.01f||std::abs(v.x/v.w)>2||std::abs(v.y/v.w)>2)return false;
        const float expected=projection[10]/projection[11]+projection[14]/v.w;
        if(std::abs(z-expected)<.05f)return false; // ordinary world billboard/quad
        if(i==0){w0=v.w;z0=z;}else if(std::abs(v.w-w0)>std::max(1.f,w0)*.00001f||std::abs(z-z0)>.000001f)return false;
        x[i]=v.x;y[i]=v.y;x0=std::min(x0,v.x);x1=std::max(x1,v.x);y0=std::min(y0,v.y);y1=std::max(y1,v.y);
    }
    if(x1<=x0||y1<=y0)return false;unsigned frequency[4]{};
    for(unsigned i=0;i<6;++i){if((x[i]!=x0&&x[i]!=x1)||(y[i]!=y0&&y[i]!=y1))return false;++frequency[(x[i]==x1?1:0)+(y[i]==y1?2:0)];}
    for(unsigned i:{0U,3U})if((x[i+1]-x[i])*(y[i+2]-y[i])==(x[i+2]-x[i])*(y[i+1]-y[i]))return false;
    return (frequency[0]==2&&frequency[3]==2&&frequency[1]==1&&frequency[2]==1)||
           (frequency[1]==2&&frequency[2]==2&&frequency[0]==1&&frequency[3]==1);
}

// Match the RDP alpha equation (A-B)*C+D. One-cycle rendering uses stage1;
// COMBINED in that stage is zero, as in Combiner.cpp. In two-cycle mode only
// live references to stage0 propagate its shade-alpha dependency.
inline bool CanvasAlphaUsesShade(){
    const auto stage=[](unsigned a,unsigned b,unsigned c,unsigned d,bool previous){
        const auto source=[&](unsigned value){return value==4||(value==0&&previous);};
        return source(d)||(a!=b&&c!=7&&(source(a)||source(b)||c==4));
    };
    const auto&c=gDP.combine;
    const bool previous=gDP.otherMode.cycleType==G_CYC_2CYCLE&&stage(c.saA0,c.sbA0,c.mA0,c.aA0,false);
    return stage(c.saA1,c.sbA1,c.mA1,c.aA1,previous);
}
inline bool CanvasVertexAlpha(float alpha){
    return std::isfinite(alpha)&&alpha>=0&&alpha<=1.01f&&(!CanvasAlphaUsesShade()||alpha>=.99f);
}
// Learn a source-pixel canvas from rectangular modified-XY/Z tiles, before
// the world. The same bounded history is used for ordinary clip-space tiles.
// A sparse caption/icon family cannot establish full union coverage.
template<typename Params> bool ModifiedRasterBackdrop(const Params&p,bool explicitScreenSpace=false,bool lle=false){
    if(gSharedPhase.world||!ModifiedRasterUI(p,explicitScreenSpace,lle)||!gSP.texture.on||
       gDP.otherMode.alphaCompare!=G_AC_NONE||
       gDP.scissor.ulx>1||gDP.scissor.uly>1||gDP.scissor.lrx<VI.width-1.f||
       gDP.scissor.lry<two_d::LogicalHeight(VI.height)-1.f)return false;
    if(gDP.otherMode.forceBlender&&!(gDP.otherMode.cycleType==G_CYC_1CYCLE&&
       gDP.otherMode.c1_m1a==0&&gDP.otherMode.c1_m1b==0&&gDP.otherMode.c1_m2a==1&&gDP.otherMode.c1_m2b==0))return false;
    const unsigned count=p.elements?p.elementsCount:p.verticesCount;if(count!=6)return false;
    const auto index=[&](unsigned i){return !p.elements?i:unsigned(p.elementsType)==0x1401U?
        unsigned(static_cast<const u8*>(p.elements)[i]):unsigned(static_cast<const u16*>(p.elements)[i]);};
    float x0=1e9f,y0=1e9f,x1=-1e9f,y1=-1e9f;
    for(unsigned i=0;i<6;++i){const auto&v=p.vertices[index(i)];
        if(!CanvasVertexAlpha(v.a))return false;
        x0=std::min(x0,v.x);x1=std::max(x1,v.x);y0=std::min(y0,v.y);y1=std::max(y1,v.y);
    }
    if(x1<=x0||y1<=y0)return false;
    unsigned corners[2]{};
    for(unsigned i=0;i<6;++i){const auto&v=p.vertices[index(i)];
        if((std::abs(v.x-x0)>.001f&&std::abs(v.x-x1)>.001f)||
           (std::abs(v.y-y0)>.001f&&std::abs(v.y-y1)>.001f))return false;
        corners[i/3]|=1U<<((std::abs(v.x-x1)<.001f?1:0)+(std::abs(v.y-y1)<.001f?2:0));
    }
    const unsigned diagonal=corners[0]&corners[1];
    if((corners[0]|corners[1])!=15||(diagonal!=6&&diagonal!=9))return false;
    return gSharedCanvas.Observe(ScreenFamily()^0x4d4f444946494544ULL,
        2*x0/VI.width-1,2*y0/two_d::LogicalHeight(VI.height)-1,
        2*x1/VI.width-1,2*y1/two_d::LogicalHeight(VI.height)-1);
}

// A pixel-camera model drawn inside a previously filled, inset menu canvas
// retains source screen placement and its own Z ordering. Test coverage relative
// to the visible scissor, rather than lowering the global full-canvas threshold.
template<typename Params> bool RasterOrthoModelUI(const Params&p){
 if(!SharedCandidate()||gSharedPhase.world||!PixelUI()||!gSP.texture.on||
    !gDP.otherMode.depthCompare||!gDP.otherMode.depthUpdate||gDP.otherMode.depthSource!=G_ZS_PIXEL||
    (gSP.geometryMode&G_FOG)||!p.vertices||!p.verticesCount||gSharedPhase.spriteRasterScope!=DmaMenuScope())return false;
 if(two_d::TargetGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible)return false;
 const float w=VI.width,h=two_d::LogicalHeight(VI.height),l=gDP.scissor.ulx,t=gDP.scissor.uly,r=gDP.scissor.lrx,b=gDP.scissor.lry;
 if(w<64||h<64||l<0||t<0||r>w||b>h||r-l<w*.75f||b-t<h*.75f||std::abs(l+r-w)>2||std::abs(t+b-h)>2)return false;
 for(unsigned axis=0;axis<2;++axis){const float half=(axis?h:w)*.5f;if(!std::isfinite(gSP.viewport.vscale[axis])||!std::isfinite(gSP.viewport.vtrans[axis])||std::abs(gSP.viewport.vscale[axis]-half)>1||std::abs(gSP.viewport.vtrans[axis]-half)>1)return false;}
 if(!VisibleRasterCanvasCovered())return false;
 for(unsigned i=0;i<2;++i)if(gSP.textureTile[i]&&gSP.textureTile[i]->textureMode!=TEXTUREMODE_NORMAL)return false;
 const unsigned n=p.elements?p.elementsCount:p.verticesCount;if(n<3||n>4096||n%3||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return false;
 for(unsigned i=0;i<n;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?unsigned(static_cast<const u8*>(p.elements)[i]):unsigned(static_cast<const u16*>(p.elements)[i]);if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
  if(v.modify||!std::isfinite(v.w)||std::abs(v.w-1)>.0001f||!CanvasVertexAlpha(v.a))return false;
  const float x=v.x/v.w,y=v.y/v.w,z=v.z/v.w;if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||std::abs(x)>1.001f||std::abs(y)>1.001f||std::abs(z)>1.001f)return false;
 }
 return true;
}

// A pixel-scale orthographic lens can include a rigid view rotation. These
// bounded 3D menu models follow a current source-pixel UI batch in the SAME
// target/scissor. Keep their source projection and varying depth on the HUD;
// do not attempt perspective world recovery from an affine camera.
template<typename Params> bool AffinePixelModelUI(const Params&p){
 if(!SharedCandidate()||gSharedPhase.world||gSharedPhase.affineModelUiScope!=DmaMenuScope()||!gSP.texture.on||
    !gDP.otherMode.depthCompare||!gDP.otherMode.depthUpdate||gDP.otherMode.depthSource!=G_ZS_PIXEL||
    !(gSP.geometryMode&G_ZBUFFER)||(gSP.geometryMode&G_FOG)||!p.vertices||!p.verticesCount)return false;
 if(two_d::TargetGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible)return false;
 const float width=VI.width,height=two_d::LogicalHeight(VI.height);
 const std::array<float,4>clip{float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)};
 for(unsigned i=0;i<4;++i)if(!std::isfinite(clip[i])||std::abs(clip[i]-gSharedPhase.affineModelUiClip[i])>1)return false;
 if(std::abs(clip[0])>1||std::abs(clip[2]-width)>1||clip[1]<0||clip[3]>height||clip[3]-clip[1]<height*.5f||std::abs(clip[1]+clip[3]-height)>2)return false;
 for(unsigned axis=0;axis<2;++axis){const float half=(axis?height:width)*.5f;if(!std::isfinite(gSP.viewport.vscale[axis])||!std::isfinite(gSP.viewport.vtrans[axis])||std::abs(gSP.viewport.vscale[axis]-half)>1||std::abs(gSP.viewport.vtrans[axis]-half)>1)return false;}
 const float*m=&gSP.matrix.projection[0][0];for(unsigned i=0;i<16;++i)if(!std::isfinite(m[i]))return false;
 if(std::abs(m[3])>1e-6f||std::abs(m[7])>1e-6f||std::abs(m[11])>1e-6f||std::abs(m[15]-1)>.0001f)return false;
 float norm[3]{};for(unsigned r=0;r<3;++r)norm[r]=std::sqrt(m[r]*m[r]+m[4+r]*m[4+r]+m[8+r]*m[8+r]);
 if(std::abs(norm[0]*width-2)>.04f||std::abs(norm[1]*height-2)>.04f||norm[2]<1e-7f||norm[2]>=std::max(norm[0],norm[1]))return false;
 for(unsigned a=0;a<3;++a)for(unsigned b=a+1;b<3;++b)if(std::abs(m[a]*m[b]+m[a+4]*m[b+4]+m[a+8]*m[b+8])>norm[a]*norm[b]*.003f)return false;
 for(unsigned i=0;i<2;++i)if(gSP.textureTile[i]&&gSP.textureTile[i]->textureMode!=TEXTUREMODE_NORMAL)return false;
 const unsigned n=p.elements?p.elementsCount:p.verticesCount;if(n<3||n>4096||n%3||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return false;
 float x0=1e9f,y0=1e9f,x1=-1e9f,y1=-1e9f;
 for(unsigned i=0;i<n;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?unsigned(static_cast<const u8*>(p.elements)[i]):unsigned(static_cast<const u16*>(p.elements)[i]);if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
  if(v.modify||!std::isfinite(v.w)||std::abs(v.w-1)>.0001f||!std::isfinite(v.a)||v.a<0||v.a>1.001f)return false;
  if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||std::abs(v.x)>.9f||std::abs(v.y)>.9f||std::abs(v.z)>1.001f)return false;
  x0=std::min(x0,v.x);x1=std::max(x1,v.x);y0=std::min(y0,v.y);y1=std::max(y1,v.y);
 }
 return x1>x0&&y1>y0&&x1-x0<=1.25f&&y1-y0<=1.25f;
}

// Small depthless animated meshes can be authored in a homogeneous ortho
// camera. Preserve their source screen position instead of recovering a world
// camera from a projection with no perspective W axis. Lighting remains valid.
template<typename Params> bool HomogeneousOrthoMeshUI(const Params&p,bool explicitScreenSpace=false,bool lle=false){
 if(!SharedCandidate()||explicitScreenSpace||lle||!gSharedPhase.background||!GenericUiTarget()||
    !gSP.texture.on||(gSP.geometryMode&(G_ZBUFFER|G_FOG))||gDP.otherMode.depthSource!=G_ZS_PIXEL||
    !p.vertices||!p.verticesCount||p.verticesCount>65536U)return false;
 const float*m=&gSP.matrix.projection[0][0];
 for(unsigned i=0;i<16;++i)if(!std::isfinite(m[i]))return false;
 for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,11U})if(std::abs(m[i])>.000001f)return false;
 if(m[15]<=1.0001f||m[0]<=1e-8f||m[5]<=1e-8f||std::abs(m[10])<1e-8f)return false;
 for(unsigned i=0;i<2;++i){const auto*t=gSP.textureTile[i];if(t&&t->textureMode!=TEXTUREMODE_NORMAL)return false;}
 const unsigned n=p.elements?p.elementsCount:p.verticesCount;
 if(n<3||n>4096U||n%3||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return false;
 float x0=1e9f,y0=1e9f,x1=-1e9f,y1=-1e9f;
 for(unsigned i=0;i<n;++i){
  const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?unsigned(static_cast<const u8*>(p.elements)[i]):unsigned(static_cast<const u16*>(p.elements)[i]);
  if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
  if(v.modify||!std::isfinite(v.w)||std::abs(v.w-m[15])>m[15]*.00001f||!CanvasVertexAlpha(v.a))return false;
  const float x=v.x/v.w,y=v.y/v.w,z=v.z/v.w;
  if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||std::abs(x)>1.001f||std::abs(y)>1.001f||std::abs(z)>1.001f)return false;
  x0=std::min(x0,x);x1=std::max(x1,x);y0=std::min(y0,y);y1=std::max(y1,y);
 }
 return x1>x0+.00001f&&y1>y0+.00001f&&x1-x0<=.5f&&y1-y0<=.5f;
}

// Authored panels can use arbitrary orthographic source units rather than
// pixel units. Require an established 2D canvas, no world/depth, and a finite
// axis-aligned two-triangle panel with constant homogeneous depth and W.
// Keep vertex alpha, including transparent corners, in the original shader.
template<typename Params> bool FlatPanelVertices(const Params&p,float clipLimit,const float*cameraPlane=nullptr){
 if(!p.vertices)return false;
 const unsigned count=p.elements?p.elementsCount:p.verticesCount;
 if(count!=6||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return false;
 for(unsigned i=0;i<2;++i){const auto*tile=gSP.textureTile[i];if(tile&&tile->textureMode!=TEXTUREMODE_NORMAL)return false;}
 float x[6],y[6],x0=1e9f,y0=1e9f,x1=-1e9f,y1=-1e9f,w=0,z=0;
 for(unsigned i=0;i<6;++i){
  const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?unsigned(static_cast<const u8*>(p.elements)[i]):unsigned(static_cast<const u16*>(p.elements)[i]);
  if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
  if(v.modify||!std::isfinite(v.w)||v.w<=.00001f||!std::isfinite(v.z)||!std::isfinite(v.a)||v.a<0||v.a>1.01f)return false;
  x[i]=v.x/v.w;y[i]=v.y/v.w;const float depth=v.z/v.w;
  if(!std::isfinite(x[i])||!std::isfinite(y[i])||std::abs(x[i])>clipLimit||std::abs(y[i])>clipLimit||std::abs(depth)>1.001f)return false;
  if(cameraPlane&&(std::abs(v.w-cameraPlane[15])>1e-5f*cameraPlane[15]||
                    std::abs(depth-cameraPlane[14]/cameraPlane[15])>1e-5f))return false;
  if(!i){w=v.w;z=depth;}else if(std::abs(v.w-w)>.00001f*std::max(1.f,std::abs(w))||std::abs(depth-z)>.00001f)return false;
  x0=std::min(x0,x[i]);x1=std::max(x1,x[i]);y0=std::min(y0,y[i]);y1=std::max(y1,y[i]);
 }
 if(x1-x0<.00001f||y1-y0<.00001f)return false;
 unsigned corners[2]{};
 for(unsigned i=0;i<6;++i){
  if((std::abs(x[i]-x0)>.00001f&&std::abs(x[i]-x1)>.00001f)||(std::abs(y[i]-y0)>.00001f&&std::abs(y[i]-y1)>.00001f))return false;
  corners[i/3]|=1U<<((std::abs(x[i]-x1)<.00001f?1:0)+(std::abs(y[i]-y1)<.00001f?2:0));
 }
 const unsigned diagonal=corners[0]&corners[1];
 return (corners[0]|corners[1])==15&&(diagonal==6||diagonal==9);
}

template<typename Params> bool OrthoPanelVertices(const Params&p,float clipLimit=1.001f,const float*lens=nullptr){
 const float*m=lens?lens:&gSP.matrix.projection[0][0];
 float normalized[16];if(std::isfinite(m[15])&&m[15]>0&&std::abs(m[15]-1)<=.01f&&m[15]!=1){for(unsigned k=0;k<16;++k)normalized[k]=m[k]/m[15];m=normalized;}
 for(unsigned i=0;i<16;++i)if(!std::isfinite(m[i]))return false;
 for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,11U})if(std::abs(m[i])>.000001f)return false;
 if(std::abs(m[15]-1)>.000001f||std::abs(m[0])<1e-8f||std::abs(m[5])<1e-8f||std::abs(m[10])<1e-8f)return false;
 return FlatPanelVertices(p,clipLimit);
}

// Authored screen artwork may intentionally overscan the source raster.
// Keep its original clip/scissor on HUD instead of rejecting whole tiles whose
// far edges are outside NDC. Never admit a depth-bearing/established world.
template<typename Params>bool OverscanPixelPanelUI(const Params&p){
 if(!SharedCandidate()||!PixelUI()||!GenericUiTarget()||gSharedPhase.world||!gSP.texture.on||
    gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||gDP.otherMode.depthSource!=G_ZS_PIXEL||
    (gSP.geometryMode&(G_ZBUFFER|G_LIGHTING|G_FOG))||gSP.matrix.modelViewi>=32||gSP.matrix.rmgxrForcedCombined||gSP.matrix.rmgxrDmaMatrix[gSP.matrix.modelViewi])return false;
 const float w=VI.width,h=two_d::LogicalHeight(VI.height);
 for(unsigned axis=0;axis<2;++axis){const float half=(axis?h:w)*.5f;if(!std::isfinite(gSP.viewport.vscale[axis])||!std::isfinite(gSP.viewport.vtrans[axis])||std::abs(gSP.viewport.vscale[axis]-half)>1||std::abs(gSP.viewport.vtrans[axis]-half)>1)return false;}
 if(std::abs(gDP.scissor.ulx)>1||std::abs(gDP.scissor.uly)>1||std::abs(gDP.scissor.lrx-w)>1||std::abs(gDP.scissor.lry-h)>1)return false;
 const float*m=&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0];for(unsigned i=0;i<16;++i)if(!std::isfinite(m[i]))return false;
 for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,11U})if(std::abs(m[i])>1e-6f)return false;
 if(std::abs(m[15]-1)>1e-6f||std::abs(m[0])<1e-8f||std::abs(m[5])<1e-8f)return false;
 camera::Matrix projection,model;std::copy_n(&gSP.matrix.projection[0][0],16,projection.begin());std::copy_n(m,16,model.begin());const auto expected=camera::Multiply(projection,model);
 for(unsigned i=0;i<16;++i)if(!std::isfinite((&gSP.matrix.combined[0][0])[i])||std::abs(expected[i]-(&gSP.matrix.combined[0][0])[i])>1e-5f)return false;
 return !OrthoPanelVertices(p,1.1f)&&OrthoPanelVertices(p,1.5f);
}

// An explicit combined-matrix load may supply the source pixel camera while
// the ordinary projection slot is zero. Identity MV and flat bounded panels
// distinguish this HUD family from an unresolved forced 3D camera.
template<typename Params> bool ForcedPixelPanelUI(const Params&p,bool lle=false){
 if(!SharedCandidate()||lle||!gSP.matrix.rmgxrForcedCombined||!GenericUiTarget()||!gSP.texture.on||
    gSP.matrix.modelViewi>=32||gDP.otherMode.depthSource!=G_ZS_PIXEL||(gSP.geometryMode&(G_ZBUFFER|G_LIGHTING|G_FOG)))return false;
 for(unsigned i=0;i<16;++i){if((&gSP.matrix.projection[0][0])[i]!=0)return false;
  const float v=(&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0])[i];if(!std::isfinite(v)||std::abs(v-(i%5==0?1.f:0.f))>.000001f)return false;}
 const float*m=&gSP.matrix.combined[0][0];
 for(unsigned axis=0;axis<2;++axis){const float half=(axis?two_d::LogicalHeight(VI.height):VI.width)*.5f;
  if(!std::isfinite(gSP.viewport.vscale[axis])||!std::isfinite(gSP.viewport.vtrans[axis])||std::abs(gSP.viewport.vscale[axis]-half)>1||std::abs(gSP.viewport.vtrans[axis]-half)>1)return false;}
 if(two_d::PixelOrtho(m,VI.width,VI.height))return OrthoPanelVertices(p,1.1f,m);

 // Late menu cards can use a forced perspective matrix while every vertex
 // stays on the screen-facing plane through its origin. Keep their source
 // clip positions and submit them to the same HUD as the surrounding UI.
 if(!gSharedPhase.world||(gDP.textureImage.format!=G_IM_FMT_CI&&gDP.textureImage.format!=G_IM_FMT_IA)||
    gDP.textureImage.size!=G_IM_SIZ_8b)return false;
 if(std::abs(gDP.scissor.ulx)>1||std::abs(gDP.scissor.uly)>1||
    std::abs(gDP.scissor.lrx-float(VI.width))>1||
    std::abs(gDP.scissor.lry-float(two_d::LogicalHeight(VI.height)))>1)return false;
 for(unsigned i=0;i<16;++i)if(!std::isfinite(m[i]))return false;
 for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U})if(std::abs(m[i])>1e-6f)return false;
 if(m[0]<=0||m[5]>=0||std::abs(m[11]-1.f)>1e-6f||m[10]<1.f||
    m[15]<=1.f||m[14]<=0.f||m[14]>=m[15])return false;
 return FlatPanelVertices(p,1.001f,m);
}

// An inset source viewport may have its own pixel orthographic camera. The
// camera still addresses the complete VI raster; preserve that raster mapping
// when copying its flat rectangles to HUD, including overscanned border tiles.
inline bool InsetPixelPanelCamera(){
 if(!SharedCandidate()||!GenericUiTarget()||gSP.matrix.modelViewi>=32||gSP.matrix.rmgxrForcedCombined||gSP.matrix.rmgxrDmaMatrix[gSP.matrix.modelViewi]||
    (gSP.geometryMode&(G_LIGHTING|G_FOG))||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||gDP.otherMode.depthSource!=G_ZS_PIXEL)return false;
 const float*m=&gSP.matrix.projection[0][0],*model=&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0];
 for(unsigned i=0;i<16;++i)if(!std::isfinite(m[i])||!std::isfinite(model[i])||!std::isfinite((&gSP.matrix.combined[0][0])[i]))return false;
 // Unit in-plane model rotation/translation still belongs to this pixel camera.
 for(unsigned i:{2U,3U,6U,7U,8U,9U,11U,14U})if(std::abs(model[i])>1e-5f)return false;
 if(std::abs(model[10]-1)>1e-5f||std::abs(model[15]-1)>1e-5f||std::abs(model[0]-model[5])>.0001f||std::abs(model[1]+model[4])>.0001f||std::abs(model[0]*model[0]+model[1]*model[1]-1)>.01f)return false;
 camera::Matrix pm,mm;std::copy_n(m,16,pm.begin());std::copy_n(model,16,mm.begin());const auto expected=camera::Multiply(pm,mm);
 for(unsigned i=0;i<16;++i)if(std::abs((&gSP.matrix.combined[0][0])[i]-expected[i])>.00005f)return false;
 for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,11U,14U})if(std::abs(m[i])>1e-6f)return false;
 if(m[0]<=0||m[5]<=0||std::abs(m[10]+1)>.001f||std::abs(m[15]-1)>1e-6f)return false;
 const float extent[2]={float(VI.width),float(two_d::LogicalHeight(VI.height))};
 for(unsigned axis=0;axis<2;++axis){const float size=extent[axis],scale=gSP.viewport.vscale[axis],centre=gSP.viewport.vtrans[axis],metric=m[axis*5];
  if(!std::isfinite(scale)||!std::isfinite(centre)||scale<size*.4f||scale>size*.49f||std::abs(centre-size*.5f)>1||
     std::abs(metric*centre+m[12+axis])>.002f||std::abs(2/metric-2*scale)>2.1f)return false;
 }
 return gDP.scissor.ulx>=0&&gDP.scissor.uly>=0&&gDP.scissor.lrx<=VI.width&&gDP.scissor.lry<=extent[1]&&
  std::abs(gDP.scissor.ulx+gDP.scissor.lrx-VI.width)<=2&&std::abs(gDP.scissor.uly+gDP.scissor.lry-extent[1])<=2;
}
template<typename Params> bool InsetPixelPanelUI(const Params&p,bool lle=false){
 if(lle||p.rmgxrScreenSpace||!gSharedPhase.world||!p.vertices||!InsetPixelPanelCamera())return false;
 const unsigned count=p.elements?p.elementsCount:p.verticesCount;
 if(count<3||count>96||count%3||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return false;
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return false;
 for(unsigned i=0;i<count;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
  for(float f:{v.x,v.y,v.z,v.w,v.a})if(!std::isfinite(f))return false;
  if(v.modify||v.a<0||v.a>1.001f||std::abs(v.x)>1.26f||std::abs(v.y)>1.26f||std::abs(v.w-1)>1e-5f||std::abs(v.z)>1e-5f)return false;
 }
 return true;
}

template<typename Params> bool OrthoPanelUI(const Params&p,bool explicitScreenSpace=false,bool lle=false){
 if(!SharedCandidate()||explicitScreenSpace||lle||!gSharedPhase.background||gSharedPhase.world||!GenericUiTarget()||
    (gSP.geometryMode&(G_ZBUFFER|G_LIGHTING|G_FOG))||gDP.otherMode.depthSource!=G_ZS_PIXEL||
    !p.vertices||!p.verticesCount||p.verticesCount>65536U)return false;
 return OrthoPanelVertices(p);
}

// A late textured screen tile can intentionally compare Z without writing it.
// Require an authored pixel camera, full source viewport, and a rectangular
// constant-W/Z panel. Perspective billboards and depth-writing world tiles
// retain the ordinary world route. DrawHud preserves the source depth test.
template<typename Params> bool DepthTestedPixelPanelUI(const Params&p){
 if(!SharedCandidate()||!gSharedPhase.world||!PixelUI()||!gSP.texture.on||
    !gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||gDP.otherMode.depthSource!=G_ZS_PIXEL||
    (gSP.geometryMode&(G_LIGHTING|G_FOG))||!p.vertices||!p.verticesCount||p.verticesCount>65536U)return false;
 if(two_d::TargetGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,
    unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible)return false;
 for(unsigned i=0;i<2;++i)if(!std::isfinite(gSP.viewport.vscale[i])||!std::isfinite(gSP.viewport.vtrans[i]))return false;
 if(std::abs(gSP.viewport.vscale[0]-VI.width*.5f)>1||std::abs(gSP.viewport.vscale[1]-VI.height*.5f)>1||
    std::abs(gSP.viewport.vtrans[0]-VI.width*.5f)>1||std::abs(gSP.viewport.vtrans[1]-VI.height*.5f)>1)return false;
 return OrthoPanelVertices(p);
}

// Pixel-camera menu panels can use a real source depth buffer for ordering,
// including lit/fogged paper and portraits. Keep their original shader and Z
// on the independent HUD target, only before any native world is established.
// Late pixel-camera screen meshes can retain their own depth ordering. Each
// triangle must remain on the near UI clip plane; decorative edges need not be rectangular.
template<typename Params> bool LateDepthPixelMeshUI(const Params&p){
 if(!SharedCandidate()||!gSharedPhase.world||!PixelUI()||!gSP.texture.on||!gDP.otherMode.depthCompare||!gDP.otherMode.depthUpdate||
    gDP.otherMode.depthSource!=G_ZS_PIXEL||(gSP.geometryMode&(G_LIGHTING|G_FOG))||!p.vertices||!p.verticesCount)return false;
 if(two_d::TargetGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible)return false;
 for(unsigned i=0;i<2;++i){const float half=(i?float(two_d::LogicalHeight(VI.height)):float(VI.width))*.5f;if(!std::isfinite(gSP.viewport.vscale[i])||!std::isfinite(gSP.viewport.vtrans[i])||std::abs(gSP.viewport.vscale[i]-half)>1||std::abs(gSP.viewport.vtrans[i]-half)>1)return false;}
 const unsigned n=p.elements?p.elementsCount:p.verticesCount;if(n<3||n>4096||n%3||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return false;
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return false;
 for(unsigned i=0;i<n;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?unsigned(static_cast<const u8*>(p.elements)[i]):unsigned(static_cast<const u16*>(p.elements)[i]);if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
  if(v.modify||!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.w)||!std::isfinite(v.z)||!std::isfinite(v.a)||v.a<0||v.a>1.01f||
     std::abs(v.w-1)>.00001f||std::abs(v.z)>.00001f||std::abs(v.x)>1.001f||std::abs(v.y)>1.001f)return false;
 }
 return true;
}
template<typename Params> bool EarlyDepthPixelPanelUI(const Params&p){
 if(!SharedCandidate()||gSharedPhase.world||!PixelUI()||!gSP.texture.on||
    !(gSP.geometryMode&G_ZBUFFER)||!gDP.otherMode.depthCompare||!gDP.otherMode.depthUpdate||
    gDP.otherMode.depthSource!=G_ZS_PIXEL||!p.vertices||!p.verticesCount||p.verticesCount>65536U)return false;
 if(two_d::TargetGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,
    unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible)return false;
 const float*m=&gSP.matrix.projection[0][0];
 if(m[0]<=0||m[5]<=0||std::abs(m[12])>.001f||std::abs(m[13])>.001f)return false;
 for(unsigned axis=0;axis<2;++axis){
  const float half=(axis?float(VI.height):float(VI.width))*.5f;
  if(!std::isfinite(gSP.viewport.vscale[axis])||!std::isfinite(gSP.viewport.vtrans[axis])||
     std::abs(gSP.viewport.vscale[axis]-half)>1||std::abs(gSP.viewport.vtrans[axis]-half)>1)return false;
 }
 if(OrthoPanelVertices(p))return true;
 // Scrolling flat artwork can cross the source viewport before clipping.
 // Only pure translations under the existing early pixel-camera proof may
 // overscan; tilted/scaled world models keep their ordinary geometry route.
 if(gSP.matrix.modelViewi>=32)return false;
 const float*model=&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0];
 for(unsigned k=0;k<12;++k)if(!std::isfinite(model[k])||std::abs(model[k]-(k%5==0?1.f:0.f))>1e-6f)return false;
 if(!std::isfinite(model[15])||std::abs(model[15]-1)>1e-6f)return false;
 return OrthoPanelVertices(p,3.01f);
}

// Late authored orthographic panels retain clip-space source placement even
// when the UI camera units and viewport differ from the current VI raster.
// Read-only Z comparison is valid UI evidence; depth-writing geometry is not.
template<typename Params> bool LateOrthoPanelUI(const Params&p){
 if(!SharedCandidate()||!gSharedPhase.world||
    !gSP.texture.on||gDP.otherMode.depthUpdate||gDP.otherMode.depthSource!=G_ZS_PIXEL||
    (gSP.geometryMode&(G_LIGHTING|G_FOG))||!p.vertices||!p.verticesCount||p.verticesCount>65536U)return false;
 if(two_d::TargetGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,
    unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible)return false;
 const float*m=&gSP.matrix.projection[0][0];
 // A centred, nondegenerate orthographic source camera, not a world lens.
 if(std::abs(m[12])>.001f||std::abs(m[13])>.001f||m[0]<=0||m[5]<=0)return false;
 for(unsigned axis=0;axis<2;++axis){
  const float scale=gSP.viewport.vscale[axis],centre=gSP.viewport.vtrans[axis];
  const float extent=axis?float(VI.height):float(VI.width);
  if(!std::isfinite(scale)||!std::isfinite(centre)||scale<=0||scale>extent||
     std::abs(centre-scale)>1)return false;
 }
 // Source UI axes must retain the same metric after viewport scaling.
 // Allow fixed-point projection and viewport rounding, not anisotropic world axes.
 const float xMetric=m[0]*gSP.viewport.vscale[0],yMetric=m[5]*gSP.viewport.vscale[1];
 if(std::abs(xMetric-yMetric)>std::max(xMetric,yMetric)*.02f)return false;
 return OrthoPanelVertices(p);
}

// Two-triangle source-pixel rectangles may rotate with a compass/map. Prove
// a planar rectangular parallelogram in source viewport pixels, not axis bounds.
template<typename Params> bool RotatedViewportPanel(const Params&p,float metricX=0,float metricY=0,float clipLimit=1.001f){
 const unsigned count=p.elements?p.elementsCount:p.verticesCount;
 if(count!=6||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return false;
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return false;
 float xy[4][2]{},z=0,w=0;unsigned used=0,freq[4]{},masks[2]{};
 for(unsigned i=0;i<6;++i){
  const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?unsigned(static_cast<const u8*>(p.elements)[i]):unsigned(static_cast<const u16*>(p.elements)[i]);
  if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
  if(v.modify||!std::isfinite(v.w)||v.w<=.00001f||!std::isfinite(v.z)||!std::isfinite(v.a)||v.a<0||v.a>1.01f)return false;
  const float x=v.x/v.w,y=v.y/v.w,depth=v.z/v.w;
  if(!std::isfinite(x)||!std::isfinite(y)||std::abs(x)>clipLimit||std::abs(y)>clipLimit||std::abs(depth)>1.001f)return false;
  if(!i){w=v.w;z=depth;}else if(std::abs(v.w-w)>.00001f*std::max(1.f,w)||std::abs(depth-z)>.00001f)return false;
  unsigned k=0;for(;k<used;++k)if(std::abs(xy[k][0]-x)<.00001f&&std::abs(xy[k][1]-y)<.00001f)break;
  if(k==used){if(used==4)return false;xy[used][0]=x;xy[used++][1]=y;}
  ++freq[k];masks[i/3]|=1U<<k;
 }
 if(used!=4||(masks[0]|masks[1])!=15)return false;
 unsigned shared[2]{},single[2]{},a=0,b=0,sharedMask=0;
 for(unsigned k=0;k<4;++k){if(freq[k]==2){if(a==2)return false;shared[a++]=k;sharedMask|=1U<<k;}else if(freq[k]==1){if(b==2)return false;single[b++]=k;}else return false;}
 if(a!=2||b!=2||(masks[0]&masks[1])!=sharedMask)return false;
 const unsigned A=shared[0],B=shared[1],C=single[0],D=single[1];
 if(std::abs(xy[A][0]+xy[B][0]-xy[C][0]-xy[D][0])>.00005f||
    std::abs(xy[A][1]+xy[B][1]-xy[C][1]-xy[D][1])>.00005f)return false;
 if(metricX<=0)metricX=gSP.viewport.vscale[0];if(metricY<=0)metricY=gSP.viewport.vscale[1];
 const float ux=(xy[A][0]-xy[C][0])*metricX,uy=(xy[A][1]-xy[C][1])*metricY;
 const float vx=(xy[B][0]-xy[C][0])*metricX,vy=(xy[B][1]-xy[C][1])*metricY;
 const float u2=ux*ux+uy*uy,v2=vx*vx+vy*vy;
 return u2>1e-6f&&v2>1e-6f&&std::abs(ux*vx+uy*vy)<=.002f*std::sqrt(u2*v2);
}

// Depthless flat sprite quads interleaved with a proved raster backdrop are
// a source screen composition. Keep sprites and following raster rows on the
// same HUD surface in painter order, rather than separating their spaces.
template<typename Params> bool ScreenSpriteCanvasUI(const Params&p){
 if(!SharedCandidate()||gSharedPhase.world||(!gSharedPhase.background&&!SpriteRasterCanvasActive())||!GenericUiTarget()||
    !gSP.texture.on||gDP.otherMode.depthSource!=G_ZS_PIXEL||gDP.otherMode.alphaCompare!=G_AC_THRESHOLD||
    (gSP.geometryMode&(G_LIGHTING|G_FOG))||!p.vertices||!p.verticesCount||p.verticesCount>65536U)return false;
 const float*m=&gSP.matrix.projection[0][0];for(unsigned i=0;i<16;++i)if(!std::isfinite(m[i]))return false;
 for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,12U,13U,15U})if(std::abs(m[i])>.000001f)return false;
 if(m[0]<=0||m[5]<=0||m[10]>=-1||m[14]>=0||std::abs(m[11]+1)>.000001f)return false;
 for(unsigned axis=0;axis<2;++axis){const float half=(axis?float(two_d::LogicalHeight(VI.height)):float(VI.width))*.5f;
  if(!std::isfinite(gSP.viewport.vscale[axis])||!std::isfinite(gSP.viewport.vtrans[axis])||
     std::abs(gSP.viewport.vscale[axis]-half)>1||std::abs(gSP.viewport.vtrans[axis]-half)>1)return false;
 }
 const unsigned count=p.elements?p.elementsCount:p.verticesCount;
 // A single font triangle may continue a proved sprite plane, never seed one.
 if(count==3&&SpriteCanvasActive()){
  for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return false;
  if(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U)return false;
  for(unsigned i=0;i<16;++i)if(std::abs(m[i]-gSharedPhase.spriteCanvasProjection[i])>.000001f)return false;
  float xy[3][2]{};
  for(unsigned i=0;i<3;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?unsigned(static_cast<const u8*>(p.elements)[i]):unsigned(static_cast<const u16*>(p.elements)[i]);
   if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
   if(v.modify||!std::isfinite(v.w)||!std::isfinite(v.z)||!std::isfinite(v.a)||v.a<0||v.a>1.01f||
      std::abs(v.w-gSharedPhase.spriteCanvasW)>.00001f*std::max(1.f,gSharedPhase.spriteCanvasW)||std::abs(v.z-gSharedPhase.spriteCanvasZ)>.00001f*std::max(1.f,std::abs(gSharedPhase.spriteCanvasZ)))return false;
   xy[i][0]=v.x/v.w;xy[i][1]=v.y/v.w;
   for(float value:xy[i])if(!std::isfinite(value)||std::abs(value)>16)return false;
  }
  return std::abs((xy[1][0]-xy[0][0])*(xy[2][1]-xy[0][1])-(xy[2][0]-xy[0][0])*(xy[1][1]-xy[0][1]))>1e-10f;
 }
 if(!RotatedViewportPanel(p,1/m[0],1/m[5],16))return false;
 gSharedPhase.spriteCanvas=true;gSharedPhase.spriteCanvasScope=DmaMenuScope();std::copy(m,m+16,gSharedPhase.spriteCanvasProjection.begin());const unsigned first=!p.elements?0:unsigned(p.elementsType)==0x1401U?unsigned(static_cast<const u8*>(p.elements)[0]):unsigned(static_cast<const u16*>(p.elements)[0]);gSharedPhase.spriteCanvasW=p.vertices[first].w;gSharedPhase.spriteCanvasZ=p.vertices[first].z;return true;
}

template<typename Params> bool ViewportPixelPanelUI(const Params&p){
 if(!gSharedPhase.world||!ViewportPixelUI()||!GenericUiTarget()||gDP.otherMode.depthSource!=G_ZS_PIXEL||
    (gSP.geometryMode&(G_LIGHTING|G_FOG))||!p.vertices||!p.verticesCount||p.verticesCount>65536U)return false;
 return OrthoPanelVertices(p)||RotatedViewportPanel(p);
}

// Explicit DMA affine screen draws retain a constant homogeneous W and
// zero source depth. A zero-depth billboard anchor is UI, unlike the verified
// positive-depth world anchors. Preserve original clip coordinates/alpha.
template<typename Params> bool DmaRasterUI(const Params&p,bool explicitScreenSpace=false,bool lle=false){
 if(!SharedCandidate()||explicitScreenSpace||lle||!GenericUiTarget()||gSP.matrix.modelViewi>=32U||
    !gSP.matrix.rmgxrDmaMatrix[gSP.matrix.modelViewi]||(gSP.changed&CHANGED_MATRIX)||
    (gSP.geometryMode&G_LIGHTING)||gDP.otherMode.depthSource!=G_ZS_PIXEL||
    !p.vertices||!p.verticesCount||p.verticesCount>65536U)return false;
 const float*projection=&gSP.matrix.projection[0][0],*m=&gSP.matrix.combined[0][0],*bank=&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0];
 for(unsigned i=0;i<16;++i)if(projection[i]!=(i%5==0?1.f:0.f)||!std::isfinite(m[i])||m[i]!=bank[i])return false;
 if(m[3]!=0||m[7]!=0||m[11]!=0||m[15]<=.00001f)return false;
 float w=m[15];
 if(gSP.matrix.billboard){
  if(!gSP.matrix.rmgxrDmaAnchorValid||!std::isfinite(gSP.matrix.rmgxrDmaAnchorW)||gSP.matrix.rmgxrDmaAnchorW<=0||gSP.matrix.rmgxrDmaAnchorZ!=0)return false;
  w+=gSP.matrix.rmgxrDmaAnchorW;
 }
 for(unsigned i=0;i<2;++i){const auto*tile=gSP.textureTile[i];if(tile&&tile->textureMode!=TEXTUREMODE_NORMAL)return false;}
 const unsigned count=p.elements?p.elementsCount:p.verticesCount;
 if(count<3||count>4096U||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return false;
 float x0=1e9f,y0=1e9f,x1=-1e9f,y1=-1e9f;
 for(unsigned i=0;i<count;++i){
  const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?unsigned(static_cast<const u8*>(p.elements)[i]):unsigned(static_cast<const u16*>(p.elements)[i]);
  if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
  if(v.modify||!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||v.z!=0||!std::isfinite(v.w)||
     std::abs(v.w-w)>std::max(1.f,std::abs(w))*.00001f||!std::isfinite(v.a)||v.a<0||v.a>1.01f)return false;
  const float x=v.x/w,y=v.y/w;if(std::abs(x)>2||std::abs(y)>2)return false;
  x0=std::min(x0,x);x1=std::max(x1,x);y0=std::min(y0,y);y1=std::max(y1,y);
 }
 return x1>x0&&y1>y0&&x0<1&&x1> -1&&y0<1&&y1> -1;
}

// A large early affine DMA canvas establishes a source-screen menu stage.
// Late captions/ordinary world geometry cannot establish it. Scope lasts only
// for the current source epoch and exact color target/raster dimensions.
template<typename Params> void ObserveDmaMenuCanvas(const Params&p,bool lle=false){
 if(gSharedPhase.world||gSharedPhase.geometry||lle||!gSP.texture.on||!DmaRasterUI(p)||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate)return;
 const unsigned n=p.elements?p.elementsCount:p.verticesCount;if(n!=6||!OrthoPanelVertices(p))return;
 float x0=1e9f,y0=1e9f,x1=-1e9f,y1=-1e9f;
 for(unsigned i=0;i<n;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?unsigned(static_cast<const u8*>(p.elements)[i]):unsigned(static_cast<const u16*>(p.elements)[i]);const auto&v=p.vertices[j];
  if(!std::isfinite(v.a)||v.a<.999f||v.a>1.001f)return;
  x0=std::min(x0,v.x/v.w);x1=std::max(x1,v.x/v.w);y0=std::min(y0,v.y/v.w);y1=std::max(y1,v.y/v.w);
 }
 if(x1-x0<1.95f||y1-y0<1.4f||y1-y0>2.01f||std::abs(x0+x1)>.02f||std::abs(y0+y1)>.02f)return;
 for(unsigned i=0;i<2;++i)if(!std::isfinite(gSP.viewport.vscale[i])||!std::isfinite(gSP.viewport.vtrans[i]))return;
 const float sx=gSP.viewport.vscale[0],sy=gSP.viewport.vscale[1],cx=gSP.viewport.vtrans[0],cy=gSP.viewport.vtrans[1];
 // Some affine DMA canvases use a square source viewport (e.g.320x320),
 // with shorter clip-space Y. Judge the resulting raster coverage rather than
 // insisting their viewport equal the later perspective menu's320x240.
 const float left=cx+x0*sx,right=cx+x1*sx,top=cy-y1*sy,bottom=cy-y0*sy;
 if(sx<=0||sy<=0||left< -1||right>VI.width+1.f||top< -1||bottom>VI.height+1.f||
    right-left<VI.width*.975f||bottom-top<VI.height*.7f||
    std::abs(left+right-VI.width)>2||std::abs(top+bottom-VI.height)>2)return;
 gSharedPhase.dmaMenuCanvas=true;gSharedPhase.dmaMenuScope=DmaMenuScope();gSharedPhase.dmaStageValid=false;
}
// Screen-aligned perspective DMA meshes following that canvas are presentation
// geometry. Keep their original screen projection and source Z on the shared
// HUD target, so text/backing/frame are co-located without flattening gameplay.
template<typename Params> bool DmaMenuStageUI(const Params&p){
 if(!SharedCandidate()||!gSharedPhase.dmaMenuCanvas||gSharedPhase.world||gSharedPhase.dmaMenuScope!=DmaMenuScope()||
    gSP.matrix.modelViewi>=32||!gSP.matrix.rmgxrDmaMatrix[gSP.matrix.modelViewi]||(gSP.changed&CHANGED_MATRIX)||
    !p.vertices||!p.verticesCount||p.verticesCount>65536U||
    two_d::TargetGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible)return false;
 const float*m=&gSP.matrix.combined[0][0],*projection=&gSP.matrix.projection[0][0],*bank=&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0];
 for(unsigned i=0;i<16;++i)if(!std::isfinite(m[i])||m[i]!=bank[i]||projection[i]!=(i%5==0?1.f:0.f))return false;
 bool axis=true;for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U})axis&=std::abs(m[i])<=.0001f;
 const bool seed=axis&&m[5]>0&&std::abs(m[11])>.00001f&&m[0]*m[11]<0&&m[15]>0&&
    m[10]/m[11]>=1&&m[10]/m[11]<=1.1f&&m[14]-m[10]/m[11]*m[15]<0;
 if(!gSharedPhase.dmaStageValid&&!seed)return false;
 if(gSharedPhase.dmaStageValid){
  const double a=gSharedPhase.dmaStageA,b=gSharedPhase.dmaStageB,step=(1+std::abs(a))/65536.;
  for(unsigned c=0;c<3;++c)if(std::abs(double(m[c*4+2])-a*m[c*4+3])>step+std::abs(m[c*4+3])*.0003)return false;
  if(std::abs(double(m[14])-a*m[15]-b)>step+.002*std::max(1.,std::abs(b))+.0003*std::abs(m[15]))return false;
 }
 for(unsigned i=0;i<2;++i)if(!std::isfinite(gSP.viewport.vscale[i])||!std::isfinite(gSP.viewport.vtrans[i]))return false;
 if(std::abs(gSP.viewport.vscale[0]-VI.width*.5f)>1||std::abs(gSP.viewport.vscale[1]-VI.height*.5f)>1||
    std::abs(gSP.viewport.vtrans[0]-VI.width*.5f)>1||std::abs(gSP.viewport.vtrans[1]-VI.height*.5f)>1)return false;
 const unsigned n=p.elements?p.elementsCount:p.verticesCount;
 if(n<3||n>4096U||n%3||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return false;
 for(unsigned i=0;i<n;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?unsigned(static_cast<const u8*>(p.elements)[i]):unsigned(static_cast<const u16*>(p.elements)[i]);if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
  if(v.modify||!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w)||v.w<=.00001f||!std::isfinite(v.a)||v.a<0||v.a>1.001f||std::abs(v.z/v.w)>1.001f)return false;
 }
 if(!gSharedPhase.dmaStageValid){gSharedPhase.dmaStageA=double(m[10])/m[11];gSharedPhase.dmaStageB=m[14]-gSharedPhase.dmaStageA*m[15];gSharedPhase.dmaStageValid=true;}
 return true;
}

// Late pixel-mapped meshes may carry a translated homogeneous UI camera.
// This proof is local to HUD routing; do not broaden the sky/world PixelUI gate.
template<typename Params> bool ShiftedPixelMeshUI(const Params&p){
 if(!SharedCandidate()||!gSharedPhase.world||!GenericUiTarget()||gDP.otherMode.depthSource!=G_ZS_PIXEL||
    (gSP.geometryMode&(G_LIGHTING|G_FOG))||!p.vertices||!p.verticesCount||p.verticesCount>65536U)return false;
 const float*m=&gSP.matrix.projection[0][0];for(unsigned i=0;i<16;++i)if(!std::isfinite(m[i]))return false;
 if(m[15]<=1e-6f||m[0]<=0||m[5]>=0||std::abs(m[12]/m[15])>2||std::abs(m[13]/m[15])>2)return false;
 float normalized[16];for(unsigned i=0;i<16;++i)normalized[i]=m[i]/m[15];normalized[12]=normalized[13]=0;
 if(!two_d::PixelOrtho(normalized,VI.width,VI.height))return false;
 const unsigned count=p.elements?p.elementsCount:p.verticesCount;
 if(count<3||count>4096U||count%3||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return false;
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return false;
 float x0=1e9f,y0=1e9f,x1=-1e9f,y1=-1e9f;
 for(unsigned i=0;i<count;++i){
  const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?unsigned(static_cast<const u8*>(p.elements)[i]):unsigned(static_cast<const u16*>(p.elements)[i]);
  if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
  if(v.modify||(!std::isfinite(v.a)||v.a<0||v.a>1.01f)||!std::isfinite(v.w)||std::abs(v.w-m[15])>m[15]*.00001f)return false;
  const float x=v.x/v.w,y=v.y/v.w,z=v.z/v.w;
  if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||std::abs(x)>1.1f||std::abs(y)>1.1f||std::abs(z)>1.001f)return false;
  x0=std::min(x0,x);x1=std::max(x1,x);y0=std::min(y0,y);y1=std::max(y1,y);
 }
 return x1>x0&&y1>y0;
}

// Accumulate only proved, opaque pixel-camera screen panels before world.
// Their following depthless sprites share the established screen composition.
template<typename Params> void ObservePixelHudCanvas(const Params&p){
 if(!SharedCandidate()||gSharedPhase.world||gSharedPhase.background||!PixelUI()||!GenericUiTarget()||
    !gSP.texture.on||gDP.otherMode.depthSource!=G_ZS_PIXEL||(gSP.geometryMode&(G_LIGHTING|G_FOG))||!OrthoPanelVertices(p,1.1f))return;
 for(unsigned axis=0;axis<2;++axis){const float half=(axis?float(two_d::LogicalHeight(VI.height)):float(VI.width))*.5f;
  if(!std::isfinite(gSP.viewport.vscale[axis])||!std::isfinite(gSP.viewport.vtrans[axis])||std::abs(gSP.viewport.vscale[axis]-half)>1||std::abs(gSP.viewport.vtrans[axis]-half)>1)return;
 }
 float l=1e9f,t=1e9f,r=-1e9f,b=-1e9f;
 for(unsigned i=0;i<6;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?unsigned(static_cast<const u8*>(p.elements)[i]):unsigned(static_cast<const u16*>(p.elements)[i]);const auto&v=p.vertices[j];
  if(v.a<.999f||std::abs(v.w-1)>.00001f||std::abs(v.z)>.00001f)return;
  const float x=v.x*gSP.viewport.vscale[0]+gSP.viewport.vtrans[0],y=gSP.viewport.vtrans[1]-v.y*gSP.viewport.vscale[1];
  l=std::min(l,x);r=std::max(r,x);t=std::min(t,y);b=std::max(b,y);
 }
 AccumulateScreenCanvas(l,t,r,b);
}

// Depthless screen quads deliberately bypassing the source near plane cannot
// be recovered as ordinary scene geometry. Preserve their authored XY on HUD.
// Ordinary in-frustum billboards and variable-depth models fail this proof.
template<typename Params> bool NearClippedPlaneUI(const Params&p){
 if(!SharedCandidate()||!GenericUiTarget()||!p.vertices||!p.verticesCount||!gSP.texture.on||
    (gSP.geometryMode&(G_ZBUFFER|G_LIGHTING|G_FOG))||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||gDP.otherMode.depthSource!=G_ZS_PIXEL)return false;
 const unsigned n=p.elements?p.elementsCount:p.verticesCount;if(n!=6||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return false;
 const float*projection=&gSP.matrix.projection[0][0];for(unsigned i=0;i<16;++i)if(!std::isfinite(projection[i]))return false;
 for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,12U,13U,15U})if(std::abs(projection[i])>.0001f)return false;
 if(projection[0]<=0||std::abs(projection[5])<.01f||std::abs(std::abs(projection[11])-1)>.0001f||projection[14]>=0)return false;
 for(unsigned i=0;i<2;++i)if(gSP.textureTile[i]&&gSP.textureTile[i]->textureMode!=TEXTUREMODE_NORMAL)return false;
 float w=0,z=0,x0=1e30f,y0=1e30f,x1=-1e30f,y1=-1e30f;std::array<std::array<float,2>,6>points{};
 for(unsigned i=0;i<n;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?unsigned(static_cast<const u8*>(p.elements)[i]):unsigned(static_cast<const u16*>(p.elements)[i]);if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
  if(v.modify||!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w)||v.w<=0||v.z/v.w>=-1.001f)return false;
  if(i==0){w=v.w;z=v.z;}else if(std::abs(w-v.w)>w*.00001f||std::abs(z-v.z)>w*.00001f)return false;
  const float x=v.x/v.w,y=v.y/v.w;if(std::abs(x)>1.25f||std::abs(y)>1.25f)return false;points[i]={x,y};x0=std::min(x0,x);x1=std::max(x1,x);y0=std::min(y0,y);y1=std::max(y1,y);
 }
 if(x1-x0<.0001f||y1-y0<.0001f)return false;
 // Two triangles must form one convex four-corner plane. HUD fills can have
 // sloping ends; an axis-aligned bounding-box test splits them from the frame.
 std::array<std::array<float,2>,4>unique{};unsigned count=0,ids[6]{};
 for(unsigned i=0;i<6;++i){unsigned j=0;for(;j<count;++j)if(std::abs(points[i][0]-unique[j][0])<.00001f&&std::abs(points[i][1]-unique[j][1])<.00001f)break;
  if(j==count){if(count==4)return false;unique[count++]=points[i];}ids[i]=j;
 }
 if(count!=4)return false;
 unsigned masks[2]{};for(unsigned t=0;t<2;++t){for(unsigned i=0;i<3;++i)masks[t]|=1U<<ids[t*3+i];unsigned bits=0;for(unsigned j=0;j<4;++j)bits+=(masks[t]>>j)&1U;if(bits!=3)return false;}
 unsigned shared[2]{},exclusive[2]{},sharedCount=0;
 for(unsigned j=0;j<4;++j){const unsigned bit=1U<<j;if((masks[0]&bit)&&(masks[1]&bit)){if(sharedCount==2)return false;shared[sharedCount++]=j;}else exclusive[(masks[0]&bit)?0:1]=j;}
 if(sharedCount!=2)return false;
 const unsigned boundary[]{shared[0],exclusive[0],shared[1],exclusive[1]};float sign=0;
 for(unsigned j=0;j<4;++j){const auto&a=unique[boundary[j]],&b=unique[boundary[(j+1)%4]],&c=unique[boundary[(j+2)%4]];
  const float cross=(b[0]-a[0])*(c[1]-b[1])-(b[1]-a[1])*(c[0]-b[0]);if(std::abs(cross)<1e-9f||(j&&cross*sign<=0))return false;sign=cross;
 }
 return true;
}
// A late pixel-scale orthographic camera can draw an unlit miniature map
// through a small off-centre scissor while keeping the full source viewport.
// Its already transformed source coordinates belong to the same HUD as its frame.
// A quarter-raster tactical map can use world-map XY units, zoom/shear and
// a rotating planar marker model. The private corner scissor and zero source
// depth distinguish it from a miniature depth-bearing 3D camera.
inline bool PlanarMiniMapCamera(bool rasterFill){
 const bool menu=RasterMenuPrefix();
 const bool fill=menu&&rasterFill&&gDP.otherMode.cycleType==G_CYC_FILL;
 const bool target=fill?two_d::TargetGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,0,bool(gDP.otherMode.depthCompare),bool(gDP.otherMode.depthUpdate)})==two_d::UiGate::Eligible:GenericUiTarget();
 if(!SharedCandidate()||(!gSharedPhase.world&&!menu)||!target||gSP.matrix.modelViewi>=32||gSP.matrix.rmgxrForcedCombined||gSP.matrix.rmgxrDmaMatrix[gSP.matrix.modelViewi]||
    gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||gDP.otherMode.depthSource!=G_ZS_PIXEL||(gSP.geometryMode&(G_ZBUFFER|G_LIGHTING|G_FOG)))return false;
 const float w=VI.width,h=two_d::LogicalHeight(VI.height),l=gDP.scissor.ulx,t=gDP.scissor.uly,r=gDP.scissor.lrx,b=gDP.scissor.lry;
 for(float f:{w,h,l,t,r,b})if(!std::isfinite(f))return false;
 if(w<64||h<64||l<0||t<0||r>w||b>h||r-l<16||b-t<16)return false;
 if(menu){if(l<1||t<1||r>w-1||b>h-1||(!fill&&(r-l>w*.9f||b-t>h*.8f)))return false;}
 else if(r-l>w*.5f||b-t>h*.5f||(l<w*.5f-1&&r>w*.5f+1)||(t<h*.5f-1&&b>h*.5f+1))return false;
 for(unsigned a=0;a<2;++a){const float half=(a?h:w)*.5f;if(!std::isfinite(gSP.viewport.vscale[a])||!std::isfinite(gSP.viewport.vtrans[a])||std::abs(gSP.viewport.vscale[a]-half)>1||std::abs(gSP.viewport.vtrans[a]-half)>1)return false;}
 const float*p=&gSP.matrix.projection[0][0],*m=&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0];
 for(unsigned i=0;i<16;++i)if(!std::isfinite(p[i])||!std::isfinite(m[i]))return false;
 for(unsigned i:{2U,3U,6U,7U,8U,9U,11U,14U})if(std::abs(p[i])>1e-6f||std::abs(m[i])>1e-6f)return false;
 if(std::abs(p[15]-1)>1e-6f||std::abs(p[10]+1)>.001f||std::abs(m[10]-1)>1e-6f||std::abs(m[15]-1)>1e-6f)return false;
 const float nx=std::hypot(p[0],p[4]),ny=std::hypot(p[1],p[5]),det=p[0]*p[5]-p[1]*p[4];
 if(nx<1e-8f||ny<1e-8f||nx*w>2.1f||ny*h>2.1f||std::abs(det)<nx*ny*.1f)return false;
 if(std::abs(m[0]-m[5])>.0001f||std::abs(m[1]+m[4])>.0001f||std::abs(m[0]*m[0]+m[1]*m[1]-1)>.01f)return false;
 camera::Matrix projection,model;std::copy_n(p,16,projection.begin());std::copy_n(m,16,model.begin());const auto expected=camera::Multiply(projection,model);
 for(unsigned i=0;i<16;++i)if(!std::isfinite((&gSP.matrix.combined[0][0])[i])||std::abs(expected[i]-(&gSP.matrix.combined[0][0])[i])>.0001f)return false;
 return true;
}
template<typename Params>bool PlanarMiniMapUI(const Params&p,bool lle=false){
 if(lle||!p.vertices||!PlanarMiniMapCamera())return false;const unsigned n=p.elements?p.elementsCount:p.verticesCount;
 if(n<3||n>4096||n%3||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return false;
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return false;
 for(unsigned i=0;i<n;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
  for(float f:{v.x,v.y,v.z,v.w,v.a})if(!std::isfinite(f))return false;
  if(v.modify||std::abs(v.z)>1e-5f||std::abs(v.w-1)>1e-5f||v.a<0||v.a>1.001f)return false;
 }
 return true;
}
template<typename Params> bool LocalAffineMapUI(const Params&p,bool lle=false){
 if(lle||!SharedCandidate()||!gSharedPhase.world||!GenericUiTarget()||!p.vertices||!p.verticesCount||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||(gSP.geometryMode&(G_ZBUFFER|G_LIGHTING|G_FOG)))return false;
 const float width=VI.width,height=two_d::LogicalHeight(VI.height),l=gDP.scissor.ulx,t=gDP.scissor.uly,r=gDP.scissor.lrx,b=gDP.scissor.lry;
 for(float v:{width,height,l,t,r,b})if(!std::isfinite(v))return false;
 if(width<64||height<64||l<0||t<0||r>width||b>height||r-l<16||b-t<16||r-l>width/3||b-t>height*.4f||(std::abs((l+r)*.5f-width*.5f)<width*.1f&&std::abs((t+b)*.5f-height*.5f)<height*.1f))return false;
 for(unsigned axis=0;axis<2;++axis){const float half=(axis?height:width)*.5f;if(!std::isfinite(gSP.viewport.vscale[axis])||!std::isfinite(gSP.viewport.vtrans[axis])||std::abs(gSP.viewport.vscale[axis]-half)>1||std::abs(gSP.viewport.vtrans[axis]-half)>1)return false;}
 const float*m=&gSP.matrix.projection[0][0];for(unsigned i=0;i<16;++i)if(!std::isfinite(m[i]))return false;
 if(std::abs(m[3])+std::abs(m[7])+std::abs(m[11])>1e-6f||std::abs(m[15]-1)>.0001f)return false;
 float norm[3]{};for(unsigned row=0;row<3;++row)norm[row]=std::sqrt(m[row]*m[row]+m[row+4]*m[row+4]+m[row+8]*m[row+8]);
 if(std::abs(norm[0]*width-2)>.04f||std::abs(norm[1]*height-2)>.04f||norm[2]<1e-7f)return false;
 for(unsigned a=0;a<3;++a)for(unsigned c=a+1;c<3;++c)if(std::abs(m[a]*m[c]+m[a+4]*m[c+4]+m[a+8]*m[c+8])>norm[a]*norm[c]*.003f)return false;
 for(unsigned tile=0;tile<2;++tile)if(gSP.textureTile[tile]&&gSP.textureTile[tile]->textureMode!=TEXTUREMODE_NORMAL)return false;
 const unsigned count=p.elements?p.elementsCount:p.verticesCount;if(count<3||count>4096||count%3||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return false;
 for(unsigned i=0;i<count;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];if(v.modify||!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w)||std::abs(v.w-1)>.0001f||!std::isfinite(v.a)||v.a<0||v.a>1)return false;}
 return true;
}
// A camera-aligned, depthless radial instrument is authored as a fan around
// its own translated model origin. Keep its original clip XY on the HUD just
// like the raster frame around it; world-facing/depth-tested meshes fail proof.
template<typename Params> bool CameraInstrumentFanUI(const Params&p){
 if(!SharedCandidate()||!gSharedPhase.world||!GenericUiTarget()||!gSP.texture.on||
    gDP.otherMode.depthSource!=G_ZS_PIXEL||(gSP.geometryMode&(G_LIGHTING|G_FOG))||
    !p.vertices||!p.verticesCount||gSP.matrix.modelViewi>=32)return false;
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return false;
 const float*projection=&gSP.matrix.projection[0][0],*model=&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0];
 for(unsigned i=0;i<16;++i)if(!std::isfinite(projection[i])||!std::isfinite(model[i]))return false;
 for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,12U,13U,15U})if(std::abs(projection[i])>.00001f)return false;
 if(projection[0]<=0||projection[5]<=0||std::abs(std::abs(projection[11])-1)>.00001f||
    projection[10]*projection[11]<=1||projection[14]>=0)return false;
 for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,11U})if(std::abs(model[i])>.00001f)return false;
 if(model[0]<=0||model[5]<=0||model[10]<=0||std::abs(model[15]-1)>.00001f||
    std::abs(model[0]-model[5])>model[0]*.001f)return false;
 const float w=model[14]*projection[11],z=model[14]*projection[10]+projection[14];
 if(w<=.00001f||std::abs(z/w)>1)return false;
 for(unsigned axis=0;axis<2;++axis){const float s=gSP.viewport.vscale[axis],c=gSP.viewport.vtrans[axis],extent=axis?float(two_d::LogicalHeight(VI.height)):float(VI.width);
  if(!std::isfinite(s)||!std::isfinite(c)||s<=0||std::abs(s-c)>1||std::abs(2*s-extent)>extent/16.f)return false;
 }
 // Clipped sweep sectors can have fewer vertices and an interior rim. They
 // must continue a full radial instrument proved in this same source frame,
 // target and unchanged camera/model, rather than seed a new HUD surface.
 bool continuation=gSharedPhase.instrumentScope==DmaMenuScope()&&gSharedPhase.instrumentRadius>0;
 for(unsigned i=0;i<16&&continuation;++i)continuation=projection[i]==gSharedPhase.instrumentProjection[i]&&model[i]==gSharedPhase.instrumentModel[i];
 const unsigned n=p.elements?p.elementsCount:p.verticesCount;
 if(n<(continuation?3U:9U)||n>192||n%3||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return false;
 const auto index=[&](unsigned i){return !p.elements?i:unsigned(p.elementsType)==0x1401U?unsigned(static_cast<const u8*>(p.elements)[i]):unsigned(static_cast<const u16*>(p.elements)[i]);};
 if(index(0)>=p.verticesCount)return false;
 const auto&origin=p.vertices[index(0)];const float cx=origin.x,cy=origin.y;
 if(std::abs(std::abs(cx)-std::abs(model[12]*projection[0]))>w*.00001f||
    std::abs(std::abs(cy)-std::abs(model[13]*projection[5]))>w*.00001f)return false;
 float radius=0,left=1e9f,top=1e9f,right=-1e9f,bottom=-1e9f;
 for(unsigned i=0;i<n;++i){const unsigned j=index(i);if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
  for(float f:{v.x,v.y,v.z,v.w,v.a})if(!std::isfinite(f))return false;
  if(v.modify||v.a<0||v.a>1||std::abs(v.w-w)>w*.00001f||std::abs(v.z-z)>w*.00001f||std::abs(v.x/w)>1||std::abs(v.y/w)>1)return false;
  const float dx=(v.x-cx)/(projection[0]*model[0]),dy=(v.y-cy)/(projection[5]*model[5]),r=dx*dx+dy*dy;
  if(i%3==0){if(r>.001f)return false;}else{if(!radius)radius=r;if(r<=.001f||(continuation?r>gSharedPhase.instrumentRadius*1.01f:std::abs(r-radius)>radius*.01f))return false;}
  left=std::min(left,v.x/w);right=std::max(right,v.x/w);top=std::min(top,v.y/w);bottom=std::max(bottom,v.y/w);
  if(i%3==2){const auto&a=p.vertices[index(i-1)];if(std::abs((a.x-cx)*(v.y-cy)-(a.y-cy)*(v.x-cx))<w*w*.000001f)return false;}
 }
 if(!(right>left&&bottom>top&&right-left<=.5f&&bottom-top<=.5f))return false;
 if(!continuation){gSharedPhase.instrumentScope=DmaMenuScope();gSharedPhase.instrumentRadius=radius;
  std::copy(projection,projection+16,gSharedPhase.instrumentProjection.begin());std::copy(model,model+16,gSharedPhase.instrumentModel.begin());}
 return true;
}

// Late image pieces at the exact proved original pixel-background plane
// continue that image, rather than jumping to the independent HUD surface.
template<typename Params> bool PixelImageSceneLayer(const Params&p){
 if(!SharedCandidate()||!gSharedPhase.world||gSharedPhase.pixelImageScope!=DmaMenuScope()||!GenericUiTarget()||
    !gSP.texture.on||(gSP.geometryMode&(G_LIGHTING|G_FOG))||!p.vertices)return false;
 const float*projection=&gSP.matrix.projection[0][0];for(unsigned i=0;i<16;++i)if(projection[i]!=gSharedPhase.pixelImageProjection[i])return false;
 if(!OrthoPanelVertices(p,8.f))return false;
 const unsigned n=p.elements?p.elementsCount:p.verticesCount;
 for(unsigned i=0;i<n;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?unsigned(static_cast<const u8*>(p.elements)[i]):unsigned(static_cast<const u16*>(p.elements)[i]);
  const auto&v=p.vertices[j];
  const bool nearIntensity=(gDP.textureImage.format==G_IM_FMT_I||gDP.textureImage.format==G_IM_FMT_IA)&&std::abs(v.z)<=.01f;
  if(std::abs(v.w-1)>.00001f||(!nearIntensity&&std::abs(v.z-gSharedPhase.pixelImageDepth)>.00001f))return false;}
 return true;
}
// A depth-ordered lit model can use half-resolution authored pixel units on
// a complete raster menu. Preserve its source screen placement and model Z.
template<typename Params> bool HalfPixelCanvasModelUI(const Params&p){
 if(!SharedCandidate()||gSharedPhase.world||!gSharedPhase.background||VI.width<128||VI.height<128||VI.width%2||VI.height%2||
    !gDP.otherMode.depthCompare||!gDP.otherMode.depthUpdate||gDP.otherMode.depthSource!=G_ZS_PIXEL||
    !(gSP.geometryMode&G_LIGHTING)||(gSP.geometryMode&G_FOG)||!p.vertices||!p.verticesCount)return false;
 if(two_d::TargetGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible||
    !two_d::PixelOrtho(&gSP.matrix.projection[0][0],VI.width/2,VI.height/2))return false;
 if(gDP.scissor.ulx!=0||gDP.scissor.uly!=0||std::abs(gDP.scissor.lrx-float(VI.width))>1||std::abs(gDP.scissor.lry-float(two_d::LogicalHeight(VI.height)))>1)return false;
 for(unsigned axis=0;axis<2;++axis){const float half=(axis?float(two_d::LogicalHeight(VI.height)):float(VI.width))*.5f;
  if(!std::isfinite(gSP.viewport.vscale[axis])||!std::isfinite(gSP.viewport.vtrans[axis])||std::abs(gSP.viewport.vscale[axis]-half)>1||std::abs(gSP.viewport.vtrans[axis]-half)>1)return false;}
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return false;
 const unsigned n=p.elements?p.elementsCount:p.verticesCount;if(n<3||n>4096||n%3||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return false;
 for(unsigned i=0;i<n;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?unsigned(static_cast<const u8*>(p.elements)[i]):unsigned(static_cast<const u16*>(p.elements)[i]);if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
  for(float f:{v.x,v.y,v.z,v.w,v.a})if(!std::isfinite(f))return false;
  if(v.modify||v.a<0||v.a>1||std::abs(v.w-1)>.00001f||std::abs(v.x)>1.001f||std::abs(v.y)>1.001f||std::abs(v.z)>1.001f)return false;}
 return true;
}
// Shade-only translucent geometry at the untransformed source camera plane
// is an authored screen mask. Keep its vertex-alpha gradient over both eyes.
template<typename Params> bool CameraShadeMask(const Params&p){
 if(!SharedCandidate()||!gSharedPhase.world||!GenericUiTarget()||!gradient::ShadeOnly(gDP.combine.mux)||
    gDP.otherMode.depthSource!=G_ZS_PIXEL||(gSP.geometryMode&(G_LIGHTING|G_FOG))||!p.vertices||gSP.matrix.modelViewi>=32)return false;
 const float*projection=&gSP.matrix.projection[0][0],*model=&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0];
 for(unsigned i=0;i<16;++i)if(!std::isfinite(projection[i])||!std::isfinite(model[i]))return false;
 for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,12U,13U})if(std::abs(projection[i])>.00001f)return false;
 if(projection[0]<=0||projection[5]<=0||projection[11]>=0||projection[15]<=0||projection[14]<=0||std::abs(projection[14]/projection[15])>1)return false;
 for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,11U,12U,13U,14U})if(std::abs(model[i])>.00001f)return false;
 if(model[0]<=0||std::abs(model[0]-model[5])>.00001f||std::abs(model[0]-model[10])>.00001f||std::abs(model[15]-1)>.00001f)return false;
 const unsigned n=p.elements?p.elementsCount:p.verticesCount;if(n<3||n>96||n%3||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return false;
 bool translucent=false;
 for(unsigned i=0;i<n;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?unsigned(static_cast<const u8*>(p.elements)[i]):unsigned(static_cast<const u16*>(p.elements)[i]);if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
  for(float f:{v.x,v.y,v.z,v.w,v.a})if(!std::isfinite(f))return false;
  if(v.modify||v.a<0||v.a>1||std::abs(v.w-projection[15])>projection[15]*.00001f||std::abs(v.z-projection[14])>projection[15]*.00001f||std::abs(v.x/v.w)>1.1f||std::abs(v.y/v.w)>1.1f)return false;
  translucent|=v.a<.999f;}
 return translucent;
}

template<class Params>inline bool ObserveOrthographicWorld(const Params&p,bool lle){
 auto&bank=gSharedPhase.orthographicWorld;bank.shadow=bank.decal=false;
 if(!lle&&!p.rmgxrScreenSpace&&p.rmgxrRoute!=2&&gSP.matrix.modelViewi<32&&!gSP.matrix.rmgxrForcedCombined&&bank.Matches(&gSP.matrix.projection[0][0],gDP.colorImage.address)&&gDP.otherMode.depthCompare&&!gDP.otherMode.depthUpdate&&gSP.texture.on&&gDP.otherMode.depthSource==G_ZS_PIXEL)
  bank.ProjectShadow(p,&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0]);
 const bool ordinaryTiles=(!gSP.textureTile[0]||gSP.textureTile[0]->textureMode==TEXTUREMODE_NORMAL)&&(!gSP.textureTile[1]||gSP.textureTile[1]->textureMode==TEXTUREMODE_NORMAL);
 if(ordinaryTiles&&!lle&&!p.rmgxrScreenSpace&&p.rmgxrRoute!=2&&gSP.matrix.modelViewi<32&&!gSP.matrix.rmgxrForcedCombined&&bank.Matches(&gSP.matrix.projection[0][0],gDP.colorImage.address)&&gDP.otherMode.depthCompare&&gDP.otherMode.depthUpdate&&gSP.texture.on&&gDP.otherMode.depthSource==G_ZS_PIXEL)
  bank.ProjectShadow(p,&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0],true);
 if(ordinaryTiles&&!lle&&!p.rmgxrScreenSpace&&p.rmgxrRoute!=2&&!gSP.matrix.rmgxrForcedCombined&&bank.Matches(&gSP.matrix.projection[0][0],gDP.colorImage.address)&&!gDP.otherMode.depthCompare&&!gDP.otherMode.depthUpdate&&gSP.texture.on&&gDP.otherMode.depthSource==G_ZS_PIXEL)
  bank.ProjectParallelOverlay(p);
 if(!SharedCandidate()||lle||p.rmgxrScreenSpace||p.rmgxrRoute==2||!p.vertices||!p.verticesCount||gSP.matrix.modelViewi>=32||gSP.matrix.rmgxrForcedCombined||gDP.colorImage.width!=VI.width||gDP.colorImage.address==gDP.depthImageAddress||!gDP.otherMode.depthCompare||!gDP.otherMode.depthUpdate||!(gSP.geometryMode&G_ZBUFFER))return false;
 for(unsigned a=0;a<2;++a){const float half=(a?two_d::LogicalHeight(VI.height):VI.width)*.5f;if(std::abs(gSP.viewport.vscale[a]-half)>1||std::abs(gSP.viewport.vtrans[a]-half)>1)return false;}
 auto&scene=gSharedPhase.orthographicWorld;const float*m=&gSP.matrix.projection[0][0];
 if(!scene.Matches(m,gDP.colorImage.address)&&!scene.Seed(m,&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0],gDP.colorImage.address))return false;
 scene.ObserveGround(p);gSharedPhase.World();gSharedPhase.depthWorld=true;return true;
}
// Camera-facing, depth-free vector overlays can be emitted before world geometry.
// Their encoded model W is not a world distance. Keep the source clip placement
// in the transparent UI layer rather than letting later eye geometry bury it.
// Depth-free primitive-colour indicators may use a translated presentation
// lens with a rotating in-plane model. Preserve their source placement on HUD;
// the retained texture enable/shade alpha are unused by the live equation.
template<typename Params> bool TranslatedVectorHud(const Params&p,bool lle=false){
 if(!SharedCandidate()||lle||!gSharedPhase.world||p.rmgxrScreenSpace||p.rmgxrRoute==2||!GenericUiTarget()||!p.vertices||!p.verticesCount||
    gSP.matrix.modelViewi>=32||gSP.matrix.rmgxrForcedCombined||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||
    gDP.otherMode.depthSource!=G_ZS_PIXEL||gDP.otherMode.cycleType!=G_CYC_1CYCLE||(gSP.geometryMode&(G_LIGHTING|G_FOG)))return false;
 const auto&c=gDP.combine;if(c.mRGB1!=31||c.aRGB1!=3||c.mA1!=7||c.aA1!=3)return false;
 for(float value:{gDP.primColor.r,gDP.primColor.g,gDP.primColor.b,gDP.primColor.a})if(!std::isfinite(value)||value<0||value>1)return false;
 if(gDP.primColor.a<=0)return false;
 const float*projection=&gSP.matrix.projection[0][0],*model=&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0];
 for(unsigned i=0;i<16;++i)if(!std::isfinite(projection[i])||!std::isfinite(model[i]))return false;
 for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,12U,13U})if(std::abs(projection[i])>1e-5f)return false;
 if(projection[0]<=0||projection[5]<=0||projection[10]>=-1||std::abs(projection[11]+1)>1e-5f||projection[15]<1||projection[14]<=0||projection[14]>=projection[15])return false;
 for(unsigned i:{2U,3U,6U,7U,8U,9U,11U,14U})if(std::abs(model[i])>1e-5f)return false;
 if(std::abs(model[15]-1)>1e-5f||std::abs(model[10]-1)>1e-5f||std::abs(model[0]-model[5])>1e-5f||std::abs(model[1]+model[4])>1e-5f)return false;
 if(std::abs(model[0]*model[0]+model[1]*model[1]-1)>.01f)return false;
 const unsigned count=p.elements?p.elementsCount:p.verticesCount;if(count<3||count>96||count%3)return false;
 if(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U)return false;
 float l=2,t=2,r=-2,b=-2;
 for(unsigned i=0;i<count;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
  if(v.modify||!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w)||std::abs(v.w-projection[15])>projection[15]*1e-5f||std::abs(v.z-projection[14])>projection[15]*1e-5f)return false;
  const float x=v.x/v.w,y=v.y/v.w;l=std::min(l,x);r=std::max(r,x);t=std::min(t,y);b=std::max(b,y);
 }
 return l>=-1&&r<=1&&t>=-1&&b<=1&&r>l&&b>t&&r-l<=.2f&&b-t<=.2f;
}

template<typename Params> bool EncodedVectorUI(const Params& p,bool lle=false){
    if(!SharedCandidate()||lle||p.rmgxrScreenSpace||p.rmgxrRoute==2||
       !GenericUiTarget()||gSP.texture.on||gSP.matrix.modelViewi>=32||gSP.matrix.rmgxrForcedCombined||
       gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||gDP.otherMode.depthSource!=G_ZS_PIXEL||
       gDP.otherMode.cycleType>G_CYC_2CYCLE||(gSP.geometryMode&(G_LIGHTING|G_FOG))||!p.vertices||!p.verticesCount)return false;
    const float*m=&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0];
    if(!encoded_raster::Camera(&gSP.matrix.projection[0][0],m))return false;
    // Permit in-plane rotation, but no tilted/flattened world surface or skew.
    for(unsigned i:{2U,6U,8U,9U})if(std::abs(m[i])>1e-5f)return false;
    if(std::abs(m[10]-1)>1e-5f||std::abs(m[0]-m[5])>1e-5f||std::abs(m[1]+m[4])>1e-5f)return false;
    const float scale2=m[0]*m[0]+m[1]*m[1];if(!(scale2>1e-8f&&scale2<1))return false;
    const unsigned count=p.elements?p.elementsCount:p.verticesCount;if(count<3||count>4096)return false;
    float loX=1e9f,loY=1e9f,hiX=-1e9f,hiY=-1e9f,w0=0,z0=0;
    for(unsigned i=0;i<count;++i){
        unsigned j=i;
        if(p.elements){if(unsigned(p.elementsType)==0x1403)j=static_cast<const u16*>(p.elements)[i];
            else if(unsigned(p.elementsType)==0x1401)j=static_cast<const u8*>(p.elements)[i];else return false;}
        if(j>=p.verticesCount)return false;
        const auto&v=p.vertices[j];if(v.modify||!std::isfinite(v.w)||!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||v.w<=0)return false;
        if(!i){w0=v.w;z0=v.z;}
        if(std::abs(v.w-w0)>w0*1e-5f||std::abs(v.z-z0)>w0*1e-5f)return false;
        if(v.z<=0||v.z>=v.w)return false;
        const float x=v.x/v.w,y=v.y/v.w;loX=std::min(loX,x);hiX=std::max(hiX,x);loY=std::min(loY,y);hiY=std::max(hiY,y);
    }
    return loX>=-1&&hiX<=1&&loY>=-1&&hiY<=1&&hiX>loX&&hiY>loY&&hiX-loX<=.6f&&hiY-loY<=.6f;
}
template<typename Params> bool ReliefPanelUI(const Params&p,bool lle=false){
 if(!SharedCandidate()||lle||p.rmgxrScreenSpace||p.rmgxrRoute==2||
    two_d::TargetGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible||!gSP.texture.on||
    gSP.matrix.modelViewi>=32||gSP.matrix.rmgxrForcedCombined||!gDP.otherMode.depthCompare||!gDP.otherMode.depthUpdate||
    gDP.otherMode.depthSource!=G_ZS_PIXEL||gDP.otherMode.cycleType>G_CYC_2CYCLE||!p.vertices||!p.verticesCount)return false;
 const float*projection=&gSP.matrix.projection[0][0],*model=&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0];
 if(!relief_panel::Camera(projection,model))return false;
 const float width=VI.width,height=two_d::LogicalHeight(VI.height);
 for(unsigned a=0;a<2;++a){const float half=(a?height:width)*.5f;if(half<32||std::abs(gSP.viewport.vscale[a]-half)>1||std::abs(gSP.viewport.vtrans[a]-half)>1)return false;}
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return false;
 const unsigned count=p.elements?p.elementsCount:p.verticesCount;if(count<3||count>4096||count%3)return false;
 float x0=1e9f,y0=1e9f,x1=-1e9f,y1=-1e9f,w0=1e9f,w1=0;
 for(unsigned i=0;i<count;++i){unsigned j=i;if(p.elements){if(unsigned(p.elementsType)==0x1403)j=static_cast<const u16*>(p.elements)[i];else if(unsigned(p.elementsType)==0x1401)j=static_cast<const u8*>(p.elements)[i];else return false;}
  if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
  if(v.modify||!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w)||v.w<=0||v.z<0||v.z>=v.w)return false;
  const float x=v.x/v.w,y=v.y/v.w;x0=std::min(x0,x);x1=std::max(x1,x);y0=std::min(y0,y);y1=std::max(y1,y);w0=std::min(w0,v.w);w1=std::max(w1,v.w);
 }
 if(x0< -1.05f||x1>1.05f||y0< -1.05f||y1>1.05f||w1>w0*1.15f||x1-x0>1.5f||y1-y0>.4f)return false;
 auto&panel=gSharedPhase.reliefPanel;
 // Only a broad, shallow button body establishes the family. Tiny end caps,
 // highlights and seams may continue the very same model in this source epoch.
 if(!panel.Matches(gDP.colorImage.address,projection,model)){
  if(x1-x0<.2f||y1<y0||(x1-x0)*width<(y1-y0)*height*2)return false;
  panel.Seed(gDP.colorImage.address,projection,model);
 }
 return true;
}
// Glyphs can retain depth bits from the 3D panel pass. A proved current-source
// relief stage supplies their UI context; retain their own depth/blend state.
inline bool ReliefPanelGlyphUI(float x0,float y0,float x1,float y1,bool feedback){
 const auto&panel=gSharedPhase.reliefPanel;
 if(!SharedCandidate()||!panel.ready||feedback||panel.target!=gDP.colorImage.address||
    !std::equal(panel.projection.begin(),panel.projection.end(),&gSP.matrix.projection[0][0])||
    two_d::TargetGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible)return false;
 const auto*tile=gSP.textureTile[0];if(!tile||(tile->format!=G_IM_FMT_I&&tile->format!=G_IM_FMT_IA))return false;
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return false;
 for(float v:{x0,y0,x1,y1})if(!std::isfinite(v))return false;
 return x0>=0&&y0>=0&&x1>x0&&y1>y0&&x1<=VI.width&&y1<=two_d::LogicalHeight(VI.height)&&x1-x0<=VI.width/8.f&&y1-y0<=two_d::LogicalHeight(VI.height)/8.f;
}
// Compact edge instruments in an affine homogeneous model bank can live wholly
// beyond the source near plane. Native world unprojection is undefined there;
// preserve the original depth-clamped source model on its UI surface instead.
template<typename Params> bool ClampedNearModelUI(const Params&p,bool lle=false){
 if(!SharedCandidate()||lle||p.rmgxrScreenSpace||p.rmgxrRoute==2||!gSharedPhase.world||!gSP.texture.on||
    gSP.matrix.modelViewi>=32||gSP.matrix.rmgxrForcedCombined||gDP.otherMode.depthSource!=G_ZS_PIXEL||!gDP.otherMode.depthCompare||!gDP.otherMode.depthUpdate||
    two_d::TargetGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible||!p.vertices||!p.verticesCount)return false;
 const float*m=&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0];if(m[15]<2||m[15]>65536)return false;
 for(unsigned i=0;i<16;++i)if(!std::isfinite(m[i]))return false;
 if(std::abs(m[3])+std::abs(m[7])+std::abs(m[11])>1e-5f)return false;
 camera::Matrix inverse;if(!camera::InverseCameraProjection(&gSP.matrix.projection[0][0],inverse,true))return false;
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return false;
 const unsigned n=p.elements?p.elementsCount:p.verticesCount;if(n<3||n>4096||n%3)return false;
 float x0=1e9f,y0=1e9f,x1=-1e9f,y1=-1e9f,w0=1e9f,w1=0;
 for(unsigned i=0;i<n;++i){unsigned j=i;if(p.elements){if(unsigned(p.elementsType)==0x1403)j=static_cast<const u16*>(p.elements)[i];else if(unsigned(p.elementsType)==0x1401)j=static_cast<const u8*>(p.elements)[i];else return false;}if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
  if(v.modify||!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w)||v.w<=0||v.z>=-v.w*1.01f)return false;
  const float x=v.x/v.w,y=v.y/v.w;x0=std::min(x0,x);x1=std::max(x1,x);y0=std::min(y0,y);y1=std::max(y1,y);w0=std::min(w0,v.w);w1=std::max(w1,v.w);
 }
 return x0>=-1&&x1<=1&&y0>=-1&&y1<=1&&x1-x0<=.3f&&y1-y0<=.3f&&w1<=w0*1.25f&&
  (std::abs((x0+x1)*.5f)>=.5f||std::abs((y0+y1)*.5f)>=.5f);
}
inline bool NearPrimitivePanelHud(float x0,float y0,float x1,float y1,bool texrect,bool background,bool feedback,const float*uv){
 if(!SharedCandidate()||!gSharedPhase.world||!texrect||background||feedback||!uv||gDP.otherMode.depthSource!=G_ZS_PRIM||!gDP.otherMode.depthCompare||!gDP.otherMode.depthUpdate||
    (gDP.textureImage.format!=G_IM_FMT_CI&&gDP.textureImage.format!=G_IM_FMT_RGBA)||
    two_d::TargetGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible)return false;
 const float width=VI.width,height=two_d::LogicalHeight(VI.height),z=gDP.primDepth.z;
 for(float v:{x0,y0,x1,y1,z})if(!std::isfinite(v))return false;
 if(z<0||z>1.f/64||x0<0||y0<0||x1>width||y1>height||x1<=x0||y1<=y0||x1-x0>width/3||y1-y0>height*.15f||(x1-x0)<(y1-y0)*2.5f)return false;
 if(!((x1<=width*.4f||x0>=width*.6f)&&(y1<=height*.25f||y0>=height*.55f)))return false;
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return false;
 for(unsigned i=0;i<8;++i)if(!std::isfinite(uv[i]))return false;
 return std::abs(std::abs(uv[2]-uv[0])-(x1-x0))<=1&&std::abs(std::abs(uv[5]-uv[1])-(y1-y0))<=1&&
  std::abs(uv[3]-uv[1])<.05f&&std::abs(uv[4]-uv[0])<.05f&&std::abs(uv[6]-uv[2])<.05f&&std::abs(uv[7]-uv[5])<.05f;
}
// Small textured models staged under an untranslated presentation lens. Their
// authored up axis stays vertical while the model spins in the screen/depth
// plane, unlike the tilted camera of a scene/vehicle preview.
template<typename Params> bool PresentationIconUI(const Params&p,bool lle=false){
 if(!SharedCandidate()||lle||p.rmgxrScreenSpace||p.rmgxrRoute==2||!gSP.texture.on||gSP.matrix.modelViewi>=32||gSP.matrix.rmgxrForcedCombined||
    !gDP.otherMode.depthCompare||gDP.otherMode.depthSource!=G_ZS_PIXEL||!p.vertices||!p.verticesCount||
    two_d::TargetGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible)return false;
 const float*projection=&gSP.matrix.projection[0][0],*m=&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0];
 for(unsigned i=0;i<16;++i)if(!std::isfinite(projection[i])||!std::isfinite(m[i]))return false;
 for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,12U,13U,15U})if(std::abs(projection[i])>1e-5f)return false;
 if(projection[0]>=0||projection[5]<=0||std::abs(projection[11]-1)>1e-5f||projection[10]<=1||projection[14]>=0||std::abs(m[15]-1)>1e-5f||m[14]<=0)return false;
 for(unsigned i:{1U,3U,5U,7U,8U,10U,11U})if(std::abs(m[i])>1e-5f)return false;
 const float x2=m[0]*m[0]+m[2]*m[2],y2=m[4]*m[4]+m[6]*m[6],z2=m[9]*m[9];
 const float minimum=std::min({x2,y2,z2}),maximum=std::max({x2,y2,z2});
 if(minimum<=1e-10f||maximum>minimum*4||std::abs(m[0]*m[4]+m[2]*m[6])>std::sqrt(x2*y2)*.002f)return false;
 for(unsigned a=0;a<2;++a){const float half=(a?two_d::LogicalHeight(VI.height):VI.width)*.5f;if(half<32||std::abs(gSP.viewport.vscale[a]-half)>1||std::abs(gSP.viewport.vtrans[a]-half)>1)return false;}
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return false;
 const unsigned n=p.elements?p.elementsCount:p.verticesCount;if(n<3||n>4096||n%3)return false;
 float x0=1e9f,y0=1e9f,x1=-1e9f,y1=-1e9f,w0=1e9f,w1=0;
 for(unsigned i=0;i<n;++i){unsigned j=i;if(p.elements){if(unsigned(p.elementsType)==0x1403)j=static_cast<const u16*>(p.elements)[i];else if(unsigned(p.elementsType)==0x1401)j=static_cast<const u8*>(p.elements)[i];else return false;}if(j>=p.verticesCount)return false;const auto&v=p.vertices[j];
  if(v.modify||!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w)||v.w<=0||v.z<0||v.z>=v.w)return false;
  const float x=v.x/v.w,y=v.y/v.w;x0=std::min(x0,x);x1=std::max(x1,x);y0=std::min(y0,y);y1=std::max(y1,y);w0=std::min(w0,v.w);w1=std::max(w1,v.w);
 }
 return x0>=-1.05f&&x1<=1.05f&&y0>=-1.05f&&y1<=1.05f&&x1-x0<=.25f&&y1-y0<=.25f&&w1<=w0*1.15f;
}
template<typename Params> bool DK64CounterUI(const Params& p,bool lle){
    if(lle || gDP.otherMode._u64!=0x00892c0f00504240ULL ||
       gSP.geometryMode!=0x00200004U || !gSP.texture.on || !SharedCandidate() ||
       !GenericUiTarget() || !p.vertices || !HEADER || gSP.matrix.modelViewi>=32 ||
       gSP.matrix.rmgxrForcedCombined || gSP.matrix.rmgxrDmaMatrix[gSP.matrix.modelViewi])return false;
    if((p.elements?p.elementsCount:p.verticesCount)!=6 ||
       (p.elements && unsigned(p.elementsType)!=0x1401U && unsigned(p.elementsType)!=0x1403U))return false;
    std::uint32_t hi=0,lo=0;
    std::memcpy(&hi,HEADER+0x10,4);std::memcpy(&lo,HEADER+0x14,4);
    if(!dk64_counter::Camera((std::uint64_t(hi)<<32)|lo,VI.width,VI.height,
        gSP.viewport.vscale[0],gSP.viewport.vscale[1],gSP.viewport.vtrans[0],gSP.viewport.vtrans[1],
        gDP.scissor.ulx,gDP.scissor.uly,gDP.scissor.lrx,gDP.scissor.lry,
        &gSP.matrix.projection[0][0],&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0]))return false;
    for(unsigned i=0;i<6;++i){
        const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?
            static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];
        if(j>=p.verticesCount)return false;
        const auto&v=p.vertices[j];
        if(v.modify || v.w!=1.f || !(std::abs(v.z)<.001f && std::abs(v.x)<1.5f && std::abs(v.y)<1.5f))return false;
    }
    return true;
}
inline bool TooieUS(){
    if(!HEADER)return false;
    std::uint32_t crc[2];
    std::memcpy(crc,HEADER+0x10,sizeof(crc));
    return crc[0]==0xc2e9aa9aU && crc[1]==0x475d70aaU;
}
// Tooie US omits the transparent half of two logo tiles. The other tiles
// are quads, so the normal LateOrthoPanelUI rule already puts them on HUD.
template<class Params> bool TooieTitleEdge(const Params& p,bool lle){
    if(gDP.otherMode._u64!=0x00982c3f0c184250ULL || lle || p.rmgxrScreenSpace ||
       p.rmgxrRoute==2 || !p.vertices || (p.elements?p.elementsCount:p.verticesCount)!=3 ||
       gSP.geometryMode!=0x00200405U || gDP.combine.mux!=0x001298043f15ffffULL ||
       !gSP.texture.on || gDP.textureImage.format!=G_IM_FMT_RGBA ||
       gDP.textureImage.size!=G_IM_SIZ_32b || gDP.textureImage.width!=1 ||
       !HEADER || !SharedCandidate() || !gSharedPhase.world || gSP.matrix.rmgxrForcedCombined ||
       (p.elements && unsigned(p.elementsType)!=0x1401U && unsigned(p.elementsType)!=0x1403U))return false;
    if(!TooieUS())return false;
    // The matched mode tests depth without writing it, like the adjacent quads.
    if(two_d::TargetGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,
        unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible)return false;
    for(const auto* tile:gSP.textureTile)if(tile && tile->textureMode!=TEXTUREMODE_NORMAL)return false;
    const float* m=&gSP.matrix.combined[0][0];
    if(!(m[0]>1e-8f && m[5]>1e-8f && m[15]==1.f))return false;
    for(unsigned k:{1u,2u,3u,4u,6u,7u,8u,9u,11u})if(!(std::abs(m[k])<1e-6f))return false;
    // Match the three distinct corners in model space, independent of the
    // animated scale, translation, tile upload address and draw order.
    unsigned corners=0;
    for(unsigned i=0;i<3;++i){
        const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?
            static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];
        if(j>=p.verticesCount)return false;
        const auto& v=p.vertices[j];
        if(v.modify || v.w!=1.f || !(std::abs(v.z-m[14])<1e-5f))return false;
        const float x=(v.x-m[12])/m[0],y=(v.y-m[13])/m[5];
        const bool outer=std::abs(std::abs(x)-1000.f)<.1f,top=std::abs(y-13.f)<.1f;
        if((!outer && !(std::abs(std::abs(x)-750.f)<.1f)) || (!top && !(std::abs(y+237.f)<.1f)))return false;
        corners|=1U<<((x>0?4:0)+(top?2:0)+(outer?1:0));
    }
    return corners==0x07U || corners==0xd0U; // left dash or right TM
}
// BK US 1.0 draws the two end caps and the expanding middle of the
// conversation box as perspective quads. The combined transform cancels
// the camera, leaving a 48-pixel-high strip aligned with the HUD glyphs.
// Keep the original-after-preclip half on its ordinary desktop path.
template<class Params> bool KazooieDialoguePanel(const Params& p,bool lle){
    if(lle || p.rmgxrScreenSpace || p.rmgxrRoute==2 || !p.vertices ||
       gSP.geometryMode!=0x00080204U || gDP.otherMode._u64!=0x00982c3f0c184240ULL ||
       gDP.combine.mux!=0x001298043f15ffffULL || !gSP.texture.on ||
       gDP.textureImage.format!=G_IM_FMT_RGBA || gDP.textureImage.size!=G_IM_SIZ_32b ||
       gDP.textureImage.width!=1 || !HEADER || !SharedCandidate() || !GenericUiTarget() ||
       (p.elements?p.elementsCount:p.verticesCount)!=6 ||
       (p.elements && unsigned(p.elementsType)!=0x1401U && unsigned(p.elementsType)!=0x1403U))return false;
    std::uint32_t hi,lo;
    std::memcpy(&hi,HEADER+0x10,4);std::memcpy(&lo,HEADER+0x14,4);
    if(hi!=0xa4bf9306U || lo!=0xbf0cdfd1U)return false;
    const auto*m=&gSP.matrix.combined[0][0];
    const float sx=gSP.viewport.vscale[0],sy=gSP.viewport.vscale[1];
    // A unit step in either axis maps to exactly one source pixel. Do
    // not depend on a screen corner, a texture address or the open width.
    if(!(m[15]>0 && std::isfinite(m[15]) && std::abs(m[0]*sx/m[15]-1)<.001f &&
         std::abs(m[5]*sy/m[15]-1)<.001f && std::abs(m[14]/m[15]-.8119f)<.001f))return false;
    for(unsigned k:{1u,2u,3u,4u,6u,7u,8u,9u})if(!(std::abs(m[k])<.001f))return false;
    float minY=1e6f,maxY=-1e6f;
    for(unsigned i=0;i<6;++i){
        const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?
            static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];
        if(j>=p.verticesCount)return false;
        const auto&v=p.vertices[j];
        if(v.modify || !std::isfinite(v.x) || !std::isfinite(v.y) ||
           !(std::abs(v.w-m[15])<.03f && std::abs(v.z-m[14])<.03f))return false;
        const float y=v.y*sy/v.w;
        minY=std::min(minY,y);maxY=std::max(maxY,y);
    }
    return std::abs(maxY-minY-48.f)<.1f;
}
template<typename Params> bool HudTriangles(const Params& p,bool lle=false){
    ObservePixelHudCanvas(p);
    if(!lle&&gSP.matrix.modelViewi<32&&gSharedPhase.orthographicWorld.Matches(&gSP.matrix.projection[0][0],gDP.colorImage.address))return gSharedPhase.orthographicWorld.NearPanel(p,&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0]);
    if(!lle&&OverscanPixelPanelUI(p))return true;
    if(ForcedPixelPanelUI(p,lle))return true;
    if(PlanarMiniMapUI(p,lle))return true;
    if(LocalAffineMapUI(p,lle))return true;
    if((!lle&&(CameraInstrumentFanUI(p)||HalfPixelCanvasModelUI(p)))||NearClippedPlaneUI(p)||ScreenSpriteCanvasUI(p)||RasterModelPanelUI(p)||RasterOrthoModelUI(p)||AffinePixelModelUI(p)||StagedPerspectiveUI(p)||DmaMenuStageUI(p)||ShiftedPixelMeshUI(p)||DepthTestedPixelPanelUI(p)||LateOrthoPanelUI(p)||EarlyDepthPixelPanelUI(p)||LateDepthPixelMeshUI(p)||ViewportPixelPanelUI(p))return true;
    const bool localUi=LocalPerspectiveUI();
    if((!PixelUI()&&!localUi)||!p.vertices||!p.verticesCount)return false;
    if((!SharedCandidate()&&(gSP.geometryMode&G_ZBUFFER))||!GenericUiTarget())return false;
    const unsigned count=p.elements?p.elementsCount:p.verticesCount;if(!count||count>(WideUiBatch()?4096U:192U))return false;
    float loX=1e9f,loY=1e9f,hiX=-1e9f,hiY=-1e9f;
    for(unsigned i=0;i<count;++i){
        // All native indexed batches are u16; the descriptor was corrected in 0.13B.
        unsigned j=i;
        if(p.elements){ // OpenGL scalar index types, without introducing a GL header here.
            if(unsigned(p.elementsType)==0x1403)j=static_cast<const u16*>(p.elements)[i];
            else if(unsigned(p.elementsType)==0x1401)j=static_cast<const u8*>(p.elements)[i];else return false;
        }
        if(j>=p.verticesCount)return false;
        const auto&v=p.vertices[j];if((v.modify&(MODIFY_XY|MODIFY_Z))||!std::isfinite(v.w)||std::abs(v.w)<.00001f)return false;
        const float x=v.x/v.w,y=v.y/v.w;if(!std::isfinite(x)||!std::isfinite(y))return false;
        loX=std::min(loX,x);hiX=std::max(hiX,x);loY=std::min(loY,y);hiY=std::max(hiY,y);
    }
    // Local labels may extend outside the icon lens; source scissor clips them.
    if(localUi)return loX>=-16&&hiX<=16&&loY>=-16&&hiY<=16;
    const bool ui=loX>=-1.1f&&hiX<=1.1f&&loY>=-1.1f&&hiY<=1.1f&&hiX-loX<(WideUiBatch()?2.2f:1.2f)&&hiY-loY<(WideUiBatch()?2.2f:1.2f);
    if(ui&&PixelUI()&&!gSharedPhase.world){gSharedPhase.affineModelUiScope=DmaMenuScope();gSharedPhase.affineModelUiClip={float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)};}
    return ui;
}
} // namespace rmgxr::overlay
