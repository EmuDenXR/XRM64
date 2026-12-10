#include "RMGXRNativeCameraMath.h"
#include <cassert>
#include <random>
#include <limits>
#include <iostream>
using Matrix=rmgxr::camera::Matrix;
// Independent general pivoted reference; production takes the analytic route
// only for an exact perspective structure, not approximate camera matrices.
bool Reference(const Matrix&p,Matrix&out){
 double a[4][8]{};for(unsigned r=0;r<4;++r){for(unsigned c=0;c<4;++c)a[r][c]=p[c*4+r];a[r][r+4]=1;}
 for(unsigned c=0;c<4;++c){unsigned pivot=c;for(unsigned r=c+1;r<4;++r)if(std::abs(a[r][c])>std::abs(a[pivot][c]))pivot=r;if(std::abs(a[pivot][c])<1e-12)return false;for(unsigned k=0;k<8;++k)std::swap(a[c][k],a[pivot][k]);const double d=a[c][c];for(unsigned k=0;k<8;++k)a[c][k]/=d;for(unsigned r=0;r<4;++r)if(r!=c){const double v=a[r][c];for(unsigned k=0;k<8;++k)a[r][k]-=v*a[c][k];}}
 for(unsigned c=0;c<4;++c)for(unsigned r=0;r<4;++r)out[c*4+r]=float(a[r][c+4]);return true;
}
int main(){
 std::mt19937 random(8701);std::uniform_real_distribution<float>unit(0,1);unsigned checked=0;
 auto check=[&](const Matrix&p){Matrix actual,reference;assert(Reference(p,reference));assert(rmgxr::camera::InversePerspective(p.data(),actual));for(unsigned i=0;i<16;++i)assert(std::abs(actual[i]-reference[i])<=.000002f*std::max(1.f,std::abs(reference[i])));for(const auto product:{rmgxr::camera::Multiply(actual,p),rmgxr::camera::Multiply(p,actual)})for(unsigned i=0;i<16;++i)assert(std::abs(product[i]-(i%5==0?1.f:0.f))<.00002f);++checked;};
 for(unsigned i=0;i<10000;++i){Matrix p{};p[0]=.1f+unit(random)*6;p[5]=.1f+unit(random)*8;p[8]=unit(random)*.6f-.3f;p[9]=unit(random)*.6f-.3f;p[10]=-1-unit(random)*.1f;p[11]=-.5f-unit(random)*2.5f;p[14]=-.01f-unit(random)*100;check(p);
  if(i<1000){for(unsigned at:{1U,2U,4U,6U,12U,13U}){auto general=p;general[at]=.001f+unit(random)*.01f;check(general);}for(unsigned at:{3U,7U,15U}){auto approximate=p;approximate[at]=.0000001f;check(approximate);}}
 }
 Matrix golden{1.19078064f,0,0,0,0,1.73204041f,0,0,0,0,-1.00065613f,-1,0,0,-10.0033264f,0};check(golden);
 Matrix inverse;auto invalid=golden;invalid[14]=0;assert(!rmgxr::camera::InversePerspective(invalid.data(),inverse));for(float bad:{0.f,std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()}){invalid=golden;invalid[0]=bad;assert(!rmgxr::camera::InversePerspective(invalid.data(),inverse));}
 std::cout<<"Projection inverse PASS: "<<checked<<" canonical/off-axis/general/approximate matrices against pivoted reference and two-sided identity; singular/nonfinite guards retained\n";return 0;
}
