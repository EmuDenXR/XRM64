#pragma once
#include <cstdint>
#include <cmath>
#include <algorithm>
namespace rmgxr::presented_bitmap {
struct Target {
    unsigned mainWidth=0,mainHeight=0,declaredWidth=0,color=0,depth=0;
    unsigned start=0,end=0,width=0,height=0,size=0,framebuffer=0;
    bool displayed=false,depthBuffer=false;
    unsigned capacityWidth=0,capacityHeight=0,visibleHeight=0;
};
// height/end describe rows touched so far, not attachment capacity. Scene
// resolution changes can leave those bookkeeping values behind the current VI.
// capacity comes from the attached texture's original emulated dimensions.
inline bool Bottom(const Target&t,float y){
    return std::isfinite(y)&&t.visibleHeight>=64&&t.visibleHeight<=t.mainHeight&&
        y>=float(t.visibleHeight)&&y<=float(t.capacityHeight);
}
template<class Params>bool Prove(const Target&t,const Params&p,bool bgTexture,unsigned cycle,bool depthCompare,bool depthUpdate){
    if(!p.rmgxrScreenSpace||!p.rmgxrScreenBackdrop||!p.vertices||p.verticesCount!=4||p.elements||!bgTexture||
       (cycle!=0&&cycle!=2)||depthCompare||depthUpdate)return false;
    if(t.mainWidth<64||t.mainHeight<64||t.declaredWidth==t.mainWidth||t.width!=t.mainWidth||
       t.capacityWidth!=t.mainWidth||t.capacityHeight<t.mainHeight||!t.displayed||t.depthBuffer||!t.framebuffer||
       !t.color||t.color==t.depth||t.color!=t.start||t.end<t.start||(t.size!=2&&t.size!=3))return false;
    unsigned corners=0;float bottomY=0;bool haveBottom=false;
    for(unsigned i=0;i<4;++i){
        const auto&v=p.vertices[i];
        if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w)||
           std::abs(v.w-1)>.00001f||std::abs(v.z)>.00001f)return false;
        const bool right=std::abs(v.x-float(t.mainWidth))<.001f,bottom=Bottom(t,v.y);
        if((!right&&std::abs(v.x)>.001f)||(!bottom&&std::abs(v.y)>.001f))return false;
        if(bottom){if(haveBottom&&std::abs(v.y-bottomY)>.001f)return false;bottomY=v.y;haveBottom=true;}
        const unsigned bit=1U<<(unsigned(right)+2*unsigned(bottom));
        if(corners&bit)return false;corners|=bit;
    }
    return corners==15;
}
inline bool Bound(unsigned expected,unsigned actual){return expected!=0&&expected==actual;}
}
