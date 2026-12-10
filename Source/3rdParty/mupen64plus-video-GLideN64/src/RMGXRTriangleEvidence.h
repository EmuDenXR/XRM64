#pragma once
#include "RMGXRInspectorDiagnostics.h"
#include "RMGXRViewPlaneEvidence.h"
#include <algorithm>
#include <limits>
namespace rmgxr::inspector {
// Capture-only aggregates and the first two submitted triangles for projection
// diagnosis. No images or draw replay. Counts include repeated indices.
struct TriangleEvidence {
    ViewPlaneEvidence viewPlane;
    std::optional<std::array<std::array<float,4>,6>> clipSample;
    unsigned clipSampleCount=0;
    bool supported=false;
    unsigned references=0,xyModified=0,zModified=0,nonfinite=0,invalidNdc=0,nonpositiveW=0;
    std::uint32_t modifyOr=0,modifyAnd=~std::uint32_t(0);
    double wLo=std::numeric_limits<double>::infinity(),wHi=-std::numeric_limits<double>::infinity();
    double zLo=wLo,zHi=wHi,ndcLo=wLo,ndcHi=wHi;
    double xLo=wLo,xHi=wHi,yLo=wLo,yHi=wHi,alphaLo=wLo,alphaHi=wHi;
    template<class Params> static TriangleEvidence Read(const Params&p,const float*projection=nullptr){
        TriangleEvidence s;
        if(!p.vertices||!p.verticesCount||p.verticesCount>65536U)return s;
        const unsigned count=p.elements?p.elementsCount:p.verticesCount;
        if(!count||count>65536U)return s;
        if(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U)return s;
        s.clipSample.emplace();
        for(unsigned i=0;i<count;++i){
            const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?
                static_cast<const std::uint8_t*>(p.elements)[i]:static_cast<const std::uint16_t*>(p.elements)[i];
            if(j>=p.verticesCount)return TriangleEvidence{};
            const auto&v=p.vertices[j];++s.references;
            if(s.clipSampleCount<s.clipSample->size())(*s.clipSample)[s.clipSampleCount++]={v.x,v.y,v.z,v.w};
            if(std::isfinite(v.x)){s.xLo=std::min(s.xLo,double(v.x));s.xHi=std::max(s.xHi,double(v.x));}
            if(std::isfinite(v.y)){s.yLo=std::min(s.yLo,double(v.y));s.yHi=std::max(s.yHi,double(v.y));}
            if(std::isfinite(v.a)){s.alphaLo=std::min(s.alphaLo,double(v.a));s.alphaHi=std::max(s.alphaHi,double(v.a));}
            s.modifyOr|=v.modify;s.modifyAnd&=v.modify;
            if(v.modify&0x000000ffU)++s.xyModified;
            if(v.modify&0x0000ff00U)++s.zModified;
            if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w))++s.nonfinite;
            if(std::isfinite(v.w)){s.wLo=std::min(s.wLo,double(v.w));s.wHi=std::max(s.wHi,double(v.w));if(v.w<=0)++s.nonpositiveW;}
            if(std::isfinite(v.z)){s.zLo=std::min(s.zLo,double(v.z));s.zHi=std::max(s.zHi,double(v.z));}
            if(std::isfinite(v.w)&&std::isfinite(v.z)&&std::abs(v.w)>1e-8){
                const double z=double(v.z)/v.w;s.ndcLo=std::min(s.ndcLo,z);s.ndcHi=std::max(s.ndcHi,z);
            }else ++s.invalidNdc;
        }
        s.viewPlane=ViewPlaneEvidence::Read(p,projection);
        s.supported=true;return s;
    }
    void Json(std::ostream&out)const{
        out<<"{\"supported\":"<<(supported?"true":"false");
        if(supported){
            out<<",\"references\":"<<references<<",\"xy_modified\":"<<xyModified<<",\"z_modified\":"<<zModified
               <<",\"modify_or\":"<<modifyOr<<",\"modify_and\":"<<modifyAnd<<",\"nonfinite\":"<<nonfinite
               <<",\"invalid_ndc\":"<<invalidNdc<<",\"nonpositive_w\":"<<nonpositiveW;
            const double w[]={wLo,wHi},z[]={zLo,zHi},ndc[]={ndcLo,ndcHi};
            const double xy[]={xLo,yLo,xHi,yHi},alpha[]={alphaLo,alphaHi};
            out<<",\"raw_xy_bounds\":";Array(out,xy,4);out<<",\"vertex_alpha_range\":";Array(out,alpha,2);
            out<<",\"w_range\":";Array(out,w,2);out<<",\"z_range\":";Array(out,z,2);out<<",\"z_over_w_range\":";Array(out,ndc,2);
            out<<",\"clip_sample\":[";
            for(unsigned i=0;i<clipSampleCount;++i){if(i)out<<',';Array(out,(*clipSample)[i].data(),4);}out<<']';
            out<<",\"native_view_plane\":";
            if(viewPlane.valid){const double plane[]={viewPlane.normal[0],viewPlane.normal[1],viewPlane.normal[2],viewPlane.distance};out<<"{\"equation\":";Array(out,plane,4);out<<",\"max_error\":"<<viewPlane.maxError<<",\"span\":"<<viewPlane.span<<'}';}else out<<"null";
        }
        out<<'}';
    }
};
}
