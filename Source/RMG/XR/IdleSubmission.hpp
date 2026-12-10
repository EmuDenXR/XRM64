#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace rmgxr::idle_submission {
// No new pixels: the compositor already owns the last complete pair, including
// its original render pose. Avoid another blocking wait inside its next refresh
// interval. Real draw entry points never call this policy. Periodic idle frames
// resume after at most one period (capped at20ms), so controls/events stay live.
inline bool Coalesce(bool eligible,double nowMs,double submittedMs,std::int64_t periodNs) {
    if(!eligible||!std::isfinite(nowMs)||!std::isfinite(submittedMs)||
       submittedMs<=0||nowMs<submittedMs||periodNs<1000000||periodNs>100000000)
        return false;
    return nowMs-submittedMs<std::min(20.,double(periodNs)*.000001);
}
}
