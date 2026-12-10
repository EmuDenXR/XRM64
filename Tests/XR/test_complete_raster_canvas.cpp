#include "RMGXRCompleteRasterCanvas.h"
#include <cassert>
#include <iostream>
struct Vertex{float x,y,z,w;unsigned modify=0;};
struct Params{Vertex*vertices;unsigned verticesCount=3,elementsCount=0,elementsType=0;void*elements=nullptr;};
int main(){
 rmgxr::raster_canvas::Tracker t;std::array<float,4>clip{0,0,640,480};
 t.World(11); // Hidden producer: must not invalidate a different target's menu.
 for(unsigned y=0;y<480;y+=32)for(unsigned x=0;x<640;x+=32)t.Rect(22,640,480,{float(x),float(y),float(x+32),float(y+32)},clip);
 assert(t.Complete(22,640,480)&&!t.Complete(11,640,480));
 t.World(22);assert(!t.Complete(22,640,480));t.Reset();assert(!t.Complete(22,640,480));
 for(unsigned y=0;y<480;y+=32)for(unsigned x=0;x<640;x+=32)if(x!=608||y!=0)t.Rect(22,640,480,{float(x),float(y),float(x+32),float(y+32)},clip);
 assert(!t.Complete(22,640,480));t.Rect(22,640,480,{608,0,640,32},clip);assert(t.Complete(22,640,480));
 t.Reset();for(unsigned i=0;i<300;++i)t.Rect(22,640,480,{0,0,32,32},clip);assert(!t.Complete(22,640,480));
 t.Reset();for(unsigned y=0;y<480;y+=32)for(unsigned x=0;x<640;x+=32)t.Rect(22,640,480,{float(x),float(y),float(x+32),float(y+32)},{0,0,608,480});assert(!t.Complete(22,640,480));
 t.Reset();for(unsigned y=0;y<480;y+=32)for(unsigned x=192;x<640;x+=32)t.Rect(22,640,480,{float(x),float(y),float(x+32),float(y+32)},clip);
 Vertex v[]{{-171,334,386.533783f,578.99115f},{171,334,386.533783f,578.99115f},{0,300,386.533783f,578.99115f}};Params p{v};
 assert(!t.Complete(22,640,480));for(int i=0;i<3;++i)assert(t.FlatLayer(22,p));assert(t.Complete(22,640,480));
 v[0].w+=1;assert(!t.FlatLayer(22,p));t.World(22);assert(!t.Complete(22,640,480));
 t.Reset();v[0].w-=1;assert(t.FlatLayer(22,p));for(auto&q:v)q.w+=1;assert(!t.FlatLayer(22,p));
 std::cout<<"Complete raster canvas PASS: exact 640x480 tiles, growing-FBO independent, hidden producer isolation, missing upper-right cell, overlap/scissor/world/reset guards\n";
}
