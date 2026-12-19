#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <initializer_list>

namespace rmgxr::camera_lock {
// SM64's geo_process_camera allocates the screen-roll matrix followed by
// the view matrix in its descending graphics pool. The master list uses
// that view for world geometry, sometimes only after hundreds of objects.
// Keep only the command context until a camera lock requests the view.
struct DisplayListCamera {
    std::uint32_t next = 0, roll = 0;

    void Projection(std::uint32_t command, std::uint32_t pc, std::uint32_t address,
                    const float* projection, const float* m) {
        *this = {};
        // F3D projection multiply, without push, on a perspective lens.
        if (command != 0x01010040u || !(projection[11] < 0) || projection[15] != 0) return;
        // XY roll only, including identity. Exclude zoom, translation and tilt.
        if (m[0] != m[5] || m[1] != -m[4] || m[10] != 1 || m[15] != 1 ||
            !(std::abs(m[0]*m[0]+m[1]*m[1]-1.f) < .001f)) return;
        for (unsigned i : {2u,3u,6u,7u,8u,9u,11u,12u,13u,14u})
            if (m[i] != 0) return;
        next = pc;
        roll = address;
    }

    // Consume once. Require an actual F3D model-view load and child list
    // call in this pass before reading the adjacent matrix. Never descend
    // into an object's list or follow a branch.
    std::uint32_t TakeView(const std::uint8_t* ram, std::uint32_t bytes) {
        const auto pc = next, address = roll;
        *this = {};
        if (!ram || !pc || (pc & 7) || (address & 7) || address <= 64 ||
            pc >= bytes || address > bytes || bytes-address < 64) return 0;
        const auto view = address-64;
        auto word = [ram](std::uint32_t at) {
            std::uint32_t value;
            std::memcpy(&value,ram+at,sizeof value);
            return value;
        };
        const auto available = (bytes-pc)/8;
        for (unsigned i=0; i+1<available && i<2048; ++i) {
            const auto at = pc+8*i;
            const auto command = word(at);
            if ((command>>24)==0xb8 || (command>>16)==0x0601 ||
                ((command>>24)==1 && (command&0x10000))) break;
            if (command==0x01020040u && word(at+4)==view && word(at+8)==0x06000000u)
                return view;
        }
        return 0;
    }
};
inline DisplayListCamera displayListCamera;
}
