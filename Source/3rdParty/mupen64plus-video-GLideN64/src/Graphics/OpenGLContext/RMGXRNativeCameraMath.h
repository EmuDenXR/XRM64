#pragma once
#include <array>
#include <cmath>
#include <algorithm>
namespace rmgxr::camera {
using Matrix=std::array<float,16>;
inline Matrix Multiply(const Matrix& a,const Matrix& b){
    Matrix m{};for(int c=0;c<4;++c)for(int r=0;r<4;++r)for(int k=0;k<4;++k)m[c*4+r]+=a[k*4+r]*b[c*4+k];return m;
}
// Weight a rigid correction with an acute rotation toward identity.
// Both the Tabletop reframe and DK64 release bound the input angle.
inline Matrix ScaleSmallOffset(const Matrix& offset,float weight){
    Matrix step{};
    for(unsigned i=0;i<3;++i){
        for(unsigned j=0;j<3;++j)step[4*i+j]=weight*offset[4*i+j]+(i==j?1.f-weight:0.f);
        step[12+i]=weight*offset[12+i];
    }
    step[15]=1;
    // Normalize the two axes after the blend and reconstruct a proper
    // orthonormal basis. The acute-angle guard bounds both norms.
    const auto normalize=[&](unsigned k){
        const float n=std::hypot(step[k],step[k+1],step[k+2]);
        for(int j=0;j<3;++j)step[k+j]/=n;
    };
    normalize(0);
    const float dot=step[0]*step[4]+step[1]*step[5]+step[2]*step[6];
    for(unsigned j=0;j<3;++j)step[4+j]-=step[j]*dot;
    normalize(4);
    step[8]=step[1]*step[6]-step[2]*step[5];
    step[9]=step[2]*step[4]-step[0]*step[6];
    step[10]=step[0]*step[5]-step[1]*step[4];
    return step;
}
// N64's m[column][row] is confirmed by gSPTransformVertex. No transpose.
inline bool InversePerspective(const float* p,Matrix& out){
    float peak=0;for(int i=0;i<16;++i){if(!std::isfinite(p[i]))return false;peak=std::max(peak,std::abs(p[i]));}
    if(peak<1e-8f)return false;
    const float eps=peak*1e-5f;
    if(std::abs(p[15])>eps||p[11]>=-eps||std::abs(p[3])>eps||std::abs(p[7])>eps||
       std::abs(p[0])<eps||std::abs(p[5])<eps)return false; // orthographic/unknown: keep plane path
    // Canonical perspective (including off-axis lens centres) has a closed
    // inverse. Require exact structural zeros: rotated/sheared/translated or
    // approximate matrices keep the established pivoted general solver.
    if(p[1]==0&&p[2]==0&&p[3]==0&&p[4]==0&&p[6]==0&&p[7]==0&&p[12]==0&&p[13]==0&&p[15]==0&&std::abs(p[14])>1e-12){
        const double x=p[0],y=p[5],w=p[11],z=p[14];out={};
        out[0]=float(1/x);out[5]=float(1/y);out[11]=float(1/z);out[14]=float(1/w);
        out[12]=float(-double(p[8])/(x*w));out[13]=float(-double(p[9])/(y*w));out[15]=float(-double(p[10])/(z*w));
        return std::all_of(out.begin(),out.end(),[](float v){return std::isfinite(v);});
    }
    double a[4][8]{};
    for(int r=0;r<4;++r){for(int c=0;c<4;++c)a[r][c]=p[c*4+r];a[r][r+4]=1;}
    for(int c=0;c<4;++c){
        int pivot=c;for(int r=c+1;r<4;++r)if(std::abs(a[r][c])>std::abs(a[pivot][c]))pivot=r;
        if(std::abs(a[pivot][c])<1e-12)return false;
        for(int k=0;k<8;++k)std::swap(a[c][k],a[pivot][k]);
        const double d=a[c][c];for(int k=0;k<8;++k)a[c][k]/=d;
        for(int r=0;r<4;++r)if(r!=c){const double s=a[r][c];for(int k=0;k<8;++k)a[r][k]-=s*a[c][k];}
    }
    for(int c=0;c<4;++c)for(int r=0;r<4;++r){out[c*4+r]=float(a[r][c+4]);if(!std::isfinite(out[c*4+r]))return false;}
    return true;
}
} // namespace rmgxr::camera
