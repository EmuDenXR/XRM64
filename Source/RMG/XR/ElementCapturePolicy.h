#pragma once
namespace rmgxr::element_capture {
// Use the immutable launch preference, not the value written for a previous
// ROM/session. Default XR sessions retain Inspector availability.
inline bool Enabled(bool xr,const char*launchPreference){
 return xr&&(!launchPreference||!launchPreference[0]||launchPreference[0]!='0');
}
}
