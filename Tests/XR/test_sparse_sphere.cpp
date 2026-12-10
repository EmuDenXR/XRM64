#include "RMGXRSparseSphere.h"
#include <cassert>
#include <iostream>
using namespace rmgxr;
float Dot(const sparse_sphere::Vector&a,const sparse_sphere::Vector&b){float d=0;for(unsigned i=0;i<3;++i)d+=a[i]*b[i];return d;}
int main(){
 std::array<unsigned,6>caps{};unsigned total=0;const float limit=std::cos(15.f*3.14159265359f/180);
 for(unsigned iy=0;iy<32;++iy)for(unsigned ix=0;ix<32;++ix)for(unsigned copy=0;copy<36;++copy){const auto b=sparse_sphere::Sample((ix+.5f)/32,(iy+.5f)/32,3,copy);assert(std::abs(Dot(b.d,b.d)-1)<1e-5f&&std::abs(Dot(b.x,b.x)-1)<1e-5f&&std::abs(Dot(b.y,b.y)-1)<1e-5f);assert(std::abs(Dot(b.d,b.x))<1e-5f&&std::abs(Dot(b.d,b.y))<1e-5f&&std::abs(Dot(b.x,b.y))<1e-5f);for(unsigned a=0;a<3;++a){caps[a*2]+=b.d[a]>limit;caps[a*2+1]+=b.d[a]<-limit;}++total;}
 const float expected=total*(1-limit)*.5f;for(unsigned n:caps)assert(std::abs(n-expected)<expected*.08f);
 for(float v:{.13f,.47f,.81f})for(bool horizontal:{false,true})for(unsigned i=0;i<36;++i){const auto a=sparse_sphere::Sample(horizontal?.999999f:v,horizontal?v:.999999f,3,i);float nearest=1e9f;for(unsigned j=0;j<36;++j){const auto b=sparse_sphere::Sample(horizontal?.000001f:v,horizontal?v:.000001f,3,j);float d=0;for(unsigned k=0;k<3;++k)d+=(a.d[k]-b.d[k])*(a.d[k]-b.d[k]);nearest=std::min(nearest,d);}assert(nearest<1e-8f);}
 const float angle=.2f,c=std::cos(angle),s=std::sin(angle),px=13,py=-7;const sparse_motion::Pose p{c,s,160-c*160+s*120+c*px-s*py,120-s*160-c*120+s*px+c*py};const auto pan=sparse_sphere::Pan(p,320,240);assert(std::abs(pan[0]-px)<1e-4f&&std::abs(pan[1]-py)<1e-4f);const auto rotation=sparse_sphere::Rotation(p,320,240,7,5);for(unsigned col=0;col<3;++col){float length=0;for(unsigned r=0;r<3;++r)length+=rotation[col*4+r]*rotation[col*4+r];assert(std::abs(length-1)<1e-5f);}
 std::cout<<"Sparse equal-area sphere PASS:36864 directions/unit tangent frames, six15deg cap densities within8percent of equal solid angle, periodic seam sets and rigid pan/roll decomposition\n";
}
