#include "RMGXRDirectRasterMapping.h"
#include <cassert>
#include <iostream>
#include <limits>
int main(){
 namespace r=rmgxr::raster_mapping;
 const int viewport[]{0,0,100,100},scissor[]{0,0,100,100};
 const r::Transform source{1,1,0,0};std::array<float,16>m{};m[0]=m[5]=m[10]=m[15]=1;
 assert((r::ProjectScissor(viewport,scissor,source,m.data(),100,100)==std::array<int,4>{0,0,100,100}));
 unsigned checked=0;
 for(float wx:{-1.2f,0.f,1.2f})for(float wy:{-1.2f,0.f,1.2f}){
  m[0]=m[5]=.3f;m[15]=.6f;m[3]=wx;m[7]=wy;
  auto box=r::ProjectScissor(viewport,scissor,source,m.data(),100,100);
  assert(box[2]>0&&box[3]>0);
  // Independent projected interior samples must all lie inside the scissor.
  for(int iy=-100;iy<=100;++iy)for(int ix=-100;ix<=100;++ix){double x=ix/100.,y=iy/100.,w=.6+wx*x+wy*y;if(w<=1e-5)continue;double px=.3*x/w,py=.3*y/w;if(std::abs(px)>=.99999||std::abs(py)>=.99999)continue;double sx=(px*.5+.5)*100,sy=(py*.5+.5)*100;assert(sx>=box[0]-.001&&sx<=box[0]+box[2]+.001&&sy>=box[1]-.001&&sy<=box[1]+box[3]+.001);++checked;}
 }
 m={};m[0]=m[5]=1;m[15]=-1;assert(r::ProjectScissor(viewport,scissor,source,m.data(),100,100)[2]==0);
 m[15]=1;m[0]=std::numeric_limits<float>::quiet_NaN();assert(r::ProjectScissor(viewport,scissor,source,m.data(),100,100)[2]==0);
 std::cout<<checked<<" projected scissor sample checks PASS: visible partial plane survives corner crossing; behind/nonfinite rejected\n";
}
