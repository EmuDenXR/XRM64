#pragma once
#include "QuestQuickSettings.hpp"
#include "NativeCameraProjection.hpp"

namespace XR::quest {
// Field settings stay live. A restored or explicitly kept battle layout
// takes precedence over fitting the field to the arena on first entry.
struct PaperBattleLayout {
    ResizeSizes stage{};
    QuickSettings options{};
    bool hasOptions=false;
    bool active=false, edited=false, editedOnEntry=false;

    void Keep(const ResizeSizes& sizes) {
        stage=sizes;
        edited=true;
    }

    // The neutral wide shot looks at (0,60,0), 500 game units from the
    // camera. Centre the command panel on that point in the table's local
    // axes. This also works for a resized, tilted or rotated table.
    static void FitHud(ResizeSizes& s,float unitsPerMetre) {
        using namespace rmgxr::projection;
        const XrPosef origin{{0,0,0,1},{0,0,0}};
        const auto pose=PlaceWorld(origin,{s.world,s.worldX,s.worldY,s.worldDepth,s.yaw,s.pitch,s.roll});
        const auto m=PoseMatrix(pose);
        const float scale=s.world/unitsPerMetre,depth=500.f*scale;
        s.hud=std::clamp(384.f*scale,PanelMinSize,12.f);
        s.hudX=std::clamp(m[12]-m[8]*depth,-PanelOffsetLimit,PanelOffsetLimit);
        s.hudY=std::clamp(m[13]-m[9]*depth,-PanelOffsetLimit,PanelOffsetLimit);
        s.hudDistance=std::clamp(m[10]*depth-m[14],-PanelDepthLimit,PanelDepthLimit);
        s.hudYaw=s.yaw;s.hudPitch=s.pitch;s.hudRoll=s.roll;
    }
    bool Select(bool battle,const ResizeSizes& field,bool roomHud,float unitsPerMetre) {
        if(active==battle)return false;
        active=battle;
        if(active&&!edited){
            stage=field;
            if(roomHud)FitHud(stage,unitsPerMetre);
        }
        return true;
    }
    void Update(ResizeSizes& sizes,int before,int target,bool changed,const ResizeInput& input,
                bool roomHud,float unitsPerMetre) {
        if(!before&&target)editedOnEntry=edited;
        if(!changed)return;
        if(!target&&before&&input.b)edited=editedOnEntry; // Resize restored the edit-entry pose.
        else {
            if(input.x&&roomHud&&(target==2||target==4))FitHud(sizes,unitsPerMetre);
            edited=true;
        }
        stage=sizes;
    }
};
}
