#include "ElementCapturePolicy.h"
#include <cassert>
#include <iostream>
using rmgxr::element_capture::Enabled;
int main(){
 for(bool xr:{false,true}){assert(Enabled(xr,nullptr)==xr);assert(Enabled(xr,"")==xr);assert(Enabled(xr,"1")==xr);assert(!Enabled(xr,"0"));}
 // Switching flat -> XR must use the original launch preference, not a runtime
 // zero written by the flat session. Repeated XR sessions preserve explicit OFF.
 const char*defaultLaunch="";assert(!Enabled(false,defaultLaunch));assert(Enabled(true,defaultLaunch));
 const char*performanceLaunch="0";for(unsigned rom=0;rom<3;++rom){assert(!Enabled(true,performanceLaunch));assert(!Enabled(false,performanceLaunch));}
 const char*inspectorLaunch="1";assert(Enabled(true,inspectorLaunch));assert(!Enabled(false,inspectorLaunch));assert(Enabled(true,inspectorLaunch));
 std::cout<<"Element capture policy PASS: XR default and explicit inspector ON, explicit performance OFF, flat OFF, mode changes and repeated ROM sessions respect immutable launch choice\n";
}
