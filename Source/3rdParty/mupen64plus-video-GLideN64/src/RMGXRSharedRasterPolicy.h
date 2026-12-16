#pragma once
#include <cmath>
#include <array>
#include <algorithm>
#include <bitset>
#include "RMGXR2DSemantics.h"
#include "Graphics/OpenGLContext/RMGXREncodedRasterCamera.h"
#include "Graphics/OpenGLContext/RMGXRReliefPanel.h"
#include "RMGXRRetainedMenu.h"
#include "RMGXRRasterTextMenu.h"
#include "RMGXRLateRasterRows.h"
#include "RMGXRScreenObjectPlane.h"
#include "RMGXRCompleteRasterCanvas.h"
#include "Graphics/OpenGLContext/RMGXRSplitRasterBase.h"
#include "Graphics/OpenGLContext/RMGXROrthographicScene.h"
#include "Graphics/OpenGLContext/RMGXRModelBackdrop.h"
namespace rmgxr::shared_raster {
// Bounded source-family history. Observe only opaque axis-aligned screen
// quads before the world. Cell centers prevent overlap from inflating area.
// Two source frames establish a canvas; empty display updates never demote it.
class CanvasHistory {
    struct Group{bool used=false,known=false;std::uint64_t key=0;unsigned good=0,bad=0,tiles=0;std::bitset<32*24>cells;};
    std::array<Group,16>groups{};
    unsigned next=0;
public:
    void Reset(){groups={};next=0;}
    // Passive requested-frame evidence: known, tiles, occupied cells, good, bad.
    std::array<unsigned,5> Status(std::uint64_t key)const{
        for(const auto&g:groups)if(g.used&&g.key==key)return {unsigned(g.known),g.tiles,unsigned(g.cells.count()),g.good,g.bad};
        return {};
    }
    bool Observe(std::uint64_t key,float x0,float y0,float x1,float y1){
        if(!std::isfinite(x0)||!std::isfinite(y0)||!std::isfinite(x1)||!std::isfinite(y1)||x1<=x0||y1<=y0)return false;
        Group*group=nullptr;for(auto&g:groups)if(g.used&&g.key==key){group=&g;break;}
        if(!group){for(auto&g:groups)if(!g.used){group=&g;break;}}
        // Never evict a family while it is collecting the current source frame.
        if(!group){for(unsigned i=0;i<groups.size();++i){auto&g=groups[(next+i)%groups.size()];if(!g.tiles){group=&g;next=(next+i+1)%groups.size();break;}}}
        if(!group)return false;
        if(!group->used||group->key!=key){*group={};group->used=true;group->key=key;}
        ++group->tiles;
        for(unsigned y=0;y<24;++y)for(unsigned x=0;x<32;++x){
            const float px=-1+(x+.5f)/16,py=-1+(y+.5f)/12;
            if(px>=x0&&px<=x1&&py>=y0&&py<=y1)group->cells.set(y*32+x);
        }
        return group->known;
    }
    void EndFrame(bool worldSeen){
        for(auto&g:groups){
            if(g.tiles&&worldSeen){
                if(g.tiles>=4&&g.cells.count()>=32*24*85/100){g.bad=0;if(g.good<2)++g.good;if(g.good>=2)g.known=true;}
                else{g.good=0;if(++g.bad>=2)g.known=false;}
            }
            g.tiles=0;g.cells.reset();
        }
    }
};
struct ImageRange{unsigned start=0,end=0,width=0,height=0;bool depth=false;};
// Selected CPU framebuffer upload, not an arbitrary RDRAM producer copy.
// gDP color-image state may still describe the previous game's RDP target.
inline bool CpuDisplayUpload(bool cfb,bool hasOrigin,unsigned origin,unsigned requested,
                             unsigned viWidth,unsigned realHeight,const ImageRange&buffer,unsigned uploadedHeight){
 return cfb&&hasOrigin&&origin==requested&&buffer.start==requested&&!buffer.depth&&buffer.end>buffer.start&&
     viWidth>=64&&viWidth<=2048&&realHeight>=64&&realHeight<=2048&&
     buffer.width==viWidth&&buffer.height>=realHeight&&uploadedHeight==realHeight;
}
// Transparent CPU-written color pixels can finish an existing raster scene.
// This is not full-image presentation: keep zero-alpha pixels and prior layers.
inline bool CpuRasterDeltaUpload(bool fullAlpha,bool changed,bool sparse,unsigned origin,
 unsigned width,unsigned height,unsigned bytesPerPixel,const ImageRange&buffer,unsigned uploadedHeight,unsigned frameOrigin=0){
 if(fullAlpha||!changed||sparse||buffer.depth||buffer.end<=buffer.start||
    width<64||width>2048||height<64||height>2048||buffer.width!=width||
    (bytesPerPixel!=2&&bytesPerPixel!=4))return false;
 const unsigned logical=two_d::LogicalHeight(height),stride=width*bytesPerPixel;
 // VI can still name the front buffer while the current native frame uses
 // lastOrigin. Both must independently identify this exact whole-scanline image.
 const auto selected=[&](unsigned candidate){if(candidate<buffer.start||candidate>buffer.end)return false;
  const unsigned offset=candidate-buffer.start;return offset%stride==0&&offset/stride<=2;};
 return (selected(origin)||selected(frameOrigin))&&buffer.height+1>=logical&&uploadedHeight==logical;
}
// CPU framebuffer uploads bind an explicit destination without changing gDP's
// last RDP color-image command. Classify the actual destination, never that stale
// command, while requiring the existing raster-only native canvas.
inline bool CpuRasterDeltaCanvas(bool selectedUpload,bool nativeImage,bool world,bool geometry,const two_d::UiTarget&actual){
 return selectedUpload&&nativeImage&&!world&&!geometry&&two_d::SourceRasterGate(actual)==two_d::UiGate::Eligible;
}
// Tilted, depthless raster decorations still belong to their proved
// painter-ordered canvas. Require one consistent four-corner plane, not a mesh.
inline bool TiltedRasterQuad(const std::array<std::array<float,4>,6>&v){
 float x0=1e9f,x1=-1e9f,y0=1e9f,y1=-1e9f;
 for(const auto&p:v){for(float f:p)if(!std::isfinite(f))return false;
  if(std::abs(p[3]-v[0][3])>.00001f||std::abs(p[3]-1)>.00001f)return false;
  x0=std::min(x0,p[0]);x1=std::max(x1,p[0]);y0=std::min(y0,p[1]);y1=std::max(y1,p[1]);}
 if(x1-x0<.00001f||y1-y0<.00001f)return false;
 unsigned mask[2]{};float z[4]{};unsigned seen=0;
 for(unsigned i=0;i<6;++i){const auto&p=v[i];
  if((std::abs(p[0]-x0)>.00001f&&std::abs(p[0]-x1)>.00001f)||(std::abs(p[1]-y0)>.00001f&&std::abs(p[1]-y1)>.00001f))return false;
  const unsigned corner=(std::abs(p[0]-x1)<.00001f?1:0)+(std::abs(p[1]-y1)<.00001f?2:0);
  if((seen&(1U<<corner))&&std::abs(z[corner]-p[2])>.00001f)return false;
  z[corner]=p[2];seen|=1U<<corner;mask[i/3]|=1U<<corner;
 }
 const unsigned diagonal=mask[0]&mask[1];
 return seen==15&&(diagonal==6||diagonal==9)&&std::abs(z[0]+z[3]-z[1]-z[2])<.00001f;
}
inline bool SeparateFullRasterImage(const two_d::UiTarget&target,const ImageRange&dst,const ImageRange&src,const float*projection,bool beforeWorld=false){
 if(two_d::SourceRasterGate(target)!=two_d::UiGate::Eligible||!projection||dst.depth||src.depth)return false;
 for(unsigned i=0;i<16;++i)if(!std::isfinite(projection[i])||projection[i]!=0)return false;
 if(dst.end<=dst.start||src.end<=src.start||dst.width!=target.width)return false;
 // A producer image may use a different row stride or crop than the VI.
 // Preserve the established exact-image path, including late authored images.
 // Near-canvas producers qualify only before world geometry, never as a late
 // screen overlay. Small utility buffers and depth/feedback stay excluded.
 const bool exact=src.width==target.width&&(src.height==target.height||src.height==two_d::LogicalHeight(target.height));
 const bool canvas=beforeWorld&&src.width>=target.width*.75f&&src.width<=target.width*2U&&
     src.height>=target.height*.75f&&src.height<=two_d::LogicalHeight(target.height)*2U;
 if(!exact&&!canvas)return false;
 return src.end<dst.start||dst.end<src.start;
}
// A cached framebuffer's touched RDRAM rows are not its allocated texture
// capacity. Only live linked storage with the original uniform scale can prove
// a complete raster when the nominal row count is short.
struct ImageStorage{unsigned width=0,height=0;float scale=0;};
inline bool CompleteImageStorage(const two_d::UiTarget&t,const ImageRange&src,const ImageStorage&storage){
 if(!storage.width||!storage.height||storage.width>32768||storage.height>32768||
    !std::isfinite(storage.scale)||storage.scale<=0||storage.scale>32||(src.width<t.width||src.width-t.width>15))return false;
 const float w=src.width*storage.scale,h=two_d::LogicalHeight(t.height)*storage.scale;
 return std::isfinite(w)&&std::isfinite(h)&&std::abs(float(storage.width)-w)<=1&&storage.height>=h-1;
}
// Original early full-width COPY rows from a separate full-size color image
// establish raster provenance even if an unrelated perspective lens is current.
inline bool SeparateColorCopyRow(const two_d::UiTarget&t,const ImageRange&dst,const ImageRange&src,bool beforeWorld,
 float x0,float y0,float x1,float y1,const std::array<float,4>&clip,const float*uv,const ImageStorage&storage={}){
 if(!beforeWorld||t.cycle!=2||two_d::SourceRasterGate(t)!=two_d::UiGate::Eligible||!uv||dst.depth||src.depth||
    dst.end<=dst.start||src.end<=src.start||dst.width!=t.width||src.width<t.width||src.width-t.width>15||
    (src.width!=t.width&&!CompleteImageStorage(t,src,storage))||
    (src.height!=t.height&&src.height!=two_d::LogicalHeight(t.height)&&!CompleteImageStorage(t,src,storage))||!(src.end<dst.start||dst.end<src.start))return false;
 const float w=t.width,h=two_d::LogicalHeight(t.height),span=x1-x0,lines=y1-y0;
 // Padded source strides retain their authored UVs and the original visible scissor.
 const bool padded=src.width!=t.width;
 const float right=padded?float(src.width):clip[2];
 for(float v:{x0,y0,x1,y1,clip[0],clip[1],clip[2],clip[3]})if(!std::isfinite(v))return false;
 for(unsigned i=0;i<8;++i)if(!std::isfinite(uv[i]))return false;
 if(clip[0]<0||clip[1]<0||clip[2]>w||clip[3]>h||clip[2]-clip[0]<w*.9f||clip[3]-clip[1]<h*.85f||

    std::abs(x0-clip[0])>1||std::abs(x1-right)>1||y0<clip[1]-1||y1>clip[3]+1||lines<=0||lines>h/8)return false;
 return std::abs((uv[2]-uv[0])-span)<.01f&&std::abs((uv[5]-uv[1])-lines)<.01f&&
    std::abs(uv[4]-uv[0])<.01f&&std::abs(uv[6]-uv[2])<.01f&&std::abs(uv[3]-uv[1])<.01f&&std::abs(uv[7]-uv[5])<.01f;
}
struct PixelRect{float x0,y0,x1,y1;};
struct SourceImage{unsigned width=0;bool indexed8=false,alphaTest=false;};
// An opaque COPY from a wide indexed image supplies background evidence even
// when its first strip is inset/short. Small glyph/icon sources do not qualify.
inline bool WideOpaqueCopy(const two_d::UiTarget&target,const SourceImage&image){
 return target.cycle==2&&image.indexed8&&!image.alphaTest&&
     image.width>=target.width*.75f&&image.width<=target.width*2U;
}
// An early long, thin row with one source texel per destination pixel is
// positive image-strip evidence. UI glyphs, repeated tiny panel textures and
// scaled plates do not qualify. Keep target/depth/feedback/world gates below.
inline bool SourceImageRow(const two_d::UiTarget&target,const SourceImage&image,float x0,float y0,float x1,float y1){
 const float span=x1-x0,height=y1-y0;
 return image.width>=target.width*2.f/3.f&&image.width<=target.width&&
     std::isfinite(span)&&std::abs(span-float(image.width))<=1.f&&
     std::isfinite(height)&&height>0&&height<=two_d::LogicalHeight(target.height)/16.f;
}
inline PixelRect QuarterPixels(unsigned x0,unsigned y0,unsigned x1,unsigned y1){return {x0*.25f,y0*.25f,x1*.25f,y1*.25f};}
// Positive proof of a complete, smoothly changing full-width colour raster.
struct SolidGradientRows{
 unsigned rows=0,changes=0;float end=0;std::array<float,3>previous{};bool complete=false,drained=false;std::uint64_t scope=0;
 struct Band{float top=0,bottom=0;std::array<float,3>colour{};};
 std::array<Band,512>bands{};unsigned bandCount=0;
 std::array<float,4>clip{};float rasterWidth=0,rasterHeight=0;
 std::array<unsigned char,4>Pixel(float u,float v)const{
  const float x=u*rasterWidth,y=(1-v)*rasterHeight;
  if(!complete||!bandCount||x<clip[0]||x>=clip[2]||y<clip[1]||y>=clip[3])return {};
  for(unsigned i=0;i<bandCount;++i)if(y-clip[1]>=bands[i].top&&y-clip[1]<bands[i].bottom){
   const auto&c=bands[i].colour;return {static_cast<unsigned char>(std::lround(c[0]*255)),static_cast<unsigned char>(std::lround(c[1]*255)),static_cast<unsigned char>(std::lround(c[2]*255)),255};
  }return {};
 }
 void Reset(){*this={};}
 void Observe(std::uint64_t key,float width,float height,float l,float t,float r,float b,const std::array<float,3>&colour){
  if(scope!=key){Reset();scope=key;}if(complete)return;
  for(float value:{width,height,l,t,r,b})if(!std::isfinite(value)){Reset();return;}
  for(float value:colour)if(!std::isfinite(value)||value<0||value>1.001f){Reset();return;}
  if(width<64||height<64||std::abs(l)>1||std::abs(r-width)>1||b<=t||b>height+1||t<0){Reset();return;}
  if(!rows){if(t>1||b>height/8){Reset();return;}rows=1;end=b;previous=colour;bands[bandCount++]={t,b,colour};return;}
  if(std::abs(t-end)>.01f){Reset();return;}float delta=0;for(unsigned i=0;i<3;++i)delta=std::max(delta,std::abs(colour[i]-previous[i]));
  if(delta>.05f||bandCount==bands.size()){Reset();return;}bands[bandCount++]={t,b,colour};if(delta>.001f)++changes;++rows;end=b;previous=colour;complete=end>=height-1&&rows>=4&&changes>=3;
 }
};
// Current-frame evidence for a complete bitmap intro under an inactive RSP.
// Source pixels still render once; publication chooses the existing fixed menu.
struct RasterIntroCanvas{
 std::uint64_t scope=0;std::array<float,4>clip{},image{};std::bitset<2048>lines{};unsigned draws=0;bool cleared=false;
 void Reset(){scope=0;clip={};image={};lines.reset();draws=0;cleared=false;}
 void Clear(std::uint64_t key,unsigned width,unsigned height,const std::array<float,4>&c,float x0,float y0,float x1,float y1){
  if(!key||width<64||width>2048||height<64||height>2048)return;
  for(float f:{c[0],c[1],c[2],c[3],x0,y0,x1,y1})if(!std::isfinite(f))return;
  if(c[0]<0||c[1]<0||c[2]>width||c[3]>height||c[2]-c[0]<width*.85f||c[3]-c[1]<height*.85f||
     std::abs(c[0]+c[2]-width)>2||std::abs(c[1]+c[3]-height)>2||std::abs(x0-c[0])>1||std::abs(y0-c[1])>1||std::abs(x1-c[2])>1||std::abs(y1-c[3])>1)return;
  Reset();scope=key;clip=c;cleared=true;
 }
 void Row(std::uint64_t key,unsigned height,const std::array<float,4>&c,float x0,float y0,float x1,float y1,const float*uv){
  if(!cleared||key!=scope||c!=clip||!uv||height>2048)return;
  for(float f:{x0,y0,x1,y1})if(!std::isfinite(f))return;for(unsigned i=0;i<8;++i)if(!std::isfinite(uv[i]))return;
  const float w=x1-x0,h=y1-y0;
  if(x0<c[0]-1||x1>c[2]+1||w<(c[2]-c[0])*.5f||std::abs(x0+x1-c[0]-c[2])>2||h<=0||h>height/8.f||y0<c[1]-1||y1>c[3]+1||
     std::abs((uv[2]-uv[0])-w)>.01f||std::abs(std::abs(uv[5]-uv[1])-h)>.01f||
     std::abs(uv[4]-uv[0])>.01f||std::abs(uv[6]-uv[2])>.01f||std::abs(uv[3]-uv[1])>.01f||std::abs(uv[7]-uv[5])>.01f)return;
  // A centred inset bitmap is a complete poster too. Keep one horizontal
  // source span and require contiguous vertical coverage, not sparse islands.
  if(!draws)image={x0,y0,x1,y1};
  else{if(std::abs(x0-image[0])>.01f||std::abs(x1-image[2])>.01f)return;image[1]=std::min(image[1],y0);image[3]=std::max(image[3],y1);}
  const int first=int(std::ceil(std::max(y0,c[1])-.5f)),last=int(std::floor(std::min(y1,c[3])-.5f));
  for(int y=std::max(0,first);y<=last&&y<2048;++y)lines.set(unsigned(y));++draws;
 }
 bool Complete()const{return cleared&&draws>=8&&image[3]-image[1]>=(clip[3]-clip[1])*.5f&&
    std::abs(image[1]+image[3]-clip[1]-clip[3])<=2&&lines.count()>=(image[3]-image[1])*.98f;}
};
// Current-frame coverage only. Final source RGB is a menu only when there
// are no world/geometry writers; never flatten a mixed3D background sequence.
struct FarRasterCanvas {
 uint64_t scope=0;std::array<float,4>clip{};std::bitset<32*24>cells{};unsigned draws=0;
 void Reset(){*this={};}
 void Tile(uint64_t key,const std::array<float,4>&c,float x0,float y0,float x1,float y1){
  if(scope!=key||clip!=c){Reset();scope=key;clip=c;}++draws;
  if(!(c[2]>c[0]&&c[3]>c[1]))return;
  for(unsigned y=0;y<24;++y)for(unsigned x=0;x<32;++x){const float px=c[0]+(x+.5f)*(c[2]-c[0])/32,py=c[1]+(y+.5f)*(c[3]-c[1])/24;if(px>=x0&&px<x1&&py>=y0&&py<y1)cells.set(y*32+x);}
 }
 bool Complete()const{return scope&&draws>=8&&cells.all();}
};
struct Phase{
 encoded_raster::MenuEvidence encodedMenu;
 relief_panel::State reliefPanel;
 raster_canvas::Tracker rasterCanvas;
 orthographic_scene::Camera orthographicWorld;
 model_backdrop::Pending modelBackdrop;
 RasterIntroCanvas rasterIntro{};
 raster_text_menu::Evidence rasterTextMenu;
 std::uint64_t cameraBackdropScope=0;std::array<float,16>cameraBackdropProjection{},cameraBackdropModelView{};std::array<float,4>cameraBackdropScissor{};std::array<float,6>cameraBackdropViewport{};
 late_rows::Sequence lateImageRows;
 std::uint64_t affineModelUiScope=0;std::array<float,4> affineModelUiClip{};
 screen_object::Plane screenObjects;
 // MR may suppress the pixels, but the authored prefix still precedes scene sprites.
 void ObserveHiddenBackdrop(unsigned mode,two_d::Role role){
  if(mode==1&&!world&&!geometry&&role==two_d::Role::Background)screenObjects.hiddenBackdrop=true;
 }
 bool ScreenObjectBackdrop()const{return background||screenObjects.hiddenBackdrop;}
 // Current-source-frame radial instrument proof; never survives Reset().
 std::uint64_t pixelImageScope=0;
 std::array<float,16> pixelImageProjection{};
 float pixelImageDepth=0;
 std::uint64_t instrumentScope=0;
 std::array<float,16> instrumentProjection{},instrumentModel{};
 float instrumentRadius=0;
 struct HudMeter {
  std::uint64_t scope=0;
  std::array<float,4> bounds{}, clip{};
  unsigned remaining=0;
 } hudMeter;
 SolidGradientRows solidGradient;
 split_base::Pair splitBase;
 bool world=false,background=false,sky=false,canvasClear=false,explicitUi=false,geometry=false,depthWorld=false;
 // Native world/depth and early raster phase belong to their source color
 // target. A second full-size scene in one VI tick must start before its own
 // geometry; another target's world cannot turn its backdrop into final HUD.
 struct WorldScope { std::uint64_t key=0; bool depth=false,world=true,background=false; };
 std::array<WorldScope,8> worldScopes{};
 void ObserveWorldScope(std::uint64_t scope,bool depth){
  if(!scope)return;
  for(auto&entry:worldScopes)if(entry.key==scope){entry.depth|=depth;entry.world=true;return;}
  for(auto&entry:worldScopes)if(!entry.key){entry={scope,depth};return;}
  // Bounded table: unobserved targets cannot inherit another target's evidence.
 }
 bool BeforeTargetWorld(std::uint64_t scope)const{
  if(!world||!scope)return false;bool room=false,observedWorld=false,known=false,ownWorld=false;
  for(const auto&entry:worldScopes){if(entry.key){observedWorld|=entry.world;if(entry.key==scope){known=true;ownWorld=entry.world;}}else room=true;}
  return observedWorld&&(known?!ownWorld:room);
 }
 bool PreparationRasterTarget(std::uint64_t scope)const{
  if(!scope||world||geometry)return false;bool other=false;
  for(const auto&entry:worldScopes)if(entry.key){if(entry.key==scope&&(entry.background||entry.world))return false;other|=entry.key!=scope&&entry.background;}
  return other;
 }
 bool TargetBackground(std::uint64_t scope)const{
  for(const auto&entry:worldScopes)if(entry.key==scope)return entry.background;
  return false;
 }
 void ObserveBackdropScope(std::uint64_t scope){
  if(!scope)return;
  for(auto&entry:worldScopes)if(entry.key==scope){entry.background=true;return;}
  for(auto&entry:worldScopes)if(!entry.key){entry={scope,false,false,true};return;}
 }
 bool CanObservePreDepth(std::uint64_t scope)const{
  if(!scope)return false;bool room=false;
  for(const auto&entry:worldScopes){if(entry.key==scope)return !entry.depth;room|=!entry.key;}
  return room;
 }
 bool BeforeTargetDepth(std::uint64_t scope)const{
  if(!scope)return false;
  for(const auto&entry:worldScopes)if(entry.key==scope)return entry.world&&!entry.depth;
  return false;
 }
 bool preDepthCopyActive=false;std::uint64_t preDepthCopyScope=0;std::array<float,3>preDepthCopyBand{};
 bool worldBoundsValid=false,worldBoundsInvalid=false;unsigned worldTarget=0;std::array<float,4>worldBounds{};
 std::bitset<192> spriteRasterCells{};std::uint64_t spriteRasterScope=0;bool spriteRasterHudCanvas=false;
 std::uint64_t primitiveUiScope=0;bool primitiveUiBoundsValid=false;std::array<float,4>primitiveUiBounds{};
 std::uint64_t fullImageScope=0;
 FarRasterCanvas farRaster;
 bool nativeImageBackground=false;
 std::uint64_t screenImageUiScope=0,screenColorCanvasScope=0;
 retained_menu::Evidence retainedMenuUi;bool retainedMenu=false,screenModelMenu=false;
 std::uint64_t cpuCanvasUiScope=0;bool cpuRasterMenu=false;
 bool pixelCanvas=false,pixelCanvasDrained=false;std::uint64_t pixelCanvasScope=0;
 bool spriteCanvas=false,spriteCanvasDrained=false;std::uint64_t spriteCanvasScope=0;std::array<float,16>spriteCanvasProjection{};float spriteCanvasW=0,spriteCanvasZ=0;
 bool dmaMenuCanvas=false,dmaStageValid=false;std::uint64_t dmaMenuScope=0;double dmaStageA=0,dmaStageB=0;
 void Reset(){hudMeter={};reliefPanel.Reset();encodedMenu.Reset();orthographicWorld.Reset();modelBackdrop.Reset();rasterCanvas.Reset();pixelImageScope=0;pixelImageProjection={};pixelImageDepth=0;instrumentScope=0;instrumentRadius=0;instrumentProjection={};instrumentModel={};farRaster.Reset();rasterIntro.Reset();fullImageScope=0;nativeImageBackground=false;rasterTextMenu={};cameraBackdropScope=0;cameraBackdropProjection={};cameraBackdropModelView={};cameraBackdropScissor={};cameraBackdropViewport={};worldScopes={};depthWorld=false;ResetPreDepthCopy();affineModelUiScope=0;affineModelUiClip={};lateImageRows.Reset();retainedMenuUi.Reset();retainedMenu=screenModelMenu=false;cpuCanvasUiScope=0;cpuRasterMenu=false;screenObjects.Reset();solidGradient.Reset();splitBase.Reset();primitiveUiScope=0;primitiveUiBoundsValid=false;primitiveUiBounds={};screenImageUiScope=screenColorCanvasScope=0;pixelCanvas=pixelCanvasDrained=false;pixelCanvasScope=0;world=background=sky=canvasClear=explicitUi=geometry=worldBoundsValid=worldBoundsInvalid=false;worldTarget=0;worldBounds={};spriteRasterCells.reset();spriteRasterScope=0;spriteRasterHudCanvas=false;spriteCanvas=false;spriteCanvasDrained=false;spriteCanvasScope=0;spriteCanvasProjection={};spriteCanvasW=spriteCanvasZ=0;dmaMenuCanvas=dmaStageValid=false;dmaMenuScope=0;dmaStageA=dmaStageB=0;}
 void World(){world=true;hudMeter={};}void Backdrop(){if(!world)background=true;}
 void ResetPreDepthCopy(){preDepthCopyActive=false;preDepthCopyScope=0;preDepthCopyBand={};}
 bool PreDepthCopyBand(const two_d::UiTarget&t,std::uint64_t scope,bool eligible,float x0,float y0,float x1,float y1,const std::array<float,4>&clip,const float*uv){
  const auto decline=[&]{ResetPreDepthCopy();return false;};
  if(!eligible||!world||!geometry||!BeforeTargetDepth(scope)||!scope||!uv||t.cycle!=2||two_d::SourceRasterGate(t)!=two_d::UiGate::Eligible)return decline();
  const float w=t.width,h=two_d::LogicalHeight(t.height);
  for(float v:{x0,y0,x1,y1,clip[0],clip[1],clip[2],clip[3]})if(!std::isfinite(v))return decline();
  for(unsigned i=0;i<8;++i)if(!std::isfinite(uv[i]))return decline();
  const float span=x1-x0,lines=y1-y0;
  // RDP texrect endpoints may overscan; scissor defines visible COPY coverage.
  const bool complete=std::abs(x0-clip[0])<=1&&std::abs(x1-clip[2])<=1&&y0<=clip[1]+1&&y1>=clip[3]-1&&y0>=0&&y1<=1024;
  if(clip[0]<0||clip[1]<0||clip[2]>w||clip[3]>h||clip[2]-clip[0]<w*.9f||clip[3]-clip[1]<h*.85f||
     std::abs(clip[0]+clip[2]-w)>2||std::abs(clip[1]+clip[3]-h)>2||
     std::abs(x0-clip[0])>1||std::abs(x1-clip[2])>1||(!complete&&(y0<clip[1]-1||y1>clip[3]+1))||span<=0||lines<=0)return decline();
  // Original COPY texels at 1:1 raster scale, no opaque inference from alpha.
  if(std::abs((uv[2]-uv[0])-span)>.01f||std::abs((uv[5]-uv[1])-lines)>.01f||
     std::abs(uv[4]-uv[0])>.01f||std::abs(uv[6]-uv[2])>.01f||std::abs(uv[3]-uv[1])>.01f||std::abs(uv[7]-uv[5])>.01f)return decline();
  const bool continuation=preDepthCopyActive&&preDepthCopyScope==scope&&std::abs(preDepthCopyBand[0]-x0)<.01f&&std::abs(preDepthCopyBand[1]-x1)<.01f&&std::abs(preDepthCopyBand[2]-y0)<.01f;
  // A single viewport-filling COPY is the same source backdrop as its row form.
  // Require all four visible edges; partial large panels still need row continuity.
  if(!continuation&&!complete&&lines>h/8)return decline();
  preDepthCopyActive=true;preDepthCopyScope=scope;preDepthCopyBand={x0,x1,y1};return true;
 }
 void WorldScissor(unsigned target,const std::array<float,4>&clip){
  if(worldBoundsInvalid)return;
  for(float v:clip)if(!std::isfinite(v)){worldBoundsInvalid=true;return;}
  if(clip[2]<=clip[0]||clip[3]<=clip[1]||(worldBoundsValid&&target!=worldTarget)){worldBoundsInvalid=true;return;}
  if(!worldBoundsValid){worldBounds=clip;worldTarget=target;worldBoundsValid=true;}
  else{worldBounds[0]=std::min(worldBounds[0],clip[0]);worldBounds[1]=std::min(worldBounds[1],clip[1]);worldBounds[2]=std::max(worldBounds[2],clip[2]);worldBounds[3]=std::max(worldBounds[3],clip[3]);}
 }
 bool PureRaster()const{return (farRaster.Complete()||rasterIntro.Complete()||screenModelMenu||retainedMenu||cpuRasterMenu||(canvasClear&&explicitUi)||(screenColorCanvasScope!=0&&screenColorCanvasScope==screenImageUiScope))&&!world&&!geometry;}
 // A display update can redraw only a menu's clear, cursor or copied surface.
 // Missing positive menu evidence in that partial update is not world evidence.
 // Real world/geometry ends menu presentation immediately; no timed hysteresis.
 bool PresentationMenu(bool previous,bool explicitMenu=false)const{
  if(world||geometry)return false;
  return PureRaster()||explicitMenu||previous;
 }
 bool ReservedBand(unsigned target,unsigned width,unsigned height,float x0,float y0,float x1,float y1,const std::array<float,4>&clip)const{
  if(!world||!worldBoundsValid||worldBoundsInvalid||target!=worldTarget||worldBounds[2]-worldBounds[0]<width*.5f||worldBounds[3]-worldBounds[1]<height*.5f)return false;
  for(float v:{x0,y0,x1,y1})if(!std::isfinite(v))return false;
  const float l=std::max(x0,clip[0]),t=std::max(y0,clip[1]),r=std::min(x1,clip[2]),b=std::min(y1,clip[3]);
  return r>l&&b>t&&(r<=worldBounds[0]||l>=worldBounds[2]||b<=worldBounds[1]||t>=worldBounds[3]);
 }
};
// Explicit background microcode can expand a screen image into RDP rows.
// Main visible scissor coverage, not the stale RSP lens, establishes its role.
inline bool ExplicitBackdropRow(const Phase&phase,const two_d::UiTarget&target,bool textured,bool feedback,bool explicitBackground,
    float x0,float y0,float x1,float y1,const std::array<float,4>&clip){
 if(phase.world||!textured||feedback||!explicitBackground||two_d::SourceRasterGate(target)!=two_d::UiGate::Eligible)return false;
 for(float v:{x0,y0,x1,y1,clip[0],clip[1],clip[2],clip[3]})if(!std::isfinite(v))return false;
 const float w=target.width,h=two_d::LogicalHeight(target.height);
 if(clip[0]<0||clip[1]<0||clip[2]>w||clip[3]>h||clip[2]-clip[0]<w*.9f||clip[3]-clip[1]<h*.85f||
    std::abs(clip[0]+clip[2]-w)>2||std::abs(clip[1]+clip[3]-h)>2)return false;
 return std::abs(x0-clip[0])<=1&&std::abs(x1-clip[2])<=1&&y0>=clip[1]-1&&y1<=clip[3]+1&&y1>y0&&y1-y0<=h*.125f;
}
inline bool EarlyBackdrop(const Phase&phase,const two_d::UiTarget&target,bool textured,bool feedback,bool explicitBackground,bool pixelUi,float x0,float y0,float x1,float y1,const SourceImage&image={},std::uint64_t scope=0){
 const bool targetEarly=phase.BeforeTargetWorld(scope);
 if((phase.world&&!targetEarly)||!textured||feedback||explicitBackground||two_d::SourceRasterGate(target)!=two_d::UiGate::Eligible)return false;
 const bool background=targetEarly?phase.TargetBackground(scope):phase.background;
 // Before world: an established backdrop phase owns its following raster
 // sprites; a first full-width row is source background evidence, not UI.
 if(pixelUi&&!background&&!(x0<=1&&x1>=target.width*.98f)&&!WideOpaqueCopy(target,image)&&!SourceImageRow(target,image,x0,y0,x1,y1))return false;
 if(!std::isfinite(x0)||!std::isfinite(y0)||!std::isfinite(x1)||!std::isfinite(y1))return false;
 // Only finite, clipped RDP raster commands, before any world geometry.
 // S2DEX world planes and copy/resolve feedback do not infer this role.
 return x0>=-1&&y0>=-1&&x1>x0&&y1>y0&&x1<=target.width+1.f&&y1<=two_d::LogicalHeight(target.height)+1.f;
}
}
