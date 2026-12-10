#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
#include <vector>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
struct Params{bool rmgxrScreenSpace=true,rmgxrScreenBackdrop=false;SPVertex*vertices;unsigned verticesCount=4;void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403;};
int main(){namespace o=rmgxr::overlay;_putenv_s("RMG_XR_SHARED_2D","1");
 VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=1432768;gDP.depthImageAddress=2128064;
 const float projection[]={2.06060791f,0,0,0,0,2.74746704f,0,0,0,0,-1.01612854f,-1,0,0,-253.694595f,-170.302704f};std::copy(projection,projection+16,&gSP.matrix.projection[0][0]);
 gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;gSP.viewport.vscale[2]=gSP.viewport.vtrans[2]=.499023438f;
 gSP.texture.on=1;gSP.textureTile[0]=&gDP.tiles[0];gSP.textureTile[1]=&gDP.tiles[1];gDP.tiles[0].textureMode=gDP.tiles[1].textureMode=TEXTUREMODE_NORMAL;
 rmgxr::screen_object::Plane seed;o::gScreenObjectRows.Configure(seed,o::ScreenObjectGame(),320,240,projection);seed.pending=1;seed.planarWitness=true;
 for(float x:{18.75f,48.75f,77.75f,106.75f})seed.Record({x,11.75f,x+23,31.75f});assert(o::gScreenObjectRows.Observe(seed));
 struct Sample{unsigned draw,geometry;u64 mode;unsigned modify;float l,t,r,b,w,z;unsigned tw,tf,ts;u64 mux;};
 const Sample dense[]={{144,0,0x2c3000504245ULL,4294967295,241.25f,121.5f,304.25f,152.5f,1.0f,0.0f,128,0,2,0x1830b2615566db6dULL},{145,0,0x2c3000504245ULL,4294967295,320.25f,121.5f,383.25f,152.5f,1.0f,0.0f,128,0,2,0x1830b2615566db6dULL},{146,0,0x2c3000504245ULL,4294967295,-127.5f,121.5f,-64.5f,152.5f,1.0f,0.0f,128,0,2,0x1830b2615566db6dULL},{147,0,0xac3000504245ULL,4294967295,101.0f,159.0f,124.0f,179.0f,1.0f,0.0f,63,0,2,0x1832ba6511749249ULL},{148,0,0x2c3000504245ULL,4294967295,107.25f,199.0f,118.0f,204.25f,1.0f,0.0f,64,0,2,0x1830b2615566db6dULL},{149,0,0xac3000504245ULL,4294967295,98.0f,170.5f,129.0f,201.5f,1.0f,0.0f,128,0,2,0x18fffffffffcf279ULL},{150,0,0xac3000504245ULL,4294967295,187.25f,47.75f,223.75f,82.0f,1.0f,0.0f,128,0,2,0x18fffffffffcf279ULL},{151,0,0xac3000504245ULL,4294967295,-240.5f,46.75f,-202.5f,82.25f,1.0f,0.0f,128,0,2,0x18fffffffffcf279ULL},{152,0,0xac3000504245ULL,4294967295,457.5f,63.0f,495.75f,98.75f,1.0f,0.0f,128,0,2,0x18fffffffffcf279ULL},{153,0,0xac3000504245ULL,4294967295,260.25f,119.0f,277.5f,136.25f,1.0f,0.0f,128,0,2,0x1830b2615566db6dULL},{154,0,0xac3000504245ULL,4294967295,260.25f,119.0f,277.5f,136.25f,1.0f,0.0f,128,0,2,0x1830b2615566db6dULL},{155,0,0xac3000504245ULL,4294967295,255.5f,119.0f,272.75f,136.25f,1.0f,0.0f,128,0,2,0x1830b2615566db6dULL},{156,0,0xac3000504245ULL,4294967295,237.75f,118.5f,255.75f,136.5f,1.0f,0.0f,128,0,2,0x1830b2615566db6dULL},{157,0,0xac3000504245ULL,4294967295,230.75f,118.5f,248.75f,136.5f,1.0f,0.0f,128,0,2,0x1830b2615566db6dULL},{158,0,0xac3000504245ULL,4294967295,205.5f,117.0f,226.5f,138.0f,1.0f,0.0f,128,0,2,0x1830b2615566db6dULL},{159,0,0x2c3000504245ULL,4294967295,196.25f,134.0f,211.75f,141.5f,1.0f,0.0f,64,0,2,0x1830b2615566db6dULL},{160,516,0x8ac000f0a7008ULL,0,64.8699036f,-30.771246f,102.784515f,2.19785643f,330.037292f,254.715164f,1,2,2,0x38127e24fffff3f9ULL},{162,516,0x8ac000f0a7008ULL,0,68.1668243f,-48.3547668f,106.081436f,-10.9897842f,330.037292f,254.715164f,1,2,2,0x38127e24fffff3f9ULL},{164,516,0x8ac000f0a7008ULL,0,71.4637527f,-35.1671257f,109.378357f,2.19785643f,330.037292f,254.715164f,1,2,2,0x38127e24fffff3f9ULL},{166,516,0x8ac000f0a7008ULL,0,51.6822166f,-19.7815456f,106.081436f,39.5628357f,330.037292f,254.715164f,1,2,2,0x38127e24fffff3f9ULL},{168,516,0x8ac000f0a7008ULL,0,79.7060547f,-41.7609482f,117.620667f,-10.9897842f,330.037292f,254.715164f,1,2,2,0x38127e24fffff3f9ULL},{170,516,0x8ac000f0a7008ULL,0,78.0575943f,-32.9691849f,115.972206f,2.19785643f,330.037292f,254.715164f,1,2,2,0x38127e24fffff3f9ULL},{172,0,0xac3000504245ULL,4294967295,280.25f,99.5f,327.25f,140.5f,1.0f,0.0f,252,0,2,0x18fffffffffcf279ULL},{173,0,0xac3000504245ULL,4294967295,18.75f,11.75f,41.75f,31.75f,1.0f,0.0f,12,0,2,0x1830b2615566db6dULL},{174,0,0xac3000504245ULL,4294967295,48.75f,11.75f,71.75f,31.75f,1.0f,0.0f,12,0,2,0x1830b2615566db6dULL},{175,0,0xac3000504245ULL,4294967295,77.75f,11.75f,100.75f,31.75f,1.0f,0.0f,12,0,2,0x1830b2615566db6dULL},{176,0,0xac3000504245ULL,4294967295,106.75f,11.75f,129.75f,31.75f,1.0f,0.0f,12,0,2,0x1830b2615566db6dULL}};
 for(unsigned repeat=0;repeat<32;++repeat){o::gSharedPhase.Reset();o::gSharedPhase.Backdrop();unsigned drains=0,visiblePrefix=0;std::vector<unsigned>world,lateHud;
  for(const auto&s:dense){SPVertex v[4]{};Params p{bool(s.modify),false,v};gSP.geometryMode=s.geometry;gDP.otherMode._u64=s.mode;gDP.combine.mux=s.mux;gDP.textureImage.width=s.tw;gDP.textureImage.format=s.tf;gDP.textureImage.size=s.ts;
   for(unsigned i=0;i<4;++i){v[i].x=(i&1)?s.r:s.l;v[i].y=(i&2)?s.b:s.t;v[i].w=s.w;v[i].z=s.z;v[i].modify=s.modify;}
   o::ObserveScreenObjectNative(p);const bool scene=o::ScreenObjectWorld(p);
   if(s.modify){if(scene)world.push_back(s.draw);else if(o::ScreenQuadUI(p)){if(!o::gSharedPhase.world)++visiblePrefix;else lateHud.push_back(s.draw);}}
   else{o::gSharedPhase.World();auto&plane=o::gSharedPhase.screenObjects;if(plane.active&&!plane.drained){assert(plane.stablePass&&!plane.ambiguous&&plane.pending==12&&visiblePrefix==12);plane.drained=true;++drains;}}
  }
  assert(drains==1&&(world==std::vector<unsigned>{172})&&(lateHud==std::vector<unsigned>{173,174,175,176}));
 }
 // Dense first frame may learn, without expanding the small spatial fallback.
 rmgxr::screen_object::Plane first;for(unsigned i=0;i<12;++i)first.Pending(1,projection,100,120);
 assert(!first.ambiguous&&!first.Native(1,projection,.77f,105,115,8)&&first.planarWitness);
 for(float x:{18.75f,48.75f,77.75f,106.75f})first.Record({x,11.75f,x+23,31.75f});assert(o::gScreenObjectRows.Observe(first));
 // Learned prefixes use a summary, preserve live depth and stay bounded.
 for(unsigned count:{8U,9U,12U,64U,192U}){rmgxr::screen_object::Plane q;q.stablePass=true;
  for(unsigned i=0;i<count;++i)q.Pending(1,projection,40+i*.5f,50+i*.5f);
  assert(q.pending==count&&!q.ambiguous&&q.Native(1,projection,.75f,100,120,8)&&q.depth==.75f);
  assert(q.top==40&&q.bottom>=50+(count-1)*.5f);q.Pending(1,projection,0,10);assert(q.pending==count);
 }
 rmgxr::screen_object::Plane overflow;overflow.stablePass=true;for(unsigned i=0;i<193;++i)overflow.Pending(1,projection,100,120);
 assert(overflow.ambiguous&&overflow.pending==192&&!overflow.Native(1,projection,.75f,100,120,8));
 std::cout<<"Dense object pass PASS:32 repetitions of captured30634 scalar envelopes;12prefix objects inherit fresh native plane once;final object172 world, HUD173..176 retained;8/9/12/64/192 summary boundaries,193 fails closed;dense untrained frame can learn without unsafe fallback indexing\n";
}
