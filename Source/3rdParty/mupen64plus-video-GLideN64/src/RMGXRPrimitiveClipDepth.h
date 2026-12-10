#pragma once
#include <array>
#include <cmath>
namespace rmgxr::primitive_clip_depth {
// RDP primitive Z replaces raster depth, not geometric distance. For an affine
// model and ordinary perspective lens, geometric clip Z = A*clip W + B.
// View rotation/translation may already be folded into the projection matrix.
inline std::array<float,3> Recover(const float*p,const float*m,bool eligible){
 if(!eligible||!p||!m)return {};
 for(unsigned i=0;i<16;++i)if(!std::isfinite(p[i])||!std::isfinite(m[i]))return {};
 if(std::abs(m[3])+std::abs(m[7])+std::abs(m[11])>1e-6f||std::abs(m[15]-1)>1e-6f)return {};
 double ww=0,zw=0;for(unsigned i=0;i<3;++i){ww+=double(p[i*4+3])*p[i*4+3];zw+=double(p[i*4+2])*p[i*4+3];}
 if(ww<1e-8)return {};const double a=zw/ww,b=p[14]-a*p[15];
 if(a<1||a>2||b>=-1e-6)return {};
 for(unsigned i=0;i<3;++i)if(std::abs(p[i*4+2]-a*p[i*4+3])>std::sqrt(ww)*5e-5)return {};
 return {float(a),float(b),1};
}
}
