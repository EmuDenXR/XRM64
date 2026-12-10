#include "RMGXRDepthVolume.h"
#include <cassert>
#include <iostream>
int main(){
 struct V{float x=0,y=0,z=0,w=1,r=0,g=0,b=0,a=.6f;unsigned modify=0;};
 struct P{V*vertices;unsigned verticesCount=0;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0;};
 V v[12]{};for(unsigned i=0;i<12;++i){v[i].x=i%3;v[i].y=i/3;v[i].w=i<6?1:100;}
 P p{v,12};using namespace rmgxr::depth_volume;const auto tag=Describe(p,true);assert(tag.key&&tag.alpha==.6f);assert(!Describe(p,false).key);
 Pair pair;pair.Begin(tag,10,7);assert(pair.Matches(tag,10,7)&&!pair.Matches(tag,11,7)&&!pair.Matches(tag,10,8));v[0].x+=1;assert(!pair.Matches(Describe(p,true),10,7));v[0].x-=1;
 v[0].r=1;assert(!Describe(p,true).key);v[0].r=0;v[0].a=1;assert(!Describe(p,true).key);v[0].a=.6f;v[0].modify=1;assert(!Describe(p,true).key);v[0].modify=0;
 for(auto&x:v)x.w=1;assert(!Describe(p,true).key);pair.Reset();assert(!pair.Matches(tag,10,7));
 {Scope scope(tag);assert(current.key==tag.key);}assert(!current.key);
 std::cout<<"Depth volume pairing PASS: finite black translucent elongated mesh only, exact referenced geometry, same source frame/owner, changed mesh/color/alpha/modified/ordinary geometry rejection and scope reset\n";
}
