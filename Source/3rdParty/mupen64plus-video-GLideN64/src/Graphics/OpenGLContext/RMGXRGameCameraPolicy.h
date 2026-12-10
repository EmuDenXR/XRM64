#pragma once
#include "RMGXRFrameEnvironment.h"
#include <cstdlib>
#include <N64.h>
#include "RMGXRNativeSkyMath.h"
#include "RMGXRCameraProjectionFactor.h"
namespace rmgxr::camera_policy {
inline bool Inverse(const float*p,camera::Matrix&inverse){
    if(camera::InversePerspective(p,inverse)){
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
    const char*flag=rmgxr::frame_environment::Get(rmgxr::frame_environment::Key::GENERIC_PROJECTION);
    return flag&&flag[0]=='1'&&HEADER&&camera::InverseCameraProjection(p,inverse,true);
}
}
