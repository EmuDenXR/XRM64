#pragma once

#include "RMGXRPaperTabletopHide.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>

namespace paper {

// Diagnostic only, for a validated US rev 0 image. See pmret/papermario
// include/{macros.h,common_structs.h,enums.h}, src/{npc.c,cam_main.c}.
// A RAM candidate is not evidence of a rendered sprite. Use the start/end
// interval and world coordinates to correlate with the renderer's draw log.
struct ActorScan {
    using Memory = rmgxr::paper_dialogue::Memory;
    using Position = rmgxr::paper_dialogue::Position;
    using Camera = rmgxr::paper_tabletop::RoomCamera;
    static constexpr auto npcList = rmgxr::paper_tabletop::MailCarrier::WorldNpcList;
    static constexpr unsigned skipSprite = 0x81000006u; // suspended, no sprite, inactive, invisible
    static constexpr unsigned hasShadow = 0x10u, grounded = 0x1000u;

    struct Actor {
        bool live = false, sprite = false, projected = false;
        int area = -1, map = -1, entry = -1, id = 0;
        unsigned slot = 0, address = 0, flags = 0;
        unsigned samples = 0, still = 0, vi = 0;
        Position pos{}, anchor{};
        float dy = 0, ndcY = 0, topY = 0;
        const char* reason = "";
    };
    std::array<Actor,64> slots{};
    struct Span {
        Actor last;
        unsigned start, samples, spriteSamples;
    };
    std::vector<Span> spans;
    std::array<std::size_t,64> current{};

    void reset() { slots = {}; spans.clear(); }

    // Project the feet and approximate top of the collision cylinder into
    // Paper Mario's own view. Do not use the locked view, or horizontal FOV.
    static bool project(const rmgxr::camera::Matrix& m, Position p, float& ndc)
    {
        const float w = m[3]*p[0] + m[7]*p[1] + m[11]*p[2] + m[15];
        if (!std::isfinite(w) || w <= .01f) return false;
        ndc = (m[1]*p[0] + m[5]*p[1] + m[9]*p[2] + m[13])/w;
        return std::isfinite(ndc);
    }

    static const char* classify(const Actor& a, bool playerValid)
    {
        if (a.pos == Position{0,-1000,0}) return "disposed";
        if (Camera::MarioHouseIntro(a.area,a.map,a.entry) && a.id == 0) {
            if (a.pos == Position{720,220,-150}) return "mail-wait";
            if (a.pos == Position{360,260,60}) return "mail-exit";
        }
        // Slightly wider net than the production hide rule (200 units, 1.5
        // clip heights). Exclude grounded residents, motion and hidden NPCs.
        // Flying alone is not a failure. A stationary flying NPC can be a
        // scripted exit, a platform enemy or a legitimate cutscene subject.
        if (!a.sprite || !a.projected || !playerValid || (a.flags & grounded) || a.still < 6)
            return "";
        if (a.dy >= 175 && a.ndcY > 1.05f && a.topY > 1.05f) return "above";
        if (a.dy <= -175 && a.ndcY < -1.05f && a.topY < -1.05f) return "below";
        return "";
    }

    void sample(const Memory& ram, unsigned vi)
    {
        using namespace rmgxr::paper_dialogue;
        if (!ram.Contains(PlayerStatus,0x34) || ram.Half(CurrentGameMode) != Camera::World) {
            slots = {};
            return;
        }
        const int area = ram.Half(Camera::GameStatus+0x86);
        const int map = ram.Half(Camera::GameStatus+0x8c);
        const int entry = ram.Half(Camera::GameStatus+0x8e);
        const Position player{ram.Float(PlayerStatus+0x28),ram.Float(PlayerStatus+0x2c),ram.Float(PlayerStatus+0x30)};
        const bool playerValid = std::isfinite(player[1]) && player != Position{0,-1000,0};
        rmgxr::camera::Matrix m{};
        for (unsigned j=0; j<m.size(); ++j) m[j] = ram.Float(Camera::WorldCamera+0xd4+j*4);
        for (unsigned i=0; i<slots.size(); ++i) {
            auto& prev = slots[i];
            const auto ptr = ram.Word(npcList+i*4);
            if ((ptr&3u) || !ram.Contains(ptr,0x340) || !ram.Word(ptr)) { prev = {}; continue; }
            Actor a;
            a.slot=i; a.address=ptr; a.area=area; a.map=map; a.entry=entry;
            a.id=static_cast<std::int8_t>(ram.Byte(ptr+0xa4));
            a.flags=ram.Word(ptr);
            a.pos={ram.Float(ptr+0x38),ram.Float(ptr+0x3c),ram.Float(ptr+0x40)};
            a.live = std::all_of(a.pos.begin(),a.pos.end(),[](float x){return std::isfinite(x) && std::abs(x)<100000.f;});
            if (!a.live) { prev = {}; continue; }
            const bool same = prev.live && prev.address==ptr && a.id==prev.id &&
                              prev.area==area && prev.map==map && prev.entry==entry && vi>=prev.vi;
            if (same && vi==prev.vi) continue;
            a.vi=vi;
            a.samples=same ? prev.samples+1 : 1;
            bool still=same;
            for (unsigned k=0; k<3; ++k)
                if (std::abs(a.pos[k]-prev.anchor[k]) > .25f) still=false;
            a.anchor=still ? prev.anchor : a.pos;
            a.still=still ? prev.still+1 : 1;
            a.sprite=!(a.flags & skipSprite) && ram.Word(ptr+0x28) &&
                     ram.Word(ptr+0x24)<0x80000000u && ram.Byte(ptr+0xac)*ram.Byte(ptr+0xad)>=255;
            a.dy=playerValid ? a.pos[1]-player[1] : 0;
            auto top = a.pos;
            const int height = ram.Half(ptr+0xa8);
            top[1] += height > 0 ? height : 32;
            a.projected=project(m,a.pos,a.ndcY) && project(m,top,a.topY);
            a.reason=classify(a,playerValid);
            // Preserve a carrier's two endpoints and delivery separately, as
            // well as actors that disappear or reuse their slot mid-scene.
            if (!same || a.sprite!=prev.sprite || std::strcmp(a.reason,prev.reason)) {
                current[i]=spans.size();
                spans.push_back({a,vi,0,0});
            }
            auto& span=spans[current[i]];
            ++span.samples;
            span.spriteSamples+=a.sprite;
            span.last=prev=a;
        }
    }

    void writeCsv(std::FILE* out) const
    {
        std::fputs("area,map,entry,slot,id,start,end,samples,sprite_samples,reason,vi,x,y,z,dy,flags,still,ndc_y,top_ndc_y,shadow_flag\n",out);
        for (const auto& s : spans) {
            const auto& a=s.last;
            std::fprintf(out,"%d,%d,%d,%u,%d,%u,%u,%u,%u,%s,%u,%.3f,%.3f,%.3f,%.3f,0x%08x,%u,",
                         a.area,a.map,a.entry,a.slot,a.id,s.start,a.vi,s.samples,s.spriteSamples,a.reason,
                         a.vi,a.pos[0],a.pos[1],a.pos[2],a.dy,a.flags,a.still);
            if (a.projected) std::fprintf(out,"%.4f,%.4f",a.ndcY,a.topY);
            else std::fputc(',',out);
            std::fprintf(out,",%d\n",int(bool(a.flags&hasShadow)));
        }
    }
};

} // namespace paper
