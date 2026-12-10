#include <cassert>
#include <iostream>
#include "RMGXRNativeOverlayPolicy.h"
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements;unsigned elementsCount;unsigned elementsType=0x1403;};
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=0x300000;gDP.depthImageAddress=0x350000;
 gDP.otherMode._u64=0x882c3f00552048ULL;gDP.combine.mux=0x38fffffffffcf87cULL;gSP.geometryMode=8708;gSP.texture.on=1;
 gDP.textureImage.format=G_IM_FMT_RGBA;gDP.textureImage.size=G_IM_SIZ_16b;gDP.textureImage.width=1;
 gDP.scissor={};gDP.scissor.lrx=320;gDP.scissor.uly=8;gDP.scissor.lry=232;
 auto*p=&gSP.matrix.projection[0][0];p[0]=.00624084473f;p[5]=.00833129883f;p[10]=-1;p[12]=p[13]=p[14]=-1;p[15]=1;
 SPVertex v[4]{};u16 idx[]={0,1,2,0,2,3};Params a{v,4,idx,6};
 auto tile=[&](unsigned x,unsigned y){const float xs[]={float(x),float(x+80),float(x+80),float(x)},ys[]={float(y),float(y),float(y+20),float(y+20)};
  for(unsigned i=0;i<4;++i){v[i]={};v[i].x=xs[i]/160-1;v[i].y=1-ys[i]/120;v[i].z=0;v[i].w=1;v[i].a=1;}
  return o::SharedBackdropTriangles(a);};
 auto grid=[&](bool expected){for(unsigned y=0;y<240;y+=20)for(unsigned x=0;x<320;x+=80){assert(tile(x,y)==expected);if(expected)o::gSharedPhase.Backdrop();}};
 for(unsigned frame=0;frame<2;++frame){grid(false);o::gSharedCanvas.EndFrame(true);o::gSharedPhase.Reset();}
 grid(true);o::gSharedCanvas.EndFrame(true);o::gSharedPhase.Reset();
 for(unsigned frame=0;frame<100;++frame)o::gSharedCanvas.EndFrame(false);
 assert(tile(0,0)); // Empty display-only updates never erase source evidence.
 auto mux=gDP.combine.mux;gDP.combine.mux^=1;assert(!tile(0,0));gDP.combine.mux=mux;assert(tile(0,0));
 o::gSharedCanvas.EndFrame(true);assert(tile(0,0));o::gSharedCanvas.EndFrame(true);assert(!tile(0,0));
 o::gSharedCanvas.Reset();o::gSharedPhase.Reset();
 // Overlapping a single tile cannot fake high union coverage.
 for(unsigned frame=0;frame<3;++frame){for(unsigned i=0;i<100;++i)assert(!tile(0,0));o::gSharedCanvas.EndFrame(true);}
 // A full tiled UI with no subsequent world is not learned by this rule.
 for(unsigned frame=0;frame<3;++frame){grid(false);o::gSharedCanvas.EndFrame(false);}
 // Invalid/transparent/depth/feedback/narrow-scissor quads cannot train a canvas.
 tile(0,0);v[0].a=.5f;assert(!o::SharedBackdropTriangles(a));
 gDP.otherMode.depthCompare=1;assert(!tile(0,0));gDP.otherMode.depthCompare=0;
 gDP.otherMode.alphaCompare=G_AC_THRESHOLD;for(unsigned frame=0;frame<3;++frame){grid(false);o::gSharedCanvas.EndFrame(true);}gDP.otherMode.alphaCompare=0;
 gDPTile fb{};fb.textureMode=TEXTUREMODE_FRAMEBUFFER;gSP.textureTile[0]=&fb;for(unsigned frame=0;frame<3;++frame){grid(false);o::gSharedCanvas.EndFrame(true);}gSP.textureTile[0]=nullptr;
 gDP.scissor.lrx=160;for(unsigned frame=0;frame<3;++frame){grid(false);o::gSharedCanvas.EndFrame(true);}gDP.scissor.lrx=320;
 // Two overlapping triangles sharing a boundary edge are not a rectangular tile.
 idx[3]=0;idx[4]=1;idx[5]=3;for(unsigned frame=0;frame<3;++frame){grid(false);o::gSharedCanvas.EndFrame(true);}
 static_assert(sizeof(rmgxr::shared_raster::CanvasHistory)<8192);
 o::gSharedCanvas.Reset();for(unsigned key=0;key<200;++key)assert(!o::gSharedCanvas.Observe(key,-1,-1,1,1));
 std::cout<<"Canvas history PASS: 48-tile coverage learns after two source frames; zero-draw hysteresis, union not overlap counts, sparse demotion, family isolation/reset, opaque rectangle/depth/feedback/scissor guards, bounded storage\n";
}
