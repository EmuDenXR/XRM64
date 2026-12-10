#include "CachedStereoPolicy.h"
#include <cassert>
#include <iostream>
int main(){namespace c=rmgxr::cached_color_depth;c::Producer p;assert(!p.Matches(1,2,3));p.serial=1;p.game=2;p.color=4;p.depth=3;assert(p.Matches(1,2,3));assert(!p.Matches(2,2,3)&&!p.Matches(1,3,3)&&!p.Matches(1,2,4));p.color=3;assert(!p.Matches(1,2,3));
 rmgxr::camera::Matrix m{};m[0]=m[5]=m[10]=m[15]=1;m[12]=6324;m[13]=-355;m[14]=6504;auto saved=m;rmgxr::camera::Matrix inv{};assert(c::Inverse(m,inv));const auto product=rmgxr::camera::Multiply(m,inv);for(unsigned i=0;i<16;++i)assert(std::abs(product[i]-(i%5==0?1.f:0.f))<.0001f);assert(c::SameProjection(saved,m.data()));m[12]+=2;assert(!c::SameProjection(saved,m.data()));m={};assert(!c::Inverse(m,inv));m=saved;m[1]=NAN;assert(!c::Inverse(m,inv)&&!c::SameProjection(saved,m.data()));
 std::cout<<"Cached stereo policy PASS: current producer generation/game/depth pairing, actor/foreign targets excluded; inverse and source projection guards\n";
}
