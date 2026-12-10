#include "gSP.h"
#include "RMGXRWorldAimSurface.h"
#include "fixtures/room_light.h"
#include "fixtures/directional_intensity.h"
#include "fixtures/target_cursor.h"
#include "fixtures/directional_cursor.h"
#include <cassert>
#include <iostream>
struct Params{const room_light_fixture::Vertex*vertices;unsigned verticesCount;void*elements=nullptr;unsigned elementsCount=0,elementsType=0;};
int main(){using namespace rmgxr;using namespace screen_attachment;using namespace room_light_fixture;
 camera::Matrix identity{};for(unsigned i=0;i<4;++i)identity[i*5]=1;std::array<camera::Matrix,2>out{};WorldSurfaceBank bank;
 gDPCombine combine{};combine.mux=0x39ff9bffff36ff7fULL;gDPInfo::OtherMode mode{};mode._u64=0x802c4f00504340ULL;
 View view;view.colour=1;view.depth=2;view.viewport={160,110,.499023438f,160,110,.499023438f};unsigned accepted=0;
 for(const auto*frame:{frame0,frame1,frame2,frame3,frame4,frame5,frame6,frame7}){++view.frame;
  for(unsigned i=frame[0];i<frame[0]+frame[1];++i){const auto&b=batches[i];std::copy_n(projections[b.camera],16,view.projection.begin());bank.Observe(view,Params{vertices+b.first,b.count},{identity,identity});}
  std::copy_n(projections[0],16,view.projection.begin());
  for(unsigned i=frame[2];i<frame[2]+frame[3];++i){float x,y;assert(IntensityEmitter(Params{lights[i],4},combine,mode,colours[i],x,y));assert(bank.Emitter(view,x,y,out));LightQuad complete;assert(CompleteLightMask(Params{lights[i],4},complete));
   const auto&v=lights[i];const float dx=(v[1].x-v[0].x)/(v[1].s0-v[0].s0),dy=(v[2].y-v[0].y)/(v[2].t0-v[0].t0);
   for(const auto&q:complete){assert(std::abs(q.position[0]-(x+q.uv[0]*dx))<.0001f);assert(std::abs(q.position[1]-(y+q.uv[1]*dy))<.0001f);assert(std::abs(q.uv[0])==64&&std::abs(q.uv[1])==64);}assert(out[0][14]>0&&out[0][14]<1);++accepted;}
 }
 WorldAimSurface::Triangle crossing{};crossing.w[0]=crossing.w[2]=1;crossing.w[1]=-1;
 assert(WorldAimSurface::Inside(crossing,1,-.2f,.2f));assert(!WorldAimSurface::Inside(crossing,0,1,0));
 auto stale=view;++stale.frame;assert(!bank.Emitter(stale,160,20,out));stale=view;++stale.colour;assert(!bank.Emitter(stale,160,20,out));assert(!bank.Emitter(view,-1000,20,out));
 float x,y;auto m=mode;m.depthCompare=1;assert(!IntensityEmitter(Params{lights[0],4},combine,m,colours[0],x,y));m=mode;m.depthUpdate=1;assert(!IntensityEmitter(Params{lights[0],4},combine,m,colours[0],x,y));auto c=combine;c.aRGB1=3;assert(!IntensityEmitter(Params{lights[0],4},c,mode,colours[0],x,y));const float red[]{1,0,0,1};assert(!IntensityEmitter(Params{lights[0],4},combine,mode,red,x,y));
 auto wrongLens=view;wrongLens.projection[0]*=2;assert(!bank.Emitter(wrongLens,160,20,out));
 wrongLens=view;wrongLens.projection[8]=.25f;assert(!bank.Emitter(wrongLens,160,20,out));
 bank.Reset();assert(!bank.Emitter(view,160,20,out));
 for(unsigned i=0;i<5;++i){view.projection[0]=1+i*.1f;bank.Observe(view,Params{vertices,3},{identity,identity});}assert(bank.overflow&&!bank.Emitter(view,160,20,out));
 std::cout<<"Room light PASS:"<<accepted<<" captured clipped I masks find current opaque emitter depth across room/actor camera switches; stale target/frame, depth, tinted/non-optical equations and missing geometry decline\n";
 for(const auto&r:directional_intensity_fixture::rows){gDPCombine c{};c.mux=r.combine;gDPInfo::OtherMode m{};m._u64=r.mode;struct P{const directional_intensity_fixture::Vertex*vertices;unsigned verticesCount;}p{r.vertices,4};assert(DirectionalIntensityMask(p,c,m,320,240));LightQuad q;assert(CompleteLightMask(p,q));
  for(const auto&v:q){const float dx=(r.vertices[1].x-r.vertices[0].x)/(r.vertices[1].s0-r.vertices[0].s0),dy=(r.vertices[2].y-r.vertices[0].y)/(r.vertices[2].t0-r.vertices[0].t0);const float cx=r.vertices[0].x-r.vertices[0].s0*dx,cy=r.vertices[0].y-r.vertices[0].t0*dy;assert(std::abs(v.position[0]-(cx+v.uv[0]*dx))<.0001f);assert(std::abs(v.position[1]-(cy+v.uv[1]*dy))<.0001f);}
  m.depthCompare=1;assert(!DirectionalIntensityMask(p,c,m,320,240));m.depthCompare=0;c.mA0=1;assert(!DirectionalIntensityMask(p,c,m,320,240));
 }
 std::cout<<"Directional intensity PASS: actual two-cycle TEXEL1 mask, signed UV completion preserves optical centre; depth/wrong-texture alpha equations decline\n";

 {
  WorldSurfaceBank surfaces;View source;source.frame=14797;source.colour=894976;source.depth=4040704;source.viewport={145,105,.499023438f,160,120,.499023438f};
  struct V{float x,y,z,w;unsigned modify=0;};struct P{V*vertices;unsigned verticesCount;void*elements=nullptr;unsigned elementsCount=0,elementsType=0;};
  for(const auto&b:target_cursor_fixture::opaque){std::copy_n(b.p,16,source.projection.begin());V v[6]{};for(unsigned i=0;i<b.count;++i){v[i].x=b.clip[i][0];v[i].y=b.clip[i][1];v[i].z=b.clip[i][2];v[i].w=b.clip[i][3];}std::array<camera::Matrix,2>native;for(unsigned e=0;e<2;++e)std::copy_n(b.native[e],16,native[e].begin());surfaces.Observe(source,P{v,b.count},native);}
  unsigned hits=0;for(const auto&clips:target_cursor_fixture::cursors){std::array<float,4>r{1e9f,1e9f,-1e9f,-1e9f};for(const auto&v:clips){float x=v[0]*145+160,y=-v[1]*105+120;r[0]=std::min(r[0],x);r[1]=std::min(r[1],y);r[2]=std::max(r[2],x);r[3]=std::max(r[3],y);}
   View consumer=source;consumer.projection={};consumer.projection[0]=.00694274902f;consumer.projection[5]=.00961303711f;consumer.projection[10]=-1;consumer.projection[15]=1;std::array<camera::Matrix,2>out;
   if(surfaces.CursorSurface(consumer,r,out)){++hits;const float x=(r[0]+r[2])/2,y=(r[1]+r[3])/2;const float w=out[0][3]*x+out[0][7]*y+out[0][15];assert(w>0);assert(std::abs((out[0][2]*x+out[0][6]*y+out[0][14])/w)<1);}
   auto stale=consumer;++stale.frame;assert(!surfaces.CursorSurface(stale,r,out));stale=consumer;++stale.colour;assert(!surfaces.CursorSurface(stale,r,out));assert(!surfaces.CursorSurface(consumer,{0,0,200,200},out));
  }
  assert(hits==4);std::cout<<"Target cursor capture PASS:4 exact pixel-camera target boxes find same-frame native surface across camera banks; stale/target/oversize guards\n";
 }

 {unsigned total=0,rays=0;
  for(const auto&frame:directional_cursor_fixture::frames){WorldSurfaceBank surfaces;View source;source.frame=21378;source.colour=frame.colour;source.depth=frame.depth;source.viewport={145,105,.499023438f,160,120,.499023438f};
   struct V{float x,y,z,w;unsigned modify=0;};struct P{V*vertices;unsigned verticesCount;void*elements=nullptr;unsigned elementsCount=0,elementsType=0;};
   for(unsigned j=0;j<frame.count;++j){const auto&b=frame.batches[j];std::copy_n(b.p,16,source.projection.begin());V v[6]{};for(unsigned i=0;i<b.count;++i){v[i].x=b.clip[i][0];v[i].y=b.clip[i][1];v[i].z=b.clip[i][2];v[i].w=b.clip[i][3];}std::array<camera::Matrix,2>native;for(unsigned e=0;e<2;++e)std::copy_n(b.native[e],16,native[e].begin());surfaces.Observe(source,P{v,b.count},native);}
   for(unsigned j=0;j<frame.cursorCount;++j){const auto&c=frame.cursors[j];std::array<float,4>r{1e9f,1e9f,-1e9f,-1e9f};for(const auto&v:c.clip){float x=v[0]*145+160,y=-v[1]*105+120;r[0]=std::min(r[0],x);r[1]=std::min(r[1],y);r[2]=std::max(r[2],x);r[3]=std::max(r[3],y);}std::array<camera::Matrix,2>out;if(!surfaces.CursorSurface(source,r,out)){assert(surfaces.CursorDirection(source,out));++rays;for(unsigned e=0;e<2;++e)for(unsigned k=0;k<4;++k)assert(std::abs(out[e][k*4+2]-out[e][k*4+3]*.9999f)<1e-6f);}++total;
    auto stale=source;++stale.frame;assert(!surfaces.CursorDirection(stale,out));
   }
  }
  assert(total==3&&rays>0);std::cout<<"Captured directional aim PASS: blue diamond and2 central ring poses use live surface or proven infinity ray; empty-sky/stale guards\n";
 }

}
