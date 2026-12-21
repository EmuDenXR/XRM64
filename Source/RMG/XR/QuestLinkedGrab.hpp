#pragma once
#include "QuestWorldGrab.hpp"

namespace XR::quest {

// All poses are sampled at the same grip edge. Transform them in LOCAL
// space, then convert back to the coordinate system of each setting. A
// head-relative layer keeps its chosen tracking mode after the gesture.
class LinkedGrab {
    using Matrix=rmgxr::projection::Matrix;
    int hand=-1;
    std::int64_t lastTime=0;
    XrPosef start{},headAtGrab{};
    Matrix roomAtGrab{};
    ResizeSizes initial{};
    bool hudInRoom=false,backgroundInRoom=false,windowAtGrab=false;

    static bool Valid(XrPosef& pose){
        const auto& p=pose.position;
        return rmgxr::projection::Normalize(pose.orientation)&&
               std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);
    }

    // A single bad pose or out-of-range offset must not move only some layers.
    static bool Store(const Matrix& m,float& x,float& y,float& depth,
                      float& yaw,float& pitch,float& roll,float correction=0,float limit=PanelDepthLimit){
        for(float v:m)if(!std::isfinite(v))return false;
        const float z=-m[14]-correction;
        if(std::abs(m[12])>PanelOffsetLimit||std::abs(m[13])>PanelOffsetLimit||std::abs(z)>limit)return false;
        const auto a=rmgxr::projection::WorldAngles(m);
        x=m[12];y=m[13];depth=z;yaw=a[0];pitch=a[1];roll=a[2];
        return true;
    }

public:
    void Reset(){hand=-1;lastTime=0;}

    // Resize::Step has already bounded all dimensions by a single factor.
    // Commit them together with the corresponding poses, or discard both.
    bool Step(Resize& resize,const ResizeInput& input,const std::array<bool,2>& valid,
              const std::array<XrPosef,2>& hands,XrPosef room,XrPosef head,
              bool fixedHud,bool fixedBackground,const ResizeSizes& previous,ResizeSizes& sizes,bool window=false){
        using namespace rmgxr::projection;
        const auto reject=[&](){sizes=previous;Reset();resize.EndDrag();return false;};
        const bool l=input.leftGrip>=.65f,r=input.rightGrip>=.65f;
        if((!l&&!r)||(l&&!valid[0])||(r&&!valid[1])||!Valid(room)||
           ((!fixedHud||!fixedBackground)&&!Valid(head)))return reject();
        const int selected=l&&r?2:l?0:1;
        auto grip=hands[l?0:1];
        if(selected==2&&(!resize.Dragging()||!TwoHandPose(grip,hands[1])))return reject();
        if(!Valid(grip))return reject();
        const auto now=PoseMatrix(room);
        const bool gap=lastTime&&(input.time<lastTime||input.time-lastTime>250000000);
        lastTime=input.time;
        if(hand!=selected||gap||now!=roomAtGrab||fixedHud!=hudInRoom||fixedBackground!=backgroundInRoom||window!=windowAtGrab){
            hand=selected;start=grip;initial=previous;roomAtGrab=now;headAtGrab=head;
            hudInRoom=fixedHud;backgroundInRoom=fixedBackground;windowAtGrab=window;
            sizes=previous;
            if(selected==2)resize.StartDrag(input.distance,previous);
            return false;
        }
        if(selected!=2)grip.orientation=start.orientation;
        const float factor=sizes.world/initial.world;
        const auto from=InversePose(start);
        const auto place=[&](const XrPosef& origin,const XrPosef& part){
            const auto relative=Multiply(from,Multiply(PoseMatrix(origin),PoseMatrix(part)));
            return Multiply(InversePose(origin),PlaceHeld(grip,relative,factor));
        };
        const auto& s=initial;
        const XrPosef identity{{0,0,0,1},{0,0,0}};
        auto origin=PlaceWorld(identity,{window?1.f:s.world,s.worldX,s.worldY,s.worldDepth,s.yaw,s.pitch,s.roll});
        // A stereo window scales about its screen centre, not the native
        // camera origin. Transform that centre, then recover the saved pose.
        if(window){
            const auto axes=PoseMatrix(origin);
            origin.position.x-=StereoWindowDistance*axes[8];
            origin.position.y-=StereoWindowDistance*axes[9];
            origin.position.z-=StereoWindowDistance*axes[10];
        }
        auto world=place(room,origin);
        if(window)for(int r=0;r<3;++r)world[12+r]+=StereoWindowDistance*world[8+r];
        const auto hud=place(fixedHud?room:headAtGrab,
            {WorldRotation(s.hudYaw,s.hudPitch,s.hudRoll),{s.hudX,s.hudY,-s.hudDistance}});
        bool ok=Store(world,sizes.worldX,sizes.worldY,sizes.worldDepth,sizes.yaw,sizes.pitch,sizes.roll,window?0.f:1.f-sizes.world,80.f)
             && Store(hud,sizes.hudX,sizes.hudY,sizes.hudDistance,sizes.hudYaw,sizes.hudPitch,sizes.hudRoll);
        const auto& bg=s.backgroundControls;
        if(bg.enabled){
            const auto plane=place(fixedBackground?room:headAtGrab,
                {WorldRotation(bg.yaw,bg.pitch,bg.roll),{bg.x,bg.y,-bg.distance}});
            auto& b=sizes.backgroundControls;
            ok=ok&&Store(plane,b.x,b.y,b.distance,b.yaw,b.pitch,b.roll);
        }
        if(!ok)sizes=previous;
        return ok;
    }
};
} // namespace XR::quest
