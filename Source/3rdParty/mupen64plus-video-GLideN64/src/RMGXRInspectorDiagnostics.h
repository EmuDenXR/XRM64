#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <locale>
#include <sstream>
#include <string>
#include <utility>
#include "RMGXRInspectorRoutes.h"

namespace rmgxr::inspector {
// Diagnostics never own production classification. A saved override is inert
// until the user explicitly enables the inspector for the active session.
// Zero means no preview tint. Otherwise the value is packed RGB plus one.
inline thread_local std::uint32_t currentTint = 0;

inline bool Hide(bool enabled, bool savedSkip, bool selected, bool isolate,
                 bool hideSelected) {
    return enabled && (savedSkip || (isolate && !selected) || (hideSelected && selected));
}
inline void Number(std::ostream& out, double value) {
    if (std::isfinite(value)) out << value; else out << "null";
}
template<class T> inline void Array(std::ostream& out, const T* values, unsigned count) {
    out << '[';
    for (unsigned i=0;i<count;++i) { if(i)out<<',';Number(out,values[i]); }
    out << ']';
}
inline std::string RouteJson(const RouteOutcome& result){
    std::ostringstream out;out.imbue(std::locale::classic());
    out<<"{\"kind\":\"route-outcome\",\"frame\":"<<result.frame<<",\"draw\":"<<result.draw
       <<",\"callback_counts\":{";
    const char*names[]={"source","left_eye","right_eye","hud","other"};
    for(unsigned i=0;i<unsigned(Pass::Count);++i){if(i)out<<',';out<<'"'<<names[i]<<"\":"<<result.calls[i];}
    out<<"}";
    if(result.triangleEvidenceFamily)out<<",\"triangle_evidence_family\":\""<<result.triangleEvidenceFamily<<"\"";
    out<<",\"reasons\":[";bool first=true;
    for(unsigned i=0;i<unsigned(Reason::Count);++i)if(result.reasons&(1U<<i)){if(!first)out<<',';out<<'"'<<ReasonName(i)<<'"';first=false;}
    out<<"],\"backdrop_cover_state\":["<<unsigned(result.cover[0])<<','<<unsigned(result.cover[1])
       <<"],\"native_camera_uploads\":[";
    for(unsigned eye=0;eye<2;++eye){
        if(eye)out<<',';
        if(!result.camera){out<<"null";continue;}const auto&camera=(*result.camera)[eye];
        if(!camera.present){out<<"null";continue;}
        out<<"{\"evidence\":\"cpu-upload-intent\",\"enabled\":"<<(camera.enabled?"true":"false")
           <<",\"serial\":"<<camera.serial<<",\"color_address\":"<<camera.color<<",\"clip_from_source_clip\":";
        Array(out,camera.matrix.data(),16);out<<'}';
    }
    out<<"]";
    if(result.dk64Sky){const auto&a=*result.dk64Sky;
        out<<",\"dk64_sky_audit\":{\"raw_mux\":\""<<std::hex<<a.rawMux<<"\",\"program_key\":\""<<a.programKey
           <<"\",\"rom\":\""<<a.rom<<"\""<<std::dec<<",\"refs\":"<<a.refs<<",\"classification_mask\":"<<a.classification
           <<",\"transform_mask\":"<<a.transform<<",\"window_location\":"<<a.window<<",\"scissor_location\":"<<a.scissor
           <<",\"mode\":"<<a.mode<<",\"custom_background\":"<<(a.custom?"true":"false")<<",\"copies_per_side\":"<<a.copies
           <<",\"angular_scale\":";Array(out,a.angularScale.data(),2);out<<",\"angular_matrices\":[";
        for(unsigned eye=0;eye<2;++eye){if(eye)out<<',';Array(out,a.matrices[eye].data(),16);}out<<"]}";
    }
    out<<",\"gpu_pixel_visibility\":null,\"openxr_submission\":null}";
    return out.str();
}
// One requested frame only. Ordered JSONL, stable numbers, no timestamps,
// host paths, pointers, image pixels or ROM bytes in the capture contents.
class SourceFrameSearch {
    unsigned skipped=0;
public:
    void Reset(){skipped=0;}
    unsigned Skipped()const{return skipped;}
    bool Retry(bool sourcePresent){
        if(sourcePresent||skipped>=120)return false;
        ++skipped;return true;
    }
};
// Explicit bounded diagnostic batch. Unlike SourceFrameSearch, retain every
// consecutive display boundary, including empty/internal/partial updates.
class CaptureBurst {
    unsigned remaining=0;std::size_t used=0;
public:
    static constexpr std::size_t Budget=32U*1024U*1024U;
    void Reset(){remaining=0;used=0;}
    void Arm(unsigned frames){used=0;remaining=frames>64?64:frames;}
    bool Active()const{return remaining!=0;}
    unsigned Remaining()const{return remaining;}
    std::size_t Bytes()const{return used;}
    bool Accept(std::size_t bytes){
        if(!remaining)return false;
        if(bytes>Budget-used){remaining=0;return false;}
        used+=bytes;--remaining;return true;
    }
};
class ReadyCaptureGate {
    unsigned frames=0;bool done=false;
public:
    void Reset(){frames=0;done=false;}
    void Cancel(){done=true;}
    // Diagnostic mode 2: first establish normal world+HUD updates, then wait
    // for a world-only partial update. Capture its following boundaries instead
    // of spending the one-shot burst on a static, correctly rendered board.
    bool ObserveSplit(bool enabled,bool ready,bool world,bool hud){
        if(!enabled||done)return false;
        if(world&&ready&&hud&&frames<60)++frames;
        if(frames>=60&&world&&!hud){done=true;return true;}
        return false;
    }

    bool Observe(bool enabled,bool ready,bool sourceWorld){
        if(!enabled||done)return false;
        if(sourceWorld&&!ready)frames=0;
        if(sourceWorld&&ready&&++frames>=60){done=true;return true;}
        return false;
    }
};
class FrameTrace {
    std::string data;
    bool armed=false;
    std::uint32_t accepted=0, dropped=0;
    std::uint32_t sourceDraws=0;
    std::size_t byteLimit;
    std::uint32_t drawLimit;
public:
    // Detailed observations and outcomes can exceed 4 MiB in a single source frame.
    // Keep capture bounded and opt-in; ordinary rendering allocates no trace.
    explicit FrameTrace(std::size_t bytes=16U*1024U*1024U, std::uint32_t draws=8192U)
        : byteLimit(bytes), drawLimit(draws) {}
    bool Active() const { return armed; }
    bool HasSourceDraws()const{return sourceDraws!=0;}
    void Cancel() { armed=false;data.clear();accepted=dropped=sourceDraws=0; }
    void Begin(std::uint32_t frame) {
        Cancel();armed=true;
        data="{\"schema\":\"rmgxr-inspector-2\",\"frame\":"+std::to_string(frame)+
             ",\"capture\":\"metadata-only\",\"stage\":\"drawer-observation\"}\n";
    }
    void Add(const std::string& json,bool sourceDraw=false,bool priority=false) {
        if(!armed)return;
        // Reserve room for a footer so truncation is explicit, never silent.
        // Dense world geometry must not consume the space needed by later
        // raster HUD draws. Keep the same hard memory/disk bounds and order;
        // skipped geometry remains explicit in the footer.
        const auto reserve=std::min<std::size_t>(4U*1024U*1024U,byteLimit/4);
        const auto limit=priority?byteLimit:byteLimit-reserve;
        const auto records=priority?drawLimit:drawLimit-std::min(1024U,drawLimit/4);
        if(accepted>=records || data.size()+json.size()+256>limit) { ++dropped;return; }
        data+=json;data+='\n';++accepted;if(sourceDraw)++sourceDraws;
    }
    std::string Finish() {
        if(!armed)return {};
        armed=false;
        data+="{\"end\":true,\"recorded\":"+std::to_string(accepted)+
              ",\"dropped\":"+std::to_string(dropped)+",\"truncated\":"+
              (dropped?"true":"false")+"}\n";
        return std::move(data);
    }
};
}
