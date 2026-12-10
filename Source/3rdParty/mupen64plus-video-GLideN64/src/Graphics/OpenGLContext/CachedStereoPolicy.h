#pragma once
#include "RMGXRNativeCameraMath.h"
#include <algorithm>
#include <cstdint>
#include <cmath>
namespace rmgxr::cached_color_depth {
inline bool Inverse(const camera::Matrix&m,camera::Matrix&inverse){
 double a[4][8]{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c){if(!std::isfinite(m[c*4+r]))return false;a[r][c]=m[c*4+r];a[r][c+4]=r==c;}
 for(unsigned c=0;c<4;++c){unsigned pivot=c;for(unsigned r=c+1;r<4;++r)if(std::abs(a[r][c])>std::abs(a[pivot][c]))pivot=r;if(std::abs(a[pivot][c])<1e-12)return false;for(unsigned k=0;k<8;++k)std::swap(a[c][k],a[pivot][k]);const double divisor=a[c][c];for(auto&v:a[c])v/=divisor;for(unsigned r=0;r<4;++r)if(r!=c){const double factor=a[r][c];for(unsigned k=0;k<8;++k)a[r][k]-=factor*a[c][k];}}
 for(unsigned c=0;c<4;++c)for(unsigned r=0;r<4;++r){inverse[c*4+r]=float(a[r][c+4]);if(!std::isfinite(inverse[c*4+r]))return false;}return true;
}
inline bool SameProjection(const camera::Matrix&saved,const float*current){for(unsigned i=0;i<16;++i)if(!std::isfinite(current[i])||std::abs(saved[i]-current[i])>1e-6f*std::max(1.f,std::abs(saved[i])))return false;return true;}
struct Diagnostics{std::uint64_t captures=0,uses=0;unsigned stage=0,color=0,depth=0;};
inline Diagnostics diagnostics;
struct Producer {
 std::uint64_t serial=~std::uint64_t(0),game=0;unsigned color=0,depth=0;
 camera::Matrix projection{};std::array<camera::Matrix,2>clip{};
 bool Matches(std::uint64_t frame,std::uint64_t rom,unsigned sourceDepth)const{return serial==frame&&game==rom&&color&&depth&&depth==sourceDepth&&color!=depth;}
};
}
