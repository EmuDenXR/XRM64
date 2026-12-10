#include "RMGXRNativeEyeCull.h"
#include <cassert>
#include <iostream>
#include <random>
#include <vector>
using Matrix=std::array<float,16>;
struct Params{const SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0,mode=4;};
Matrix identity(){Matrix m{};m[0]=m[5]=m[10]=m[15]=1;return m;}
// Independent homogeneous polygon clipping oracle, no expanded bounds.
bool clipped(const SPVertex*v,const Matrix&m){
 std::vector<std::array<double,4>>p;
 for(unsigned i=0;i<3;++i){std::array<double,4>q{};const double x[]{v[i].x,v[i].y,v[i].z,v[i].w};for(int r=0;r<4;++r)for(int c=0;c<4;++c)q[r]+=double(m[c*4+r])*x[c];p.push_back(q);}
 for(unsigned plane=0;plane<6;++plane){std::vector<std::array<double,4>>out;if(p.empty())return true;auto distance=[&](const auto&q){return q[3]+(plane%2?-q[plane/2]:q[plane/2]);};
  for(unsigned i=0;i<p.size();++i){auto a=p[i],b=p[(i+1)%p.size()];double da=distance(a),db=distance(b);if(da>=0)out.push_back(a);if((da>=0)!=(db>=0)){double t=da/(da-db);std::array<double,4>q{};for(int k=0;k<4;++k)q[k]=a[k]+t*(b[k]-a[k]);out.push_back(q);}}p=std::move(out);
 }return p.empty();
}
int main(){using namespace rmgxr::eye_cull;std::array<Matrix,2>m{identity(),identity()};assert((Visible(m)==std::array<bool,2>{true,true}));
 SPVertex v[4]{};for(auto&x:v){x.w=1;x.x=2;}Params p{v,3};
 {Scope scope(p);assert((Visible(m)==std::array<bool,2>{false,false}));
  for(auto&x:v)x.x=1.01f;assert((Visible(m)==std::array<bool,2>{true,true}));
  v[0].x=-2;v[1].x=2;v[2].x=0;assert((Visible(m)==std::array<bool,2>{true,true}));
  for(auto&x:v){x.x=1.3f;}m[0][12]=-1.3f;assert((Visible(m)==std::array<bool,2>{true,false}));m[0]=identity();
  v[1].modify=1;assert((Visible(m)==std::array<bool,2>{true,true}));v[1].modify=0;
  v[1].x=std::numeric_limits<float>::infinity();assert((Visible(m)==std::array<bool,2>{true,true}));v[1].x=2;
  m[1][0]=std::numeric_limits<float>::quiet_NaN();assert((Visible(m)==std::array<bool,2>{true,true}));m[1]=identity();
  Params invalid=p;invalid.mode=1;{Scope inner(invalid);assert((Visible(m)==std::array<bool,2>{true,true}));}assert((Visible(m)==std::array<bool,2>{false,false}));
 }
 for(auto&x:v){x={};x.w=1;x.x=2;}v[3].x=0;unsigned short ix[]{0,1,2};Params indexed{v,4,ix,3,0x1403};{Scope scope(indexed);assert((Visible(m)==std::array<bool,2>{false,false}));ix[1]=9;assert((Visible(m)==std::array<bool,2>{true,true}));}
 unsigned char bytes[]{0,1,2};indexed.elements=bytes;indexed.elementsType=0x1401;{Scope scope(indexed);assert((Visible(m)==std::array<bool,2>{false,false}));}
 std::mt19937 random(71523);std::uniform_real_distribution<float>f(-4,4);unsigned rejected=0;
 for(unsigned n=0;n<12000;++n){SPVertex t[3]{};for(auto&x:t){x.x=f(random);x.y=f(random);x.z=f(random);x.w=1;}std::array<Matrix,2>a{identity(),identity()};for(auto&matrix:a){matrix[0]=.5f+std::abs(f(random));matrix[5]=.5f+std::abs(f(random));matrix[10]=.5f+std::abs(f(random));matrix[12]=f(random);matrix[13]=f(random);matrix[14]=f(random);matrix[11]=f(random)*.5f;}
  Params q{t,3};Scope scope(q);auto visible=Visible(a);for(unsigned eye=0;eye<2;++eye)if(!visible[eye]){++rejected;assert(clipped(t,a[eye]));}
 }assert(rejected>1000);assert(current==nullptr);
 std::cout<<"Native eye cull PASS:12000two-eye cases checked against independent homogeneous clipping; margins, edge crossing, indices, invalid/modified input and nested lifetime retained\n";
}
