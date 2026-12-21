#pragma once
#include "QuestQuickSettings.hpp"
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <string>

namespace XR::quest::battle_profile {
inline constexpr char Key[] = "PaperBattleLayout";

inline constexpr char OptionsKey[] = "PaperBattleOptions";
inline bool ValidOptions(const QuickSettings& q){
    return q.mr>=0 && q.mr<=2 && q.camera>=0 && q.camera<=rmgxr::paper_tabletop::Hybrid &&
        q.hudPlacement>=0 && q.hudPlacement<=1 && q.backgroundPlacement>=0 && q.backgroundPlacement<=1 &&
        q.depth>=0 && q.depth<=3 && q.parallax>=0 && q.parallax<=3 && q.copies>=0 && q.copies<=16;
}

inline std::string EncodeOptions(const QuickSettings& q){
    if(!ValidOptions(q))return {};
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out<<std::setprecision(std::numeric_limits<float>::max_digits10)
       <<"v1 "<<q.mr<<' '<<q.hideBackdrop<<' '<<q.camera<<' '<<q.window<<' '<<q.depth
       <<' '<<q.hudPlacement<<' '<<q.backgroundPlacement<<' '<<q.parallax<<' '<<q.copies<<' '<<q.hideSky;
    return out.str();
}
inline bool DecodeOptions(const std::string& value,QuickSettings& result){
    std::istringstream in(value);
    in.imbue(std::locale::classic());
    QuickSettings q;
    std::string version;
    if(!(in>>version) || version!="v1" ||
       !(in>>q.mr>>q.hideBackdrop>>q.camera>>q.window>>q.depth
           >>q.hudPlacement>>q.backgroundPlacement>>q.parallax>>q.copies>>q.hideSky)
       || !(in>>std::ws).eof() || !ValidOptions(q))return false;
    result=q;
    return true;
}

// A single, versioned profile value keeps the three layers together. All
// coordinates are relative to the table. Never store a headset/room anchor.
inline bool Valid(const ResizeSizes& s) {
    const auto bounded=[](float v,float lo,float hi){
        return std::isfinite(v) && v>=lo && v<=hi;
    };
    const auto pose=[&](float x,float y,float z,float depth,float yaw,float pitch,float roll){
        return bounded(x,-PanelOffsetLimit,PanelOffsetLimit) &&
               bounded(y,-PanelOffsetLimit,PanelOffsetLimit) && bounded(z,-depth,depth) &&
               bounded(yaw,-180,180) && bounded(pitch,-180,180) && bounded(roll,-180,180);
    };
    const auto& b=s.backgroundControls;
    return bounded(s.world,.01f,32) && bounded(s.hud,PanelMinSize,12) &&
           bounded(s.background,PanelMinSize,200) && bounded(s.height,PanelMinSize,150) &&
           pose(s.worldX,s.worldY,s.worldDepth,80,s.yaw,s.pitch,s.roll) &&
           pose(s.hudX,s.hudY,s.hudDistance,PanelDepthLimit,s.hudYaw,s.hudPitch,s.hudRoll) &&
           pose(b.x,b.y,b.distance,PanelDepthLimit,b.yaw,b.pitch,b.roll);
}

inline std::string Encode(const ResizeSizes& s) {
    if(!Valid(s))return {};
    const auto& b=s.backgroundControls;
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out<<std::setprecision(std::numeric_limits<float>::max_digits10)
       <<"v1 "<<s.world<<' '<<s.worldX<<' '<<s.worldY<<' '<<s.worldDepth
       <<' '<<s.yaw<<' '<<s.pitch<<' '<<s.roll
       <<' '<<s.hud<<' '<<s.hudX<<' '<<s.hudY<<' '<<s.hudDistance
       <<' '<<s.hudYaw<<' '<<s.hudPitch<<' '<<s.hudRoll
       <<' '<<s.background<<' '<<s.height<<' '<<b.enabled
       <<' '<<b.x<<' '<<b.y<<' '<<b.distance<<' '<<b.yaw<<' '<<b.pitch<<' '<<b.roll;
    return out.str();
}

inline bool Decode(const std::string& value,ResizeSizes& result) {
    std::istringstream in(value);
    in.imbue(std::locale::classic());
    std::string version;
    ResizeSizes s;
    auto& b=s.backgroundControls;
    if(!(in>>version) || version!="v1" ||
       !(in>>s.world>>s.worldX>>s.worldY>>s.worldDepth>>s.yaw>>s.pitch>>s.roll
           >>s.hud>>s.hudX>>s.hudY>>s.hudDistance>>s.hudYaw>>s.hudPitch>>s.hudRoll
           >>s.background>>s.height>>b.enabled>>b.x>>b.y>>b.distance>>b.yaw>>b.pitch>>b.roll)
       || !(in>>std::ws).eof() || !Valid(s))return false;
    result=s;
    return true;
}
}
