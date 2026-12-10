#include "XRInputMailbox.hpp"
#include "Library.hpp"
namespace { rmgxr::input::Mailbox input; }
CORE_EXPORT void CoreXRInputSetEnabled(bool on){input.Enable(on);}
CORE_EXPORT bool CoreXRInputEnabled(){return input.Enabled();}
CORE_EXPORT void CoreXRInputPublish(CoreXRInputState state){input.Publish(state);}
CORE_EXPORT void CoreXRInputClear(){input.Publish({});}
CORE_EXPORT bool CoreXRInputRead(CoreXRInputState& state){return input.Read(state);}
CORE_EXPORT void CoreXRInputSetCameraYaw(bool active,float radians){input.CameraYaw(active,radians);}
CORE_EXPORT void CoreXRInputSetCameraBasis(bool active,float xx,float xy,float yx,float yy){input.CameraBasis(active,xx,xy,yx,yy);}
CORE_EXPORT void CoreXRInputMerge(unsigned control,std::uint32_t& keys){
    if(control!=0)return;
    CoreXRInputState state;if(input.Read(state))rmgxr::input::Mailbox::Merge(state,keys);
    input.Transform(keys);
}
