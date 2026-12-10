#include "LiveModeRequest.hpp"
#include "LiveSessionSettings.hpp"
#include <cassert>
#include <iostream>
int main(){
    using namespace rmgxr::live_mode;
    assert(Take()==-1);
    Request(7); assert(Take()==7&&Take()==-1);
    for(int i=0;i<100;++i){Request(2);Request(7);}
    assert(Take()==7);
    Request(0); assert(Take()==0);
    Request(-1);Request(8);assert(Take()==-1);
    active=2;Request(7);assert(active==2);active=Take();assert(active==7);
    Request(2);active=Take();assert(active==2);
    // Only the render owner changes the backend after a key press.
    ToggleVr(); assert(active==2); assert(Take()==0);
    active=0; ToggleVr(); assert(Take()==2);
    // Restore the selected OpenXR screen rather than a hardcoded mode.
    active=1; ToggleVr(); assert(Take()==0);
    active=0; ToggleVr(); assert(Take()==1);
    // Fast double presses cancel without briefly starting another backend.
    active=2; ToggleVr(); ToggleVr(); assert(Take()==2);
    active=0; ToggleVr(); ToggleVr(); assert(Take()==0);
    // New explicit settings requests take precedence over queued toggles.
    active=0; ToggleVr(); Request(1); assert(Take()==1);
    active=1; ToggleVr(); assert(Take()==0);
    active=0; ToggleVr(); assert(Take()==1);
    // Standalone SBS is not headset VR; never restore it as VR.
    lastVr=2;active=7;ToggleVr();assert(Take()==2);
    // Flat startup can enter native VR without a previous session.
    lastVr=2;active=-1;ToggleVr(0);assert(Take()==2);
    RememberVr(1);active=0;ToggleVr();assert(Take()==1);
    XR::LiveSessionSettings settings;
    assert(settings.Begin(false)); // First activation from a cold Flat start.
    assert(!settings.Begin(false)); // Preserve live sizing on subsequent switches.
    settings.Reset();assert(settings.Begin(false)); // Different ROM/profile.
    assert(settings.Begin(true)); // Explicit initial boot always refreshes.
    std::cout<<"Live mode PASS: GL-owner queue, VR/Flat restore, rapid presses, settings priority and standalone SBS isolation\n";
}
