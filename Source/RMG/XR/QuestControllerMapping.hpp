#pragma once
#include "../../RMG-Core/XRInput.hpp"
#include <algorithm>
#include <cmath>
#include <array>
#include <atomic>
#include <cstdint>

namespace XR::quest {
struct Controls {
    bool active=false,a=false,b=false,start=false,dpad=false,cUp=false,x=false,rightClick=false;
    float lx=0,ly=0,rx=0,ry=0,z=0,r=0,l=0,rightGrip=0;
};
inline float Axis(float value){return std::isfinite(value)?std::clamp(value,-1.f,1.f):0.f;}
inline CoreXRInputState Map(const Controls& in){
    CoreXRInputState out;if(!in.active)return out;out.active=true;
    auto set=[&](bool on,unsigned bit){if(on)out.buttons|=std::uint16_t(1U<<bit);};
    set(in.a,7);set(in.b,6);set(in.start,4);set(Axis(in.z)>.55f,5);
    set(Axis(in.r)>.55f||Axis(in.rightGrip)>.55f,12);set(Axis(in.l)>.55f,13);
    set(Axis(in.rx)>.5f,8);set(Axis(in.rx)<-.5f,9);
    set(Axis(in.ry)<-.5f,10);set(Axis(in.ry)>.5f||in.cUp,11);
    const float x=Axis(in.lx),y=Axis(in.ly);
    if(in.dpad){set(x>.5f,0);set(x<-.5f,1);set(y<-.5f,2);set(y>.5f,3);return out;}
    const float radius=std::hypot(x,y);if(radius<=.15f)return out;
    const float length=std::min(1.f,(radius-.15f)/.85f);
    // N64 octagonal gate: 85 cardinal, approximately 69 diagonal.
    const float nx=x/radius,ny=y/radius;
    const float gate=std::min(85.f/std::max(std::abs(nx),std::abs(ny)),138.f/(std::abs(nx)+std::abs(ny)));
    out.x=std::lround(nx*length*gate);out.y=std::lround(ny*length*gate);
    // Independent rounding can otherwise put a diagonal one unit outside.
    if(std::abs(out.x)+std::abs(out.y)>138){if(std::abs(out.x)>=std::abs(out.y))out.x-=out.x>0?1:-1;else out.y-=out.y>0?1:-1;}
    return out;
}
// Physical inputs: A, B, X, Y, menu, right click, left/right trigger, left/right grip.
// Values 0=unbound, 1..14=N64 button bit+1. Stick modes: analog/C/D/off.
struct Bindings {
    std::array<int,10> buttons{{8,7,7,12,5,5,6,13,14,13}};
    int left=0,right=1;
    std::uint64_t Pack()const {std::uint64_t v=0;for(unsigned i=0;i<10;++i)v|=std::uint64_t(std::clamp(buttons[i],0,14))<<(4*i);return v|(std::uint64_t(std::clamp(left,0,3))<<40)|(std::uint64_t(std::clamp(right,0,3))<<42);}
    static Bindings Unpack(std::uint64_t v){Bindings b;for(unsigned i=0;i<10;++i)b.buttons[i]=std::min(14,int((v>>(4*i))&15));b.left=(v>>40)&3;b.right=(v>>42)&3;return b;}
};
inline std::atomic<std::uint64_t> liveBindings{Bindings{}.Pack()};
inline CoreXRInputState MapBindings(const Controls&in,const Bindings&b){
    CoreXRInputState out;if(!in.active)return out;out.active=true;
    const bool down[]={in.a,in.b,in.x,in.cUp,in.start,in.rightClick,Axis(in.z)>.55f,Axis(in.r)>.55f,Axis(in.l)>.55f,Axis(in.rightGrip)>.55f};
    for(unsigned i=0;i<10;++i)if(down[i]&&b.buttons[i]>0&&b.buttons[i]<=14)out.buttons|=std::uint16_t(1u<<(b.buttons[i]-1));
    auto stick=[&](float x,float y,int mode){Controls c;c.active=true;c.lx=x;c.ly=y;
        if(mode==3)return;
        CoreXRInputState v;
        if(mode==1){c.rx=x;c.ry=y;c.lx=c.ly=0;v=Map(c);}else{c.dpad=mode==2;v=Map(c);}
        out.buttons|=v.buttons;out.x=std::clamp(out.x+v.x,-85,85);out.y=std::clamp(out.y+v.y,-85,85);
    };
    stick(in.lx,in.ly,in.dpad?2:b.left);stick(in.rx,in.ry,b.right);return out;
}

}
