#include <cassert>
#include <iostream>
#include <limits>
#include "RMGXRNativeOverlayPolicy.h"
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;
u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403;};
int main(){
 _putenv_s("RMG_XR_LEGACY_2D","0");_putenv_s("RMG_XR_SHARED_2D","1");
 VI.width=480;VI.height=240;gDP.colorImage.width=480;gDP.colorImage.address=0x300000;gDP.depthImageAddress=0;
 gSP.geometryMode=0x200004;gDP.otherMode._u64=0x8acef005041c8ULL;
 SPVertex v[4]{};for(unsigned i=0;i<4;++i){v[i].x=(i&1)?480:0;v[i].y=(i&2)?240:0;v[i].z=0;v[i].w=500.000488f;v[i].modify=MODIFY_XY|MODIFY_Z;}
 u16 idx[]={0,1,2,2,1,3};Params p{v,4,idx,6};namespace o=rmgxr::overlay;
 assert(o::ModifiedRasterUI(p));assert(!o::HudTriangles(p));
 for(float w:{1.f,500.000488f,2048.f}){for(auto&x:v)x.w=w;assert(o::ModifiedRasterUI(p));}
 // Projection is deliberately irrelevant after explicit raster coordinate edits.
 gSP.matrix.projection[0][0]=std::numeric_limits<float>::quiet_NaN();assert(o::ModifiedRasterUI(p));
 assert(!o::ModifiedRasterUI(p,true));assert(!o::ModifiedRasterUI(p,false,true));
 for(unsigned flag:{G_ZBUFFER,G_LIGHTING,G_FOG}){gSP.geometryMode|=flag;assert(!o::ModifiedRasterUI(p));gSP.geometryMode&=~flag;}
 gDP.otherMode.depthCompare=1;assert(!o::ModifiedRasterUI(p));gDP.otherMode.depthCompare=0;
 gDP.otherMode.depthUpdate=1;assert(!o::ModifiedRasterUI(p));gDP.otherMode.depthUpdate=0;
 gDP.otherMode.depthSource=G_ZS_PRIM;assert(!o::ModifiedRasterUI(p));gDP.otherMode.depthSource=G_ZS_PIXEL;
 for(unsigned cycle:{G_CYC_COPY,G_CYC_FILL}){gDP.otherMode.cycleType=cycle;assert(!o::ModifiedRasterUI(p));}gDP.otherMode.cycleType=G_CYC_1CYCLE;
 gDP.colorImage.width=64;assert(!o::ModifiedRasterUI(p));gDP.colorImage.width=480;
 gDP.depthImageAddress=gDP.colorImage.address;assert(!o::ModifiedRasterUI(p));gDP.depthImageAddress=0;
 gDPTile tile{};tile.textureMode=TEXTUREMODE_FRAMEBUFFER;gSP.textureTile[1]=&tile;assert(!o::ModifiedRasterUI(p));gSP.textureTile[1]=nullptr;
 for(unsigned mask:{0U,unsigned(MODIFY_XY),unsigned(MODIFY_Z)}){v[1].modify=mask;assert(!o::ModifiedRasterUI(p));}v[1].modify=MODIFY_XY|MODIFY_Z;
 for(float bad:{0.f,-1.f,std::numeric_limits<float>::infinity()}){v[1].w=bad;assert(!o::ModifiedRasterUI(p));}v[1].w=v[0].w;
 v[1].w+=1;assert(!o::ModifiedRasterUI(p));v[1].w=v[0].w;
 v[1].z=.1f;assert(!o::ModifiedRasterUI(p));v[1].z=0;
 v[1].x=482;assert(!o::ModifiedRasterUI(p));v[1].x=480;
 v[1].y=-2;assert(!o::ModifiedRasterUI(p));v[1].y=0;
 idx[5]=4;assert(!o::ModifiedRasterUI(p));idx[5]=3;
 p.elementsType=0x1405;assert(!o::ModifiedRasterUI(p));p.elementsType=0x1401;
 u8 bytes[]={0,1,2,2,1,3};p.elements=bytes;assert(o::ModifiedRasterUI(p));
 p.elements=nullptr;assert(o::ModifiedRasterUI(p));p.vertices=nullptr;assert(!o::ModifiedRasterUI(p));p.vertices=v;
 p.elements=idx;p.elementsType=0x1403;p.elementsCount=4097;assert(!o::ModifiedRasterUI(p));
 // Captured XY-only intro quads retain tiny clip depth and W157, with
 // actual RDP depth compare/write enabled and a perspective projection.
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.otherMode._u64=0x988c7f0f0a703dULL;gSP.geometryMode=8389127;
 p={v,4,idx,6,0x1403};
 for(unsigned i=0;i<4;++i){v[i]={};v[i].x=(i&1)?96:32;v[i].y=(i&2)?44:12;v[i].w=157;v[i].z=.153320312f;v[i].modify=MODIFY_XY;}
 assert(o::ModifiedXYQuadUI(p)&&!o::ModifiedRasterUI(p));
 for(float z:{.153320312f,.134155273f}){for(auto&vtx:v)vtx.z=z;assert(o::ModifiedXYQuadUI(p));}
 // Clipped overscan text is valid, but tilted/depth-varying world geometry is not.
 for(unsigned i=0;i<4;++i){v[i].x=(i&1)?383:127;v[i].y=(i&2)?260.5f:204;}
 assert(o::ModifiedXYQuadUI(p));v[1].z=10;assert(!o::ModifiedXYQuadUI(p));v[1].z=v[0].z;
 v[1].w=100;assert(!o::ModifiedXYQuadUI(p));v[1].w=157;
 v[1].modify=0;assert(!o::ModifiedXYQuadUI(p));v[1].modify=MODIFY_XY|MODIFY_Z;assert(!o::ModifiedXYQuadUI(p));v[1].modify=MODIFY_XY;
 v[1].x-=1;assert(!o::ModifiedXYQuadUI(p));v[1].x+=1;
 for(auto&vtx:v)vtx.z=30;assert(!o::ModifiedXYQuadUI(p));for(auto&vtx:v)vtx.z=.134155273f;
 assert(!o::ModifiedXYQuadUI(p,true)&&!o::ModifiedXYQuadUI(p,false,true));
 gDP.depthImageAddress=gDP.colorImage.address;assert(!o::ModifiedXYQuadUI(p));gDP.depthImageAddress=0;
 gDP.colorImage.width=64;assert(!o::ModifiedXYQuadUI(p));gDP.colorImage.width=320;
 gDP.otherMode.depthSource=G_ZS_PRIM;assert(o::ModifiedXYQuadUI(p));gDP.otherMode.depthSource=G_ZS_PIXEL;
 gSP.geometryMode|=G_LIGHTING;assert(!o::ModifiedXYQuadUI(p));gSP.geometryMode&=~G_LIGHTING;
 idx[5]=4;assert(!o::ModifiedXYQuadUI(p));idx[5]=3;
 p.elements=bytes;p.elementsType=0x1401;assert(o::ModifiedXYQuadUI(p));p.elementsType=0x1405;assert(!o::ModifiedXYQuadUI(p));
 p.elementsType=0x1401;gSP.textureTile[0]=&tile;assert(!o::ModifiedXYQuadUI(p));gSP.textureTile[0]=nullptr;
 // Captured far XYSCREEN background, same W157 but Z/W .949282409.
 p={v,4,idx,6,0x1403};gDP.otherMode._u64=0x98ac7f0f0a7039ULL;gSP.texture.on=1;
 gDP.scissor={};gDP.scissor.lrx=320;gDP.scissor.lry=240;o::gSharedPhase.Reset();
 for(unsigned i=0;i<4;++i){v[i].x=(i&1)?64:0;v[i].y=(i&2)?32:0;v[i].z=149.037338f;v[i].w=157;v[i].modify=MODIFY_XY;}
 assert(o::ModifiedXYQuadBackdrop(p)&&!o::ModifiedXYQuadUI(p));
 o::gSharedPhase.World();assert(!o::ModifiedXYQuadBackdrop(p));o::gSharedPhase.Reset();
 for(auto&vtx:v)vtx.z=157*.5f;assert(!o::ModifiedXYQuadBackdrop(p)&&!o::ModifiedXYQuadUI(p));
 for(auto&vtx:v)vtx.z=149.037338f;v[1].z=149;assert(!o::ModifiedXYQuadBackdrop(p));v[1].z=149.037338f;
 gDP.scissor.lrx=160;assert(!o::ModifiedXYQuadBackdrop(p));gDP.scissor.lrx=320;
 gSP.texture.on=0;assert(!o::ModifiedXYQuadBackdrop(p));gSP.texture.on=1;
 assert(!o::ModifiedXYQuadBackdrop(p,true)&&!o::ModifiedXYQuadBackdrop(p,false,true));
 for(unsigned i=0;i<4;++i)v[i].x=(i&1)?0:-64;assert(o::ModifiedXYQuadBackdrop(p));
 idx[3]=0;idx[4]=1;idx[5]=3;assert(!o::ModifiedXYQuadBackdrop(p));idx[3]=2;idx[4]=1;idx[5]=3;
 // Captured unmodified clip-space mushroom/dialog quad, independent of ROM.
 p={v,4,idx,6,0x1403};gSP={};gSP.texture.on=1;gSP.geometryMode=8389127;gDP.otherMode._u64=0x18ac5f0f0a703dULL;
 auto*projection=&gSP.matrix.projection[0][0];projection[0]=.977416992f;projection[5]=1.30322266f;projection[10]=-1.00024414f;projection[11]=-1;projection[14]=-8.00099182f;
 std::copy(projection,projection+16,&gSP.matrix.combined[0][0]);auto*model=&gSP.matrix.modelView[0][0][0];for(unsigned i=0;i<16;++i)model[i]=i%5==0?1:0;
 for(unsigned i=0;i<4;++i){v[i]={};v[i].x=(i&1)?139.77063f:121.199707f;v[i].y=(i&2)?-78.1933594f:-117.290039f;v[i].w=160;v[i].z=.15625f;}
 o::gSharedPhase.World();assert(o::PretransformedQuadUI(p));
 assert(!o::PretransformedQuadUI(p,true)&&!o::PretransformedQuadUI(p,false,true));
 o::gSharedPhase.Reset();assert(!o::PretransformedQuadUI(p));o::gSharedPhase.World();
 v[1].modify=MODIFY_XY;assert(!o::PretransformedQuadUI(p));v[1].modify=0;
 v[1].w=159;assert(!o::PretransformedQuadUI(p));v[1].w=160;
 v[1].x-=.1f;assert(!o::PretransformedQuadUI(p));v[1].x+=.1f;
 model[12]=1;assert(!o::PretransformedQuadUI(p));model[12]=0;
 gSP.matrix.combined[0][0]+=1;assert(!o::PretransformedQuadUI(p));gSP.matrix.combined[0][0]=projection[0];
 gSP.changed=CHANGED_MATRIX;assert(!o::PretransformedQuadUI(p));gSP.changed=0;
 for(auto&vtx:v){vtx.w=8;vtx.z=projection[10]/projection[11]*8+projection[14];vtx.x=0;vtx.y=0;}
 // Near-world quads must not pass merely by having small positive clip Z/W.
 for(unsigned i=0;i<4;++i){v[i].x=(i&1)?1:-1;v[i].y=(i&2)?1:-1;}assert(!o::PretransformedQuadUI(p));
 for(unsigned i=0;i<4;++i){v[i].w=157;v[i].z=.134155273f;}assert(o::PretransformedQuadUI(p));
 gDP.depthImageAddress=gDP.colorImage.address;assert(!o::PretransformedQuadUI(p));gDP.depthImageAddress=0;
 gSP.textureTile[0]=&tile;assert(!o::PretransformedQuadUI(p));gSP.textureTile[0]=nullptr;
 _putenv_s("RMG_XR_SHARED_2D","0");assert(!o::ModifiedRasterUI(p));
 std::cout<<"Modified raster UI PASS: observed zero-P/retained-W screen edits, projection independence, u8/u16/raw, geometry/depth/target/source/texture/flags/W/Z/bounds guards\n";
}
