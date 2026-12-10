#pragma once
#include <array>
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <cstring>

namespace rmgxr::sky {
using Matrix=std::array<float,16>;
using RayMatrix=std::array<float,12>; // three vec4 columns; no translation terms
constexpr float Pi=3.14159265358979323846f;
inline uint32_t Word(const uint8_t*ram,uint32_t address){uint32_t w;std::memcpy(&w,ram+address,4);return w;}
// Invert the homogeneous ray rows (clip X, clip Y, clip W), deliberately
// ignoring the fourth column. Head position and IPD must never move the sky.
inline bool Unproject(const Matrix&m,RayMatrix&out){
    double a[3][6]{};const int rows[3]={0,1,3};
    for(int r=0;r<3;++r)for(int c=0;c<3;++c){a[r][c]=m[c*4+rows[r]];a[r][c+3]=r==c?1:0;}
    for(int c=0;c<3;++c){int pivot=c;for(int r=c+1;r<3;++r)if(std::abs(a[r][c])>std::abs(a[pivot][c]))pivot=r;
        if(!std::isfinite(a[pivot][c])||std::abs(a[pivot][c])<1e-9)return false;
        if(pivot!=c)for(int k=0;k<6;++k)std::swap(a[c][k],a[pivot][k]);
        const double d=a[c][c];for(int k=0;k<6;++k)a[c][k]/=d;
        for(int r=0;r<3;++r)if(r!=c){const double f=a[r][c];for(int k=0;k<6;++k)a[r][k]-=f*a[c][k];}
    }
    out={};for(int c=0;c<3;++c)for(int r=0;r<3;++r){const double x=a[r][c+3];if(!std::isfinite(x))return false;out[c*4+r]=float(x);}return true;
}
inline const char* Vertex(){return R"GLSL(#version 330 core
out vec2 skyNdc;
void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);skyNdc=p*2.0-1.0;gl_Position=vec4(skyNdc,1.0,1.0);}
)GLSL";}
} // namespace rmgxr::sky
