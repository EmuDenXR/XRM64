#include "fixtures/readonly_decal.h"
#include <cassert>
#include <iostream>
int main(){namespace f=readonly_decal_fixture;namespace c=rmgxr::coplanar_layers;
 c::History h;for(auto*base:{&f::draw290,&f::draw292,&f::draw294})assert(!h.Observe(1,2,f::projection.data(),3,base->data(),6));
 assert(!h.Observe(1,2,f::projection.data(),4,f::draw527.data(),6));
 assert(h.Observe(1,2,f::projection.data(),4,f::draw527.data(),6,0,true));
 assert(!h.Observe(2,2,f::projection.data(),4,f::draw527.data(),6,0,true));
 c::History other;assert(!other.Observe(1,2,f::projection.data(),4,f::draw527.data(),6,0,true));
 other.Observe(1,2,f::projection.data(),3,f::draw290.data(),6);
 auto shifted=f::draw527;for(auto&v:shifted)v.z+=v.w*.001f;assert(!other.Observe(1,2,f::projection.data(),4,shifted.data(),6,0,true));
 c::History same;for(auto*base:{&f::draw290,&f::draw292,&f::draw294})same.Observe(1,2,f::projection.data(),4,base->data(),6);assert(!same.Observe(1,2,f::projection.data(),4,f::draw527.data(),6,0,true));
 std::cout<<"Read-only decal PASS: exact3 source backing slices + coplanar logo; old mapping declines, explicit readonly plane overlap succeeds; no empty/history-only/nonplanar/same-material proof\n";
}
