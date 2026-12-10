#pragma once
#include "XRInput.hpp"
#include <algorithm>
#include <chrono>
#include <mutex>
#include <cmath>

namespace rmgxr::input {
class Mailbox {
public:
    using Clock=std::chrono::steady_clock;
    void Enable(bool on){std::lock_guard lock(mutex);enabled=on;state={};}
    bool Enabled(){std::lock_guard lock(mutex);return enabled;}
    void CameraYaw(bool active,float radians,Clock::time_point now=Clock::now()){
        CameraBasis(active&&std::isfinite(radians),std::cos(radians),-std::sin(radians),std::sin(radians),std::cos(radians),now);
    }
    void CameraBasis(bool active,float xx,float xy,float yx,float yy,Clock::time_point now=Clock::now()){
        std::lock_guard lock(mutex);cameraActive=active&&std::isfinite(xx)&&std::isfinite(xy)&&std::isfinite(yx)&&std::isfinite(yy);basis[0]=xx;basis[1]=xy;basis[2]=yx;basis[3]=yy;cameraStamp=now;
    }
    void Transform(std::uint32_t&keys,Clock::time_point now=Clock::now()){
        std::lock_guard lock(mutex);
        if(!cameraActive||now<cameraStamp||now-cameraStamp>std::chrono::milliseconds(250))return;
        const float x=std::int8_t(keys>>16),y=std::int8_t(keys>>24);
        float rx=basis[0]*x+basis[1]*y,ry=basis[2]*x+basis[3]*y;
        const float magnitude=std::hypot(rx,ry),original=std::hypot(x,y);if(magnitude>1e-6f){rx*=original/magnitude;ry*=original/magnitude;}
        const float peak=std::max(std::abs(rx),std::abs(ry)),sum=std::abs(rx)+std::abs(ry);
        const float bound=std::min({1.f,peak>0?85.f/peak:1.f,sum>0?138.f/sum:1.f});
        const auto px=std::uint8_t(std::int8_t(std::lround(rx*bound))),py=std::uint8_t(std::int8_t(std::lround(ry*bound)));
        keys=(keys&0xffffU)|(std::uint32_t(px)<<16)|(std::uint32_t(py)<<24);
    }
    void Publish(CoreXRInputState next,Clock::time_point now=Clock::now()){
        std::lock_guard lock(mutex);next.buttons&=0x3fff;
        next.x=std::clamp(next.x,-85,85);next.y=std::clamp(next.y,-85,85);
        state=enabled?next:CoreXRInputState{};stamp=now;
    }
    bool Read(CoreXRInputState& out,Clock::time_point now=Clock::now()){
        std::lock_guard lock(mutex);out={};
        if(!enabled||!state.active||now<stamp||now-stamp>std::chrono::milliseconds(250))return false;
        out=state;return true;
    }
    static void Merge(const CoreXRInputState& xr,std::uint32_t& keys){
        keys|=xr.buttons;
        // Preserve physical-controller input at Quest stick rest. When both
        // sticks move, the stronger vector wins; never sum past N64 limits.
        const int x=std::int8_t((keys>>16)&255),y=std::int8_t((keys>>24)&255);
        if(xr.x*xr.x+xr.y*xr.y>x*x+y*y){
            keys=(keys&0xffffU)|(std::uint32_t(std::uint8_t(xr.x))<<16)|(std::uint32_t(std::uint8_t(xr.y))<<24);
        }
    }
private:
    std::mutex mutex;
    bool enabled=true;
    CoreXRInputState state{};
    Clock::time_point stamp{};
    bool cameraActive=false;float basis[4]{1,0,0,1};Clock::time_point cameraStamp{};
};
}
