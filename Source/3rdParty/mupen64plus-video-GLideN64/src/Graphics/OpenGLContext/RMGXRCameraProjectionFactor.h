#pragma once
#include "RMGXRNativeCameraMath.h"
#include <cstring>
#include <cfenv>
#if defined(__SSE__)
#include <xmmintrin.h>
#endif
namespace rmgxr::camera {
inline constexpr double EncodedCameraBasisTolerance=.005;
// Recover a perspective lens from P*V stored in the projection slot, with V
// a rigid camera. Reflected bases require explicit projection-slot opt-in.
inline bool InverseCameraProjectionUncached(const float*m,Matrix&inverse,bool reflectedCamera=false){
    for(int i=0;i<16;++i)if(!std::isfinite(m[i]))return false;
    double rows[4][3]{};for(int r=0;r<4;++r)for(int c=0;c<3;++c)rows[r][c]=m[c*4+r];
    double n2=0;for(double v:rows[3])n2+=v*v;if(n2<1e-12)return false;
    const double n=std::sqrt(n2);double dot[3]{},perp[3][3]{};
    for(int r=0;r<3;++r){for(int c=0;c<3;++c)dot[r]+=rows[r][c]*rows[3][c]/n2;for(int c=0;c<3;++c)perp[r][c]=rows[r][c]-dot[r]*rows[3][c];}
    double fx2=0,fy2=0,cross=0,error2=0;
    for(int c=0;c<3;++c){fx2+=perp[0][c]*perp[0][c];fy2+=perp[1][c]*perp[1][c];cross+=perp[0][c]*perp[1][c];error2+=perp[2][c]*perp[2][c];}
    const double fx=std::sqrt(fx2),fy=std::sqrt(fy2),a=-dot[2],b=m[14]-dot[2]*m[15];
    if(fx<1e-8||fy<1e-8||fx/n<.05||fx/n>50||fy/n<.05||fy/n>50||std::abs(cross)>EncodedCameraBasisTolerance*fx*fy||error2>n2*.0001||a>=-.9||a<=-4||b>=-1e-8)return false;
    const double handed=(perp[0][1]*perp[1][2]-perp[0][2]*perp[1][1])*(-rows[3][0])+
        (perp[0][2]*perp[1][0]-perp[0][0]*perp[1][2])*(-rows[3][1])+(perp[0][0]*perp[1][1]-perp[0][1]*perp[1][0])*(-rows[3][2]);
    // Object-bank recovery retains the proper-handed rigid seed requirement.
    // An explicit projection slot may contain a reflected rigid view basis;
    // preserve its reflection in V rather than changing source screen axes.
    if((reflectedCamera?std::abs(handed):handed)<fx*fy*n*.99)return false;
    Matrix projection{};projection[0]=float(fx);projection[5]=float(fy);projection[8]=float(-dot[0]*n);projection[9]=float(-dot[1]*n);projection[10]=float(a*n);projection[11]=float(-n);projection[14]=float(b);
    return InversePerspective(projection.data(),inverse);
}
// Emulation can switch rounding or denormal handling between draw calls.
inline bool ArithmeticControls(unsigned& value){
 const int rounding=std::fegetround();
 if(rounding<0)return false;
 value=unsigned(rounding);
#if defined(__SSE__)
 value|=(_mm_getcsr()&0xffc0U)<<16; // Exclude sticky exception flags.
#endif
 return true;
}
// Pure numerical memo: exact input bytes and the reflection permission form
// the key together with the current floating-point controls. The core can
// change rounding mode during emulation. No ROM, GL object or pose is cached.
// Failures execute the original solver every time, preserving its output and
// fallback semantics. Keep the original input key even when input/output alias.
class ProjectionFactorCache {
 struct Entry {Matrix input{},output{};bool reflected=false,valid=false;unsigned arithmetic=0;};
 std::array<Entry,8>entries{};unsigned last=0,next=0;
public:
 template<class Solve>bool Get(const float*m,Matrix&out,bool reflected,Solve&&solve){
  if(!m)return false;
  unsigned arithmetic;
  if(!ArithmeticControls(arithmetic))return solve(m,out,reflected);
  const auto matches=[&](const Entry&e){return e.valid&&e.arithmetic==arithmetic&&e.reflected==reflected&&std::memcmp(e.input.data(),m,sizeof(float)*16)==0;};
  if(matches(entries[last])){out=entries[last].output;return true;}
  for(unsigned i=0;i<entries.size();++i)if(i!=last&&matches(entries[i])){last=i;out=entries[i].output;return true;}
  Matrix key;std::memcpy(key.data(),m,sizeof(float)*16);
  if(!solve(m,out,reflected))return false;
  entries[next]={key,out,reflected,true,arithmetic};last=next;next=(next+1)%entries.size();return true;
 }
};
inline bool InverseCameraProjection(const float*m,Matrix&inverse,bool reflectedCamera=false){
 static thread_local ProjectionFactorCache cache;
 return cache.Get(m,inverse,reflectedCamera,InverseCameraProjectionUncached);
}

}
