#pragma once
#include "QuestControllerMapping.hpp"
#include <openxr/openxr.h>
#include <array>
#include <cstdio>
#include <vector>

namespace XR::quest {
// Called only on the session/graphics owner. No XR calls from GetKeys.
class Actions {
public:
    bool Initialize(XrInstance instance,XrSession session){
        XrActionSetCreateInfo setInfo{XR_TYPE_ACTION_SET_CREATE_INFO};
        std::snprintf(setInfo.actionSetName,sizeof(setInfo.actionSetName),"quest_n64");
        std::snprintf(setInfo.localizedActionSetName,sizeof(setInfo.localizedActionSetName),"Quest N64 controls");
        if(XR_FAILED(xrCreateActionSet(instance,&setInfo,&set)))return false;
        owner=session;
        const char*names[]={"move","c_buttons","a","b","start","dpad_modifier","c_up","z","r","l","right_grip","right_click","left_pose","right_pose","x"};
        for(unsigned i=0;i<Count;++i){
            XrActionCreateInfo info{XR_TYPE_ACTION_CREATE_INFO};
            std::snprintf(info.actionName,sizeof(info.actionName),"%s",names[i]);
            std::snprintf(info.localizedActionName,sizeof(info.localizedActionName),"%s",names[i]);
            info.actionType=i<2?XR_ACTION_TYPE_VECTOR2F_INPUT:i<7||i==RightClick||i==X?XR_ACTION_TYPE_BOOLEAN_INPUT:(i==LeftPose||i==RightPose)?XR_ACTION_TYPE_POSE_INPUT:XR_ACTION_TYPE_FLOAT_INPUT;
            if(XR_FAILED(xrCreateAction(set,&info,&actions[i]))){Destroy();return false;}
        }
        std::vector<XrActionSuggestedBinding> bindings;
        auto bind=[&](unsigned i,const char*path){XrPath p=XR_NULL_PATH;if(XR_FAILED(xrStringToPath(instance,path,&p)))return false;bindings.push_back({actions[i],p});return true;};
        const bool paths=bind(Move,"/user/hand/left/input/thumbstick")&&bind(CButtons,"/user/hand/right/input/thumbstick")&&
            bind(A,"/user/hand/right/input/a/click")&&bind(B,"/user/hand/right/input/b/click")&&bind(X,"/user/hand/left/input/x/click")&&
            bind(Start,"/user/hand/left/input/menu/click")&&bind(RightClick,"/user/hand/right/input/thumbstick/click")&&
            bind(Dpad,"/user/hand/left/input/thumbstick/click")&&bind(CUp,"/user/hand/left/input/y/click")&&
            bind(Z,"/user/hand/left/input/trigger/value")&&bind(R,"/user/hand/right/input/trigger/value")&&
            bind(L,"/user/hand/left/input/squeeze/value")&&bind(RightGrip,"/user/hand/right/input/squeeze/value")&&
            bind(LeftPose,"/user/hand/left/input/grip/pose")&&bind(RightPose,"/user/hand/right/input/grip/pose");
        XrPath profile=XR_NULL_PATH;
        if(!paths||XR_FAILED(xrStringToPath(instance,"/interaction_profiles/oculus/touch_controller",&profile))){Destroy();return false;}
        XrInteractionProfileSuggestedBinding suggestion{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
        suggestion.interactionProfile=profile;suggestion.countSuggestedBindings=unsigned(bindings.size());suggestion.suggestedBindings=bindings.data();
        if(XR_FAILED(xrSuggestInteractionProfileBindings(instance,&suggestion))){Destroy();return false;}
        XrSessionActionSetsAttachInfo attach{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO};attach.countActionSets=1;attach.actionSets=&set;
        if(XR_FAILED(xrAttachSessionActionSets(session,&attach))){Destroy();return false;}
        for(unsigned hand=0;hand<2;++hand){XrActionSpaceCreateInfo space{XR_TYPE_ACTION_SPACE_CREATE_INFO};space.action=actions[LeftPose+hand];space.poseInActionSpace.orientation.w=1;
            if(XR_FAILED(xrCreateActionSpace(owner,&space,&spaces[hand]))){DestroySpaces();break;}}
        return true;
    }
    void SetEditing(bool on){editing=on;if(on){releaseGate=true;CoreXRInputClear();}}
    const Controls& Raw()const{return raw;}
    bool RightClickDown()const{return rightClick;}
    bool DpadLatched()const{return dpadLatched;}
    bool ToggleDpad(){dpadLatched=!dpadLatched;releaseGate=true;CoreXRInputClear();return dpadLatched;}
    bool HandPose(unsigned h,XrSpace base,XrTime time,XrPosef&out){
        if(h>1||!raw.active||!base||time<=0||!spaces[h])return false;
        XrActionStateGetInfo get{XR_TYPE_ACTION_STATE_GET_INFO};get.action=actions[LeftPose+h];XrActionStatePose state{XR_TYPE_ACTION_STATE_POSE};
        if(xrGetActionStatePose(owner,&get,&state)!=XR_SUCCESS||!state.isActive)return false;
        XrSpaceLocation location{XR_TYPE_SPACE_LOCATION};const auto required=XR_SPACE_LOCATION_POSITION_VALID_BIT|XR_SPACE_LOCATION_POSITION_TRACKED_BIT|XR_SPACE_LOCATION_ORIENTATION_VALID_BIT|XR_SPACE_LOCATION_ORIENTATION_TRACKED_BIT;
        if(xrLocateSpace(spaces[h],base,time,&location)!=XR_SUCCESS||(location.locationFlags&required)!=required)return false;
        out=location.pose;return true;
    }
    bool Hands(XrSpace base,XrTime time,float&distance){
        if(!raw.active||!base||time<=0||!spaces[0]||!spaces[1])return false;
        XrVector3f positions[2]{};
        for(unsigned h=0;h<2;++h){XrActionStateGetInfo get{XR_TYPE_ACTION_STATE_GET_INFO};get.action=actions[LeftPose+h];XrActionStatePose pose{XR_TYPE_ACTION_STATE_POSE};
            if(xrGetActionStatePose(owner,&get,&pose)!=XR_SUCCESS||!pose.isActive)return false;
            XrSpaceLocation location{XR_TYPE_SPACE_LOCATION};const auto required=XR_SPACE_LOCATION_POSITION_VALID_BIT|XR_SPACE_LOCATION_POSITION_TRACKED_BIT;
            if(xrLocateSpace(spaces[h],base,time,&location)!=XR_SUCCESS||(location.locationFlags&required)!=required)return false;
            positions[h]=location.pose.position;
        }
        distance=std::hypot(std::hypot(positions[0].x-positions[1].x,positions[0].y-positions[1].y),positions[0].z-positions[1].z);
        return std::isfinite(distance);
    }
    void DestroySpaces(){for(auto&space:spaces)if(space){xrDestroySpace(space);space=XR_NULL_HANDLE;}}
    bool Poll(bool focused){
        if(!focused||set==XR_NULL_HANDLE){raw={};rightClick=false;CoreXRInputClear();return false;}
        const XrActiveActionSet active{set,XR_NULL_PATH};XrActionsSyncInfo sync{XR_TYPE_ACTIONS_SYNC_INFO};sync.countActiveActionSets=1;sync.activeActionSets=&active;
        // XR_SESSION_NOT_FOCUSED is a positive status, not XR_FAILED.
        if(xrSyncActions(owner,&sync)!=XR_SUCCESS){raw={};rightClick=false;CoreXRInputClear();return false;}
        Controls controls;bool ok=true;
        auto boolean=[&](unsigned i){XrActionStateGetInfo info{XR_TYPE_ACTION_STATE_GET_INFO};info.action=actions[i];XrActionStateBoolean value{XR_TYPE_ACTION_STATE_BOOLEAN};if(XR_FAILED(xrGetActionStateBoolean(owner,&info,&value))){ok=false;return false;}controls.active|=bool(value.isActive);return value.isActive&&value.currentState;};
        auto scalar=[&](unsigned i){XrActionStateGetInfo info{XR_TYPE_ACTION_STATE_GET_INFO};info.action=actions[i];XrActionStateFloat value{XR_TYPE_ACTION_STATE_FLOAT};if(XR_FAILED(xrGetActionStateFloat(owner,&info,&value))){ok=false;return 0.f;}controls.active|=bool(value.isActive);return value.isActive?value.currentState:0.f;};
        auto stick=[&](unsigned i){XrActionStateGetInfo info{XR_TYPE_ACTION_STATE_GET_INFO};info.action=actions[i];XrActionStateVector2f value{XR_TYPE_ACTION_STATE_VECTOR2F};if(XR_FAILED(xrGetActionStateVector2f(owner,&info,&value))){ok=false;return XrVector2f{};}controls.active|=bool(value.isActive);return value.isActive?value.currentState:XrVector2f{};};
        const auto left=stick(Move),right=stick(CButtons);controls.lx=left.x;controls.ly=left.y;controls.rx=right.x;controls.ry=right.y;
        controls.a=boolean(A);controls.b=boolean(B);controls.start=boolean(Start);rightClick=boolean(RightClick);controls.rightClick=rightClick;controls.x=boolean(X);controls.dpad=boolean(Dpad);controls.cUp=boolean(CUp);
        controls.z=scalar(Z);controls.r=scalar(R);controls.l=scalar(L);controls.rightGrip=scalar(RightGrip);
        if(!ok){raw={};rightClick=false;CoreXRInputClear();return false;}
        raw=controls;raw.start|=rightClick; // Preserve physical scene-edit/gesture shortcuts independently of game bindings.
        if(!CoreXRInputEnabled()){
            releaseGate=true;
            CoreXRInputClear();
            return controls.active;
        }
        const auto binding=liveBindings.load();if(binding!=bindingsSeen){bindingsSeen=binding;releaseGate=true;CoreXRInputClear();}
        const bool chord=controls.dpad&&rightClick;
        if(chord||editing)releaseGate=true;
        const bool neutral=!controls.a&&!controls.b&&!controls.x&&!rightClick&&!controls.start&&!controls.cUp&&!controls.dpad&&controls.l<.2f&&controls.rightGrip<.2f&&controls.z<.2f&&controls.r<.2f&&std::hypot(controls.lx,controls.ly)<.15f&&std::hypot(controls.rx,controls.ry)<.15f;
        if(!editing&&!chord&&neutral)releaseGate=false;
        auto mapped=controls;mapped.dpad|=dpadLatched;
        if(editing||chord||releaseGate)CoreXRInputClear();else CoreXRInputPublish(MapBindings(mapped,Bindings::Unpack(binding)));return controls.active;
    }
    // Destroy after the attached session, before its instance.
    void Destroy(){DestroySpaces();raw={};rightClick=editing=releaseGate=dpadLatched=false;CoreXRInputClear();if(set!=XR_NULL_HANDLE)xrDestroyActionSet(set);set=XR_NULL_HANDLE;owner=XR_NULL_HANDLE;actions.fill(XR_NULL_HANDLE);}
private:
    enum {Move,CButtons,A,B,Start,Dpad,CUp,Z,R,L,RightGrip,RightClick,LeftPose,RightPose,X,Count};
    std::uint64_t bindingsSeen=liveBindings.load();
    Controls raw{};bool rightClick=false,editing=false,releaseGate=false,dpadLatched=false;std::array<XrSpace,2>spaces{};
    XrActionSet set=XR_NULL_HANDLE;
    XrSession owner=XR_NULL_HANDLE;
    std::array<XrAction,Count> actions{};
};
}
