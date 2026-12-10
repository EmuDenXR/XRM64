#include "RMGXRWorldAimSurface.h"
#include "fixtures/world_aim_surface.h"
#include <cassert>
#include <iostream>
struct Vertex{float x,y,z,w;unsigned modify=0;};
struct Params{Vertex*vertices;unsigned verticesCount;void*elements=nullptr;unsigned elementsCount=0,elementsType=0;};
int main(){using namespace rmgxr;using namespace screen_attachment;
 View v;v.frame=7081;v.colour=3887104;v.depth=1024;v.viewport={160,120,.499023438f,160,120,.499023438f};std::copy_n(aimProjection,16,v.projection.begin());
 camera::Matrix identity{};for(unsigned i=0;i<4;++i)identity[i*5]=1;std::array<camera::Matrix,2>clip{identity,identity},out{};
 Vertex vertices[sizeof(aimVertices)/sizeof(aimVertices[0])];for(unsigned i=0;i<std::size(vertices);++i)vertices[i]={aimVertices[i][0],aimVertices[i][1],aimVertices[i][2],aimVertices[i][3]};
 WorldAimSurface scene;scene.Observe(v,Params{vertices,unsigned(std::size(vertices))},clip);
 for(const auto&r:aimRects){assert(scene.Route(v,{r[0],r[1],r[2],r[3]},{1,0,0,.250980407f},out));const float z=out[0][2]*(r[0]+r[2])*.5f+out[0][6]*(r[1]+r[3])*.5f+out[0][14];assert(z>.973f&&z<.975f);assert(std::abs(out[0][0]-1.f/160)<1e-6f);}
 auto stale=v;++stale.frame;assert(!scene.Route(stale,{96,140,109,141},{1,0,0,.25f},out));stale=v;++stale.depth;assert(!scene.Route(stale,{96,140,109,141},{1,0,0,.25f},out));
 assert(!scene.Route(v,{96,140,109,141},{.5f,.5f,.5f,.25f},out));assert(!scene.Route(v,{96,140,109,141},{1,0,0,1},out));assert(!scene.Route(v,{0,220,100,221},{1,0,0,.25f},out));assert(!scene.Route(v,{96,140,200,141},{1,0,0,.25f},out));
 scene.Reset();assert(!scene.Route(v,{96,140,109,141},{1,0,0,.25f},out));
 WorldSurfaceBank bank;
 for(unsigned i=0;i<4;++i){auto camera=v;camera.projection[0]+=.1f*(i+1);bank.Observe(camera,Params{vertices,unsigned(std::size(vertices))},clip);}
 bank.Observe(v,Params{vertices,unsigned(std::size(vertices))},clip);assert(bank.overflow);
 for(const auto&r:aimRects)assert(bank.Route(v,{r[0],r[1],r[2],r[3]},{1,0,0,.250980407f},out));
 for(auto&q:vertices)q.modify=1;scene.Observe(v,Params{vertices,unsigned(std::size(vertices))},clip);assert(!scene.Route(v,{96,140,109,141},{1,0,0,.25f},out));
 std::cout<<"World aim surface PASS:8captured strips attach to measured same-frame opaque geometry atZ~.974 instead ofUI Z.009; stale frame/target/modified geometry and ordinary HUD rejected\n";
}
