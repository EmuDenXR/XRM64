#pragma once
#include <cmath>
#include <initializer_list>
#include <cstdint>

namespace rmgxr::dk64_counter {
// The countdown digits use a separate, inset quarter-pixel camera.
// Their model rotates and scales, unlike the preceding full-raster sparks.
// Match the camera and planar transform, never a numeral texture or corner.
inline bool Camera(std::uint64_t rom, unsigned width, unsigned height,
                   float sx,float sy,float tx,float ty,float l,float t,float r,float b,
                   const float *p,const float *m)
{
    if ((rom!=0xec58eabfad7c7169ULL && rom!=0x11936d8c6f2c4b43ULL) ||
        width!=320 || height<225 || height>240 || !p || !m) return false;
    if (!(sx==149.5f && sy==109.5f && tx==159.f && ty==119.f &&
          l==10.f && t==10.f && r==309.f && b==229.f)) return false;
    for (unsigned i=0;i<16;++i)
        if (!std::isfinite(p[i]) || !std::isfinite(m[i])) return false;
    for (unsigned i : {1u,2u,3u,4u,6u,7u,8u,9u,11u,14u})
        if (p[i]!=0.f) return false;
    // RSP matrix quantized to signed 16.16 in the captured viewport.
    if (p[0]!=109.f/65536 || p[5]!=-149.f/65536 || p[10]!=-3.f/65536 ||
        p[12]!=-69923.f/65536 || p[13]!=71527.f/65536 ||
        p[15]!=1.f) return false;
    for (unsigned i : {2u,3u,6u,7u,8u,9u,11u,14u})
        if (m[i]!=0.f) return false;
    return m[15]==1.f && m[10]>=.25f && m[10]<=4.f &&
        std::abs(m[0]-m[5])<.0001f && std::abs(m[1]+m[4])<.0001f &&
        std::abs(m[0]*m[0]+m[1]*m[1]-m[10]*m[10])<.001f;
}
}
