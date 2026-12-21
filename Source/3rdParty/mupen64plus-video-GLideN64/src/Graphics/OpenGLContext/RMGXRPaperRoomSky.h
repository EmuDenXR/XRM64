#pragma once
#include "RMGXRSceneCameraLock.h"

namespace rmgxr::paper_tabletop {

// In Paper Mario the sky is artwork in the VI, but the stage is a set of
// world-space meshes. Measure the static depth-writing root, never actors,
// UI quads or the headset frustum. Only a new shot can change a locked fit.
struct RoomSky {
    using Matrix = camera::Matrix;
    struct Bounds {
        std::array<float,3> low{}, high{};
        unsigned count = 0;
        void Add(const std::array<float,3>& p) {
            for (float v : p) if (!std::isfinite(v) || std::abs(v) > 32768.f) return;
            if (!count++) low = high = p;
            for (int i=0;i<3;++i) {
                low[i] = std::min(low[i],p[i]);
                high[i] = std::max(high[i],p[i]);
            }
        }
    } sample, previous;
    Matrix sampledView{}, lockedView{}, anchor{};
    float halfWidth=0, halfHeight=0;
    bool locked=false, ready=false;
    bool measureEntrance=false, previewEntrance=false;

    template<class Triangles>
    void Observe(const Triangles& p,const float* projection,const Matrix& view) {
        if (ready && locked) return;
        const unsigned count=p.elements?p.elementsCount:p.verticesCount;
        if (!p.vertices || count<3 || count>65536 ||
            (p.elements && unsigned(p.elementsType)!=0x1401U && unsigned(p.elementsType)!=0x1403U)) return;
        Matrix lens;
        if (!camera::InverseCameraProjection(projection,lens,true)) return;
        // The first three rows of the inverse lens recover camera XYZ from
        // homogeneous clip coordinates without dividing by a noisy far depth.
        const auto pose=camera_lock::InverseRigid(view);
        sampledView=view;
        for (unsigned n=0;n<count;++n) {
            const unsigned i=!p.elements?n:unsigned(p.elementsType)==0x1401U?
                static_cast<const std::uint8_t*>(p.elements)[n]:static_cast<const std::uint16_t*>(p.elements)[n];
            if (i>=p.verticesCount) continue;
            const auto& v=p.vertices[i];
            if (v.modify) continue;
            const float x=lens[0]*v.x+lens[12]*v.w;
            const float y=lens[5]*v.y+lens[13]*v.w;
            const float z=lens[14]*v.w;
            std::array<float,3> point;
            for (int r=0;r<3;++r) point[r]=pose[r]*x+pose[4+r]*y+pose[8+r]*z+pose[12+r];
            sample.Add(point);
        }
    }

    void Lock(const Matrix& view) {
        lockedView=view;
        locked=true;
        ready=false;
    }

    bool Finish() {
        // HoldOnInput can commit the previous view before the next draw.
        const auto b=sample.count?sample:previous;
        previous=sample;
        sample={};
        if ((ready && locked) || b.count<9) return false;
        auto& view=locked?lockedView:sampledView;
        // Pick the back edge in stage axes. Even on an oblique entrance,
        // the panel stays parallel to the floor's edge, never facing the HMD.
        const int back=std::abs(view[2])>std::abs(view[10])?0:2;
        const int across=2-back;
        const float sign=view[back*4+2]<0?-1.f:1.f;
        const float width=b.high[across]-b.low[across];
        if (width<80.f || b.high[back]-b.low[back]<8.f) return false;
        const float height=width*(200.f/296.f);
        const float floor=std::clamp(0.f,b.low[1],b.high[1]);
        if (locked || previewEntrance) {
            // Paper Mario's field wide shot aims just above the ground.
            // Preserve the entrance orientation and the user's world transform.
            // Anchor the ground centre in that shot, independent of Mario's XZ.
            const float x=(b.low[0]+b.high[0])*.5f, z=(b.low[2]+b.high[2])*.5f;
            constexpr float target[3]={0.f,-40.f,-500.f};
            for (int r=0;r<3;++r) view[12+r]=target[r]-(view[r]*x+view[4+r]*floor+view[8+r]*z);
        }
        Matrix plane{};
        plane[across]=back==2?sign:-sign;
        plane[5]=plane[15]=1.f;
        plane[8+back]=sign;
        plane[12+across]=(b.high[across]+b.low[across])*.5f;
        plane[13]=floor+height*.5f-4.f;
        plane[12+back]=(sign>0?b.low[back]:b.high[back])-sign*4.f;
        anchor=camera::Multiply(view,plane);
        // The visible image occupies x=12..308, y=20..220 in a 320x240 VI.
        halfWidth=width*.5f*(320.f/296.f);
        halfHeight=height*.5f*(240.f/200.f);
        ready=true;
        return true;
    }

    Matrix Plane(const Matrix& adjustment) const {
        auto out=camera::Multiply(anchor,adjustment);
        for (int r=0;r<4;++r) {out[r]*=halfWidth;out[4+r]*=halfHeight;}
        return out;
    }
};
} // namespace rmgxr::paper_tabletop
