#include "../../Source/RMG/XR/QuestControllerActions.hpp"
#include "../../Source/RMG-Core/XRInputMailbox.hpp"
#include <cassert>
#include <cstring>
#include <iostream>
#include <map>
#include <string>
#include <thread>
#include <atomic>

namespace {
rmgxr::input::Mailbox box;
std::map<XrAction,std::string> names;
std::map<std::string,XrPath> paths;
std::map<std::string,bool> pressed;
unsigned created=0,destroyed=0,syncs=0,bindings=0,attached=0;
bool active=true,failQuery=false,failCreate=false,unsupported=false;
XrResult syncResult=XR_SUCCESS;
XrVector2f left{},right{};
float z=0,r=0,l=0,grip=0;
XrSpaceLocationFlags poseFlags=XR_SPACE_LOCATION_POSITION_VALID_BIT|XR_SPACE_LOCATION_POSITION_TRACKED_BIT;
}
void CoreXRInputSetEnabled(bool on){box.Enable(on);}
bool CoreXRInputEnabled(){return box.Enabled();}
void CoreXRInputPublish(CoreXRInputState state){box.Publish(state);}
void CoreXRInputClear(){box.Publish({});}
bool CoreXRInputRead(CoreXRInputState& state){return box.Read(state);}
XRAPI_ATTR XrResult XRAPI_CALL xrCreateActionSet(XrInstance,const XrActionSetCreateInfo*info,XrActionSet*out){assert(info->type==XR_TYPE_ACTION_SET_CREATE_INFO);*out=(XrActionSet)1;return XR_SUCCESS;}
XRAPI_ATTR XrResult XRAPI_CALL xrCreateAction(XrActionSet,const XrActionCreateInfo*info,XrAction*out){
 if(failCreate)return XR_ERROR_RUNTIME_FAILURE;*out=(XrAction)(std::uintptr_t(++created+10));names[*out]=info->actionName;return XR_SUCCESS;
}
XRAPI_ATTR XrResult XRAPI_CALL xrDestroyActionSet(XrActionSet){++destroyed;return XR_SUCCESS;}
XRAPI_ATTR XrResult XRAPI_CALL xrStringToPath(XrInstance,const char*name,XrPath*out){auto&v=paths[name];if(!v)v=paths.size();*out=v;return XR_SUCCESS;}
XRAPI_ATTR XrResult XRAPI_CALL xrSuggestInteractionProfileBindings(XrInstance,const XrInteractionProfileSuggestedBinding*info){
 if(unsupported)return XR_ERROR_PATH_UNSUPPORTED;bindings=info->countSuggestedBindings;assert(bindings==15);assert(info->interactionProfile==paths["/interaction_profiles/oculus/touch_controller"]);return XR_SUCCESS;
}
XRAPI_ATTR XrResult XRAPI_CALL xrAttachSessionActionSets(XrSession,const XrSessionActionSetsAttachInfo*info){assert(info->countActionSets==1);++attached;return XR_SUCCESS;}
XRAPI_ATTR XrResult XRAPI_CALL xrSyncActions(XrSession,const XrActionsSyncInfo*info){assert(info->countActiveActionSets==1);++syncs;return syncResult;}
XRAPI_ATTR XrResult XRAPI_CALL xrGetActionStateBoolean(XrSession,const XrActionStateGetInfo*info,XrActionStateBoolean*out){if(failQuery)return XR_ERROR_RUNTIME_FAILURE;out->isActive=active;out->currentState=pressed[names[info->action]];return XR_SUCCESS;}
XRAPI_ATTR XrResult XRAPI_CALL xrGetActionStateFloat(XrSession,const XrActionStateGetInfo*info,XrActionStateFloat*out){if(failQuery)return XR_ERROR_RUNTIME_FAILURE;out->isActive=active;const auto name=names[info->action];out->currentState=name=="z"?z:name=="r"?r:name=="l"?l:grip;return XR_SUCCESS;}
XRAPI_ATTR XrResult XRAPI_CALL xrGetActionStateVector2f(XrSession,const XrActionStateGetInfo*info,XrActionStateVector2f*out){if(failQuery)return XR_ERROR_RUNTIME_FAILURE;out->isActive=active;out->currentState=names[info->action]=="move"?left:right;return XR_SUCCESS;}
XRAPI_ATTR XrResult XRAPI_CALL xrCreateActionSpace(XrSession,const XrActionSpaceCreateInfo*info,XrSpace*out){assert(info->poseInActionSpace.orientation.w==1);*out=(XrSpace)(uintptr_t(names[info->action]=="left_pose"?101:102));return XR_SUCCESS;}
XRAPI_ATTR XrResult XRAPI_CALL xrDestroySpace(XrSpace){return XR_SUCCESS;}
XRAPI_ATTR XrResult XRAPI_CALL xrGetActionStatePose(XrSession,const XrActionStateGetInfo*,XrActionStatePose*out){out->isActive=active;return failQuery?XR_ERROR_RUNTIME_FAILURE:XR_SUCCESS;}
XRAPI_ATTR XrResult XRAPI_CALL xrLocateSpace(XrSpace space,XrSpace,XrTime time,XrSpaceLocation*out){assert(time>0);out->locationFlags=poseFlags;out->pose.position.x=(uintptr_t(space)==101)?-.2f:.2f;return XR_SUCCESS;}
int main(){
 using namespace XR::quest;
 Actions actions;assert(!actions.Poll(true)&&syncs==0);assert(actions.Initialize((XrInstance)1,(XrSession)2));assert(created==15&&attached==1&&bindings==15);
 for(const auto&[name,path]:paths)assert(name.find("/system/")==std::string::npos); // Meta system button untouched.
 pressed["a"]=true;left={1,0};assert(actions.Poll(true));CoreXRInputState state;assert(CoreXRInputRead(state)&&state.buttons==128&&state.x==85&&state.y==0);
 right={-1,1};z=1;r=1;l=1;pressed["start"]=true;assert(actions.Poll(true));assert(CoreXRInputRead(state));assert((state.buttons&0x3b30)==0x3a30);
 const auto before=syncs;assert(!actions.Poll(false)&&syncs==before&&!CoreXRInputRead(state));
 syncResult=XR_SESSION_NOT_FOCUSED;assert(!actions.Poll(true)&&!CoreXRInputRead(state));syncResult=XR_SUCCESS;
 failQuery=true;assert(!actions.Poll(true)&&!CoreXRInputRead(state));failQuery=false;
 active=false;assert(!actions.Poll(true)&&!CoreXRInputRead(state));active=true;
 assert(actions.Poll(true));CoreXRInputSetEnabled(false);
 pressed["dpad_modifier"]=pressed["right_click"]=true;
 assert(actions.Poll(true)&&actions.Raw().dpad&&actions.RightClickDown()&&!CoreXRInputRead(state));
 CoreXRInputSetEnabled(true);assert(actions.Poll(true)&&!CoreXRInputRead(state));
 pressed["dpad_modifier"]=pressed["right_click"]=false;
 float distance=0;assert(actions.Hands((XrSpace)3,123,distance)&&std::abs(distance-.4f)<1e-5f);
 poseFlags=XR_SPACE_LOCATION_POSITION_VALID_BIT;assert(!actions.Hands((XrSpace)3,123,distance));poseFlags|=XR_SPACE_LOCATION_POSITION_TRACKED_BIT;
 XrPosef hand{};assert(!actions.HandPose(0,(XrSpace)3,123,hand)); // position alone cannot rotate the world
 poseFlags|=XR_SPACE_LOCATION_ORIENTATION_VALID_BIT|XR_SPACE_LOCATION_ORIENTATION_TRACKED_BIT;
 assert(actions.HandPose(0,(XrSpace)3,123,hand)&&hand.position.x==-.2f);assert(actions.HandPose(1,(XrSpace)3,123,hand)&&hand.position.x==.2f);assert(!actions.HandPose(2,(XrSpace)3,123,hand));
 poseFlags&=~XR_SPACE_LOCATION_ORIENTATION_TRACKED_BIT;assert(!actions.HandPose(0,(XrSpace)3,123,hand));poseFlags|=XR_SPACE_LOCATION_ORIENTATION_TRACKED_BIT;
 actions.SetEditing(true);assert(actions.Poll(true)&&!CoreXRInputRead(state));
 pressed.clear();pressed["x"]=true;
 assert(actions.Poll(true)&&actions.Raw().x&&!actions.Raw().b&&!CoreXRInputRead(state));
 actions.SetEditing(false);assert(actions.Poll(true)&&!CoreXRInputRead(state));
 pressed.clear();left=right={};z=r=l=grip=0;assert(actions.Poll(true));pressed["a"]=true;assert(actions.Poll(true)&&CoreXRInputRead(state)&&state.buttons==128);
 pressed.clear();left=right={};z=r=l=grip=0;assert(actions.Poll(true));pressed["dpad_modifier"]=true;pressed["right_click"]=true;
 assert(actions.Poll(true)&&!CoreXRInputRead(state));pressed["dpad_modifier"]=false;assert(actions.Poll(true)&&!CoreXRInputRead(state));pressed.clear();assert(actions.Poll(true));pressed["right_click"]=true;assert(actions.Poll(true)&&CoreXRInputRead(state)&&state.buttons==16);
 pressed.clear();left=right={};assert(actions.Poll(true));assert(actions.ToggleDpad()&&actions.DpadLatched());assert(actions.Poll(true));left={1,0};assert(actions.Poll(true)&&CoreXRInputRead(state)&&state.buttons==1&&state.x==0&&state.y==0&&!actions.Raw().dpad);
 assert(!actions.Poll(false)&&actions.DpadLatched());assert(actions.Poll(true)&&CoreXRInputRead(state)&&state.buttons==1);
 assert(!actions.ToggleDpad());left={};assert(actions.Poll(true));left={1,0};assert(actions.Poll(true)&&CoreXRInputRead(state)&&state.buttons==0&&state.x==85);
 actions.Destroy();assert(!actions.DpadLatched()&&!CoreXRInputRead(state)&&destroyed==1);actions.Destroy();assert(destroyed==1);
 Actions rejected;unsupported=true;assert(!rejected.Initialize((XrInstance)1,(XrSession)2)&&destroyed==2&&attached==1);unsupported=false;failCreate=true;assert(!rejected.Initialize((XrInstance)1,(XrSession)2)&&destroyed==3);failCreate=false;
 Controls c;c.active=true;c.lx=c.ly=1;auto n=Map(c);assert(n.x==69&&n.y==69);
 c.lx=.1f;c.ly=0;assert(Map(c).x==0);c.lx=std::nanf("");c.ly=INFINITY;c.rx=-INFINITY;c.z=std::nanf("");n=Map(c);assert(n.x==0&&n.y==0&&n.buttons==0);
 c={};c.active=true;c.dpad=true;c.lx=-1;c.ly=1;n=Map(c);assert(n.buttons==10&&n.x==0&&n.y==0);
 c={};c.active=true;c.b=c.cUp=true;c.rightGrip=1;assert(Map(c).buttons==(64+2048+4096));c.active=false;assert(!Map(c).active&&Map(c).buttons==0);
 // Exact dead-zone/octagonal bounds and Y direction over the full input grid.
 for(int x=-100;x<=100;++x)for(int y=-100;y<=100;++y){c={};c.active=true;c.lx=x/100.f;c.ly=y/100.f;n=Map(c);assert(std::abs(n.x)<=85&&std::abs(n.y)<=85&&std::abs(n.x)+std::abs(n.y)<=138);assert(n.x*x>=0&&n.y*y>=0);}
 // Independently remap physical X, release old buttons on live changes, swap sticks.
 pressed.clear();left=right={};z=r=l=grip=0;
 Actions custom;assert(custom.Initialize((XrInstance)1,(XrSession)2));assert(custom.Poll(true));
 Bindings b;b.buttons[0]=7;b.buttons[2]=8;liveBindings.store(b.Pack());pressed["a"]=true;
 assert(custom.Poll(true)&&!CoreXRInputRead(state));pressed.clear();assert(custom.Poll(true));
 pressed["a"]=true;assert(custom.Poll(true)&&CoreXRInputRead(state)&&state.buttons==64);
 pressed.clear();pressed["x"]=true;assert(custom.Poll(true)&&CoreXRInputRead(state)&&state.buttons==128);
 pressed.clear();assert(custom.Poll(true));custom.Destroy();liveBindings.store(Bindings{}.Pack());
 b={};b.left=1;b.right=0;c={};c.active=true;c.lx=1;c.ry=1;n=MapBindings(c,b);assert(n.buttons==256&&n.y==85&&n.x==0);
 b.buttons.fill(0);b.left=b.right=3;c.a=c.b=c.x=c.cUp=true;c.z=c.r=c.l=c.rightGrip=1;n=MapBindings(c,b);assert(n.buttons==0&&n.x==0&&n.y==0);
 b={};assert(Bindings::Unpack(b.Pack()).Pack()==b.Pack());
 b.left=b.right=0;c={};c.active=c.a=true;c.lx=c.ry=1;
 n=MapBindings(c,b);assert(n.x==69&&n.y==69&&n.buttons==128);
 c.ry=0;c.rx=-1;n=MapBindings(c,b);assert(n.x==0&&n.y==0);
 c.rx=1;n=MapBindings(c,b);assert(n.x==85&&n.y==0);
 for(int i=0;i<10;++i)for(int target=0;target<=14;++target){b={};b.buttons.fill(0);b.buttons[i]=target;c={};c.active=true;
  switch(i){case 0:c.a=true;break;case 1:c.b=true;break;case 2:c.x=true;break;case 3:c.cUp=true;break;case 4:c.start=true;break;case 5:c.rightClick=true;break;case 6:c.z=1;break;case 7:c.r=1;break;case 8:c.l=1;break;case 9:c.rightGrip=1;break;}
  assert(MapBindings(c,b).buttons==(target?1u<<(target-1):0));}
 rmgxr::input::Mailbox mailbox;const auto now=rmgxr::input::Mailbox::Clock::now();mailbox.Publish({true,128,85,-85},now);assert(mailbox.Read(state,now+std::chrono::milliseconds(250)));assert(!mailbox.Read(state,now+std::chrono::milliseconds(251))&&!mailbox.Read(state,now-std::chrono::milliseconds(1)));
 mailbox.Enable(false);assert(!mailbox.Read(state,now));mailbox.Enable(true);assert(!mailbox.Read(state,now));
 std::uint32_t physical=64U|(85U<<16);rmgxr::input::Mailbox::Merge({true,128,0,0},physical);assert(physical==(192U|(85U<<16)));rmgxr::input::Mailbox::Merge({true,16,0,85},physical);assert((physical>>16)==85);rmgxr::input::Mailbox::Merge({true,0,-85,85},physical);assert(std::int8_t(physical>>16)==-85&&std::int8_t(physical>>24)==85);
 // Heading correction follows merge, so physical and Quest sticks rotate once.
 mailbox.CameraBasis(true,.9997852445f,.0207245685f,-.0207245685f,.9997852445f,now);
 std::uint32_t diagonal=(53U<<16)|(85U<<24)|128U;mailbox.Transform(diagonal,now);
 assert((diagonal&0xffff)==128&&std::abs(std::int8_t(diagonal>>16))+std::abs(std::int8_t(diagonal>>24))<=138);
 mailbox.CameraYaw(true,1.57079632679f,now);std::uint32_t forward=0x91U|(85U<<24);mailbox.Transform(forward,now);assert((forward&0xffff)==0x91&&std::int8_t(forward>>16)==-85&&std::int8_t(forward>>24)==0);
 mailbox.CameraYaw(true,-1.57079632679f,now);forward=85U<<24;mailbox.Transform(forward,now);assert(std::int8_t(forward>>16)==85&&std::int8_t(forward>>24)==0);
 forward=85U<<24;mailbox.Transform(forward,now+std::chrono::milliseconds(251));assert(forward==(85U<<24));mailbox.CameraYaw(true,NAN,now);mailbox.Transform(forward,now);assert(forward==(85U<<24));mailbox.CameraYaw(false,1,now);mailbox.Transform(forward,now);assert(forward==(85U<<24));
 mailbox.Enable(false);mailbox.CameraYaw(true,1.57079632679f,now);forward=85U<<24;mailbox.Transform(forward,now);assert(std::int8_t(forward>>16)==-85); // independent of Quest checkbox
 mailbox.Enable(true);
 std::atomic<bool> done=false;std::thread writer([&]{for(int i=0;i<25000;++i)mailbox.Publish(i&1?CoreXRInputState{true,128,85,-85}:CoreXRInputState{true,64,-85,85});done=true;});while(!done){if(mailbox.Read(state))assert((state.buttons==128&&state.x==85&&state.y==-85)||(state.buttons==64&&state.x==-85&&state.y==85));}writer.join();
 std::cout<<"Quest input PASS: actual action creation/15 Touch bindings + grip pose spaces/attach/sync/query, focus/positive-not-focused/disconnect/error/disable/release, cleanup/fallback; 40401 stick samples, N64 bits/octagonal/deadzone/D-pad, NaN, TTL, physical merge and atomic snapshots. Mock runtime; headset not tested.\n";
}
