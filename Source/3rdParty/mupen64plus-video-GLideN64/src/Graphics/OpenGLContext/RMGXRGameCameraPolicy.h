#pragma once
#include "RMGXRFrameEnvironment.h"
#include "RMGXRBanjoDraw.h"
#include <cstdlib>
#include <N64.h>
#include "RMGXRNativeSkyMath.h"
#include "RMGXRCameraProjectionFactor.h"
namespace rmgxr::camera_policy {
inline bool Perspective(const float*p,camera::Matrix&inverse){
    if(!camera::InversePerspective(p,inverse))return false;
    // A canonical source lens can reflect a screen axis intentionally.
    // Native eye lenses have positive focal axes: retain that reflection
    // in the recovered view, rather than undoing it with the source lens.
    // Baked camera matrices are ambiguous and keep their existing policy.
    bool canonical=true;
    for(unsigned i:{1U,2U,3U,4U,6U,7U,12U,13U,15U})canonical&=p[i]==0;
    if(canonical)for(unsigned axis=0;axis<2;++axis)if(p[axis*5]<0)
        for(unsigned column=0;column<4;++column)inverse[column*4+axis]=-inverse[column*4+axis];
    return true;
}

inline bool Inverse(const float*p,camera::Matrix&inverse){
    // Only the lens calculation is pure. Keep generic-projection policy,
    // failed solves and forced camera recovery on their original paths.
    if(stereo_draw::state.matrices){
        static thread_local camera::ProjectionFactorCache lens;
        if(lens.Get(p,inverse,false,[](const float* input,camera::Matrix& out,bool){
            return Perspective(input,out);
        }))return true;
    }else if(Perspective(p,inverse))return true;
    const char*flag=rmgxr::frame_environment::Get(rmgxr::frame_environment::Key::GENERIC_PROJECTION);
    return flag&&flag[0]=='1'&&HEADER&&camera::InverseCameraProjection(p,inverse,true);
}

// Ordinary world meshes often share both eye poses and a lens across a
// whole display list. Cache only the final products, after all camera
// observations. Different eyes, offsets and rounding modes must miss.
class WorldPairCache {
    using Matrix=camera::Matrix;
    using Pair=std::array<Matrix,2>;
    Pair eyes{},result{};
    Matrix correction{},lens{};
    unsigned controls=0;
    bool valid=false;
    static bool Same(const Matrix& a,const Matrix& b){
        return std::memcmp(a.data(),b.data(),16*sizeof(float))==0;
    }
public:
    bool Apply(const Pair& poses,const Matrix& offset,const Matrix& inverse,Pair& out){
        unsigned arithmetic=0;
        const bool known=camera::ArithmeticControls(arithmetic);
        if(known && valid && controls==arithmetic && Same(lens,inverse) &&
           Same(correction,offset) && Same(eyes[0],poses[0]) && Same(eyes[1],poses[1])){
            out=result;
            return true;
        }
        for(unsigned eye=0;eye<2;++eye)
            out[eye]=camera::Multiply(camera::Multiply(poses[eye],offset),inverse);
        valid=known;
        if(known){
            controls=arithmetic;eyes=poses;correction=offset;lens=inverse;result=out;
        }
        return false;
    }
};
}
