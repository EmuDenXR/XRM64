#define NOMINMAX
#include <windows.h>
#include <GL/glcorearb.h>
#include <algorithm>
#include <cassert>
#include <iostream>
#include "gSP.h"
#include "VI.h"
#include "RMGXRBillboardMath.h"
#include "RMGXRNativeOverlayPolicy.h"
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace camera=rmgxr::camera;
namespace billboard=rmgxr::billboard;
std::array<float,3> gHeadPositionGame{};
bool gEnvironmentDraw=false;
int ensures=0;bool EnsureTargets(){++ensures;gHeadPositionGame={15,20,0};return true;}
struct Combiner{bool texture=true;bool usesTexture()const{return texture;}} combiner;
struct Params{unsigned rmgxrRoute=1;Combiner*combiner=&::combiner;SPVertex*vertices=nullptr;unsigned verticesCount=3;const void*elements=nullptr;unsigned elementsCount=0;GLenum elementsType=GL_UNSIGNED_SHORT;};
#include "BillboardDetect.inl"
void setPerspective(){auto&p=gSP.matrix.projection;std::fill(&p[0][0],&p[0][0]+16,0);p[0][0]=1.3f;p[1][1]=1.7f;p[2][2]=-1.002f;p[2][3]=-1;p[3][2]=-20;}
void setOrtho(){auto&p=gSP.matrix.projection;std::fill(&p[0][0],&p[0][0]+16,0);p[0][0]=2.f/320;p[1][1]=2.f/240;p[2][2]=-1;p[3][3]=1;p[3][0]=p[3][1]=-1;}
int main(){std::array<u8,64>header{};HEADER=header.data();uint32_t crc=0xa03cf036;std::memcpy(HEADER+0x10,&crc,4);crc=0xbcc1c5d2;std::memcpy(HEADER+0x14,&crc,4);HEADER[0x3e^3]='P';_putenv_s("RMG_XR_NATIVE_BILLBOARDS","1");VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=0x300000;gDP.depthImageAddress=0x350000;gDP.otherMode.cycleType=G_CYC_1CYCLE;gDP.colorImage.width=320;gDP.colorImage.address=0x300000;gDP.depthImageAddress=0x350000;gDP.otherMode.cycleType=G_CYC_1CYCLE;int count=0;SPVertex vertices[3]{};Params p;p.vertices=vertices;
 auto&m=gSP.matrix.modelView[0];m[0][0]=m[1][1]=m[2][2]=m[3][3]=1;m[3][0]=1000;m[3][2]=-100;setPerspective();
 auto build=[&](float lo,float hi){float positions[3][3]={{1000,lo,-100},{1100,lo,-100},{1000,hi,-100}};
  for(int i=0;i<3;++i){float out[4]{};float point[4]={positions[i][0],positions[i][1],positions[i][2],1};for(int r=0;r<4;++r)for(int c=0;c<4;++c)out[r]+=gSP.matrix.projection[c][r]*point[c];vertices[i].x=out[0];vertices[i].y=out[1];vertices[i].z=out[2];vertices[i].w=out[3];vertices[i].modify=0;}};
 build(-9,800);auto tree=DetectBillboard(p);assert(tree.active&&ensures==1&&gHeadPositionGame[0]==15);assert(std::abs(tree.transform[5]-1)<1e-6f);++count;
 build(-49,49);auto body=DetectBillboard(p);assert(body.active&&body.transform[5]<1);++count;
 const int old=ensures;p.rmgxrRoute=2;assert(!DetectBillboard(p).active&&ensures==old);++count;p.rmgxrRoute=1;
 gSP.geometryMode=G_LIGHTING;assert(!DetectBillboard(p).active&&ensures==old);++count;gSP.geometryMode=0;
 combiner.texture=false;assert(!DetectBillboard(p).active);++count;combiner.texture=true;
 vertices[0].modify=MODIFY_XY;assert(!DetectBillboard(p).active);++count;vertices[0].modify=0;
 vertices[0].z+=100;assert(!DetectBillboard(p).active);++count;build(-49,49);
 m[0][2]=.1f;assert(!DetectBillboard(p).active);++count;m[0][2]=0;
 u16 invalid[3]={0,1,99};p.elements=invalid;p.elementsCount=3;assert(!DetectBillboard(p).active);++count;
 u16 indices[3]={0,1,2};p.elements=indices;assert(DetectBillboard(p).active);++count;
 setOrtho();assert(!DetectBillboard(p).active);assert(rmgxr::overlay::PixelUI());++count;
 assert(rmgxr::overlay::HudRect(20,20,36,36,true,false,false));++count;
 assert(!rmgxr::overlay::HudRect(0,0,320,240,true,false,false));++count;
 assert(!rmgxr::overlay::HudRect(20,20,36,36,true,true,false));++count;
 assert(!rmgxr::overlay::HudRect(20,20,36,36,true,false,true));++count;
 vertices[0].x=-.5f;vertices[0].y=.5f;vertices[1].x=0;vertices[1].y=.5f;vertices[2].x=0;vertices[2].y=0;for(auto&v:vertices){v.w=1;v.modify=0;}
 assert(rmgxr::overlay::HudTriangles(p));++count;
 gSP.geometryMode=G_ZBUFFER;assert(rmgxr::overlay::HudTriangles(p));++count;gSP.geometryMode=0;
 setPerspective();assert(rmgxr::overlay::HudRect(20,20,36,36,true,false,false)&&!rmgxr::overlay::HudTriangles(p));++count;
 std::cout<<count<<" actual billboard/HUD detection cases PASS: small split batches, current head, perspective/ortho separation, modified/lit/tilted/index guards\n";
}
