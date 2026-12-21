#pragma once
#include "RMGXRNativeCameraMath.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace rmgxr::tabletop {

// The original game's visible geometry is a better scale than distance
// from the world origin. Each draw contributes at most one distance so
// a single dense mesh or a near particle cannot move the table by itself.
class Framing {
    std::array<float,192> depths{};
    unsigned used=0, outside=0, remaining=0;
    camera::Matrix offset{};
public:
    template<class Triangles>
    void Observe(const Triangles& p,const camera::Matrix& inverse){
        const unsigned n=p.elements?p.elementsCount:p.verticesCount;
        if(!p.vertices||n<3||n>65536||used==depths.size()||
            (p.elements&&unsigned(p.elementsType)!=0x1401u&&unsigned(p.elementsType)!=0x1403u))return;
        for(unsigned k=0;k<n;k+=std::max(1u,(n+11)/12)){
            const unsigned j=!p.elements?k:unsigned(p.elementsType)==0x1401u?
                static_cast<const std::uint8_t*>(p.elements)[k]:static_cast<const std::uint16_t*>(p.elements)[k];
            if(j>=p.verticesCount)continue;
            const auto& v=p.vertices[j];
            if(v.modify||!(v.w>0)||!(std::abs(v.x)<.8f*v.w&&std::abs(v.y)<.8f*v.w))continue;
            const float d=-inverse[14]*v.w;
            if(std::isfinite(d)&&d>.001f){depths[used++]=d;break;}
        }
    }
    void Clear(){used=outside=remaining=0;}
    bool Adjust(const camera::Matrix& correction,const camera::Matrix& live,camera::Matrix& reference){
        const auto n=used;
        used=0;
        if(!remaining){
            if(n<5){outside=0;return false;}
            auto mid=depths.begin()+n/3;
            std::nth_element(depths.begin(),mid,depths.begin()+n);
            const float d=*mid;
            // Compare the centre of the live game frustum against the held
            // one. Large turns can discard most of the original draw list
            // even when orbiting a target that hasn't left the centre.
            const float x=correction[12]-d*correction[8];
            const float y=correction[13]-d*correction[9];
            const float z=d*correction[10]-correction[14];
            if(z>.48f*d&&z<1.55f*d&&std::abs(x)<.48f*z&&std::abs(y)<.38f*z&&correction[10]>.82f){
                outside=0;
                return false;
            }
            if(++outside<4)return false;
            outside=0;
            offset=correction;
            // Hard cuts should restore the source immediately rather than
            // interpolate through a wall or a near-180 degree rotation.
            remaining=(z<=0||z>2.5f*d||offset[0]+offset[5]+offset[10]<1.f)?1:8;
        }
        // Reduce the correction continuously, including translation. Lock
        // the final live pose exactly. Never interrupt input or reuse the
        // previous orientation for only one eye during a reframe.
        if(!--remaining){reference=live;return true;}
        const float t=remaining/8.f, weight=t*t*(3-2*t);
        camera::Matrix step{};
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
        reference=camera::Multiply(step,live);
        return true;
    }
};

// Only the game's dominant, rigid camera is sampled. No game addresses,
// world units, eye poses or display refresh rates are assumed here.
class Shot {
    using Matrix = camera::Matrix;
    Matrix previous{}, candidate{};
    unsigned stable=0, samples=0, gap=0;
    bool havePrevious=false, pending=false;
    float speed=0;

    // For a rigid view the eye is -transpose(R)*t. Comparing raw view
    // translations makes a simple turn look like a teleport in large maps.
    static float Distance(const Matrix& a,const Matrix& b){
        float delta[3]{};
        for(int col=0;col<3;++col)
            for(int row=0;row<3;++row)
                delta[col]+=a[4*col+row]*a[12+row]-b[4*col+row]*b[12+row];
        return std::hypot(delta[0],delta[1],delta[2]);
    }
    static float Radius(const Matrix& a){
        return std::max(1.f,std::hypot(a[12],a[13],a[14]));
    }
    static bool Steady(const Matrix& a,const Matrix& b){
        for(int i=0;i<12;++i)if(std::abs(a[i]-b[i])>.0005f)return false;
        return Distance(a,b)<=.0005f*Radius(a);
    }

public:
    // Conflicting models in a continuous pass are not a fade or room load.
    void Ambiguous(){stable=samples=0;pending=false;gap=0;}
    // Count actual source interruptions only. Idle OpenXR re-presents and
    // state queries do not count. A pause alone never changes placement.
    void Missing(){
        if(gap<3)++gap;
        stable=samples=0;
        pending=false;
    }
    bool Cut(const Matrix& view)const{
        if(!havePrevious)return false;
        float sum=0;
        for(int i=0;i<12;++i){
            const float d=view[i]-previous[i];
            sum+=d*d;
        }
        // Squared rotation distance is 4*(1-cos(angle)). Require a hard
        // cut (~60 degrees), or ~12 degrees after a sustained interruption.
        const bool interrupted=gap>=3;
        if(sum>(interrupted?.0874f:2.f))return true;
        const float extent=std::max(Radius(previous),Radius(view));
        return Distance(previous,view)>std::max(speed*8.f,extent*(interrupted?.1f:.65f));
    }

    // Returns true once when a reference is ready. Re-check an apparent
    // cut on the next trusted frame so a one-frame effect cannot move a lock.
    bool Sample(const Matrix& view,bool& locked){
        const bool cut=Cut(view);
        if(locked&&cut&&!pending){
            pending=true;
            return false;
        }
        pending=false;
        if(cut){
            locked=false;
            samples=stable=0;
            speed=0;
        }else if(havePrevious){
            speed=std::max(speed*.75f,Distance(previous,view));
        }
        previous=view;
        havePrevious=true;
        gap=0;
        if(locked)return false;
        if(!stable||!Steady(candidate,view)){
            candidate=view;
            stable=0;
        }
        ++stable;
        ++samples;
        // A moving gameplay camera may never stop. Bound the initial
        // wait, but never count draws within one frame as multiple samples.
        return stable>=4 || samples>=24;
    }
};
} // namespace rmgxr::tabletop
