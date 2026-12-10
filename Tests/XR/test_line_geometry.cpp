#include "RMGXRLineGeometry.h"
#include <cassert>
#include <limits>
#include <iostream>
struct V{float x,y,z,w;unsigned modify;};
int main(){float p[16]{};p[11]=-1;using rmgxr::line_geometry::World;V v[2]={{-20,40,80,100,0},{30,-40,120,140,0}};assert(World(v,p));assert(!World<V>(nullptr,p));p[11]=0;assert(!World(v,p));p[3]=-1;assert(World(v,p));
for(unsigned m:{1U,255U,256U,65535U}){v[0].modify=m;assert(!World(v,p));}v[0].modify=0;v[1].w=0;assert(!World(v,p));v[1].w=-140;assert(World(v,p));v[1].x=std::numeric_limits<float>::infinity();assert(!World(v,p));std::cout<<"Line geometry PASS: homogeneous world endpoints, modified XY/Z, finite/zero-W guards; behind-camera endpoints retain normal clipping\n";}
