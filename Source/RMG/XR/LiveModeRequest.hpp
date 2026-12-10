#pragma once
#include <atomic>
namespace rmgxr::live_mode {
inline std::atomic<int> pending{-1},active{-1};
inline std::atomic<int> lastVr{2};
inline void RememberVr(int mode){if(mode>0&&mode<7)lastVr.store(mode,std::memory_order_release);}
inline void Request(int mode){if(mode>=0&&mode<=7){RememberVr(mode);pending.store(mode,std::memory_order_release);}}
inline int Take(){return pending.exchange(-1,std::memory_order_acq_rel);}
// Compose rapid key presses against the queued request, not a stale backend.
inline void ToggleVr(int configuredMode=2){
    int current=pending.load(std::memory_order_acquire);
    if(current<0)current=active.load(std::memory_order_acquire);
    if(current<0){current=configuredMode;RememberVr(configuredMode);}
    if(current>0&&current<7){RememberVr(current);Request(0);}
    else Request(lastVr.load(std::memory_order_acquire));
}
}
