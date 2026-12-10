// Input recovery only. Never move/recenter the world or modify saved settings.
using ResetLockedInput=void(*)();ResetLockedInput directResetLockedInput=nullptr;
std::uint64_t directControlsResetSeen=g_controlsResetRequests.load();bool directControlsFocused=false;
void UpdateControlsFocus(bool focused){
 if(!focused){directControlsFocused=false;CoreXRInputSetCameraBasis(false,1,0,0,1);CoreXRInputClear();return;}
 if(!directControlsFocused){directControlsFocused=true;XR::RequestControlsReset();}
}
void ApplyControlsReset(){
 const auto request=g_controlsResetRequests.load();if(request==directControlsResetSeen)return;
 directControlsResetSeen=request;CoreXRInputSetCameraBasis(false,1,0,0,1);CoreXRInputClear();
 if(directResetLockedInput)directResetLockedInput();
 LogInfo("1.11J CONTROLS-RESET queued camera input relearn; world placement and frozen reference retained");
}
