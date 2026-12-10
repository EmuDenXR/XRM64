#pragma once
#include <cstdint>
#include "Graphics/OpenGLContext/RMGXRNativeCameraMath.h"
namespace rmgxr::inspector {
// Capture-only diagnostic. This evidence does not classify or move a draw.
struct ViewPlaneEvidence {
    bool valid=false;
    std::array<double,3> normal{},center{};
    double distance=0,maxError=0,span=0;
    template<class Params>static ViewPlaneEvidence Read(const Params&p,const float*projection){
        ViewPlaneEvidence out;camera::Matrix inverse;
        if(!projection||!p.vertices||!p.verticesCount||p.verticesCount>65536||
           !camera::InversePerspective(projection,inverse))return out;
        const unsigned count=p.elements?p.elementsCount:p.verticesCount;
        if(count<3||count>65536||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return out;
        const auto point=[&](unsigned i,std::array<double,3>&v){
            const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?
                static_cast<const std::uint8_t*>(p.elements)[i]:static_cast<const std::uint16_t*>(p.elements)[i];
            if(j>=p.verticesCount)return false;
            const auto&a=p.vertices[j];if(a.modify&0xffffU)return false;
            const double clip[]={a.x,a.y,a.z,a.w};double q[4]{};
            for(unsigned row=0;row<4;++row)for(unsigned col=0;col<4;++col)q[row]+=inverse[col*4+row]*clip[col];
            for(double n:q)if(!std::isfinite(n))return false;
            if(std::abs(q[3])<1e-8)return false;
            for(unsigned axis=0;axis<3;++axis)v[axis]=q[axis]/q[3];
            return true;
        };
        std::array<double,3>a{},b{},c{};if(!point(0,a))return out;
        bool haveLine=false,haveNormal=false;
        for(unsigned i=1;i<count;++i){
            if(!point(i,c))return ViewPlaneEvidence{};
            double ac[3]{},ab[3]{},length2=0;
            for(unsigned k=0;k<3;++k){ac[k]=c[k]-a[k];ab[k]=b[k]-a[k];length2+=ac[k]*ac[k];}
            out.span=std::max(out.span,std::sqrt(length2));
            if(!haveLine&&length2>1e-10){b=c;haveLine=true;continue;}
            if(haveLine&&!haveNormal){
                const std::array<double,3>n{ab[1]*ac[2]-ab[2]*ac[1],ab[2]*ac[0]-ab[0]*ac[2],ab[0]*ac[1]-ab[1]*ac[0]};
                const double length=std::sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
                if(!std::isfinite(length))return ViewPlaneEvidence{};
                if(length>1e-6){for(unsigned k=0;k<3;++k)out.normal[k]=n[k]/length;haveNormal=true;}
            }
        }
        if(!haveNormal)return out;
        for(unsigned k=0;k<3;++k)out.distance-=out.normal[k]*a[k];
        // Canonical sign makes repeated surfaces comparable across windings.
        unsigned axis=0;for(unsigned k=1;k<3;++k)if(std::abs(out.normal[k])>std::abs(out.normal[axis]))axis=k;
        if(out.normal[axis]<0){for(auto&n:out.normal)n=-n;out.distance=-out.distance;}
        for(unsigned i=0;i<count;++i){
            if(!point(i,c))return ViewPlaneEvidence{};
            double residual=out.distance;for(unsigned k=0;k<3;++k){residual+=out.normal[k]*c[k];out.center[k]+=c[k]/count;}
            out.maxError=std::max(out.maxError,std::abs(residual));
        }
        out.valid=true;return out;
    }
};
}
