#pragma once
#include <cstring>
#include <cstdlib>
#include <cstdint>
#include "RMGXRFrameEnvironment.h"

namespace rmgxr::stereo_draw {
using PolicyKey=frame_environment::Key;
inline bool LayeredPolicy(const char* flag, const char* direct, const char* native) {
    if (flag) return !std::strcmp(flag,"1");
    return direct && direct[0]=='1' && native && native[0]=='1';
}
inline bool TooieUS(const unsigned char* header) {
    if (!header) return false;
    std::uint32_t crc[2];
    std::memcpy(crc,header+16,sizeof(crc));
    return crc[0]==0xc2e9aa9aU && crc[1]==0x475d70aaU;
}
inline bool NativeLaunch() {
#ifdef OS_WINDOWS
    return LayeredPolicy(nullptr,frame_environment::Get(PolicyKey::DIRECT_EYES),
                         frame_environment::Get(PolicyKey::NATIVE_CAMERA));
#else
    return false;
#endif
}
// Compile the same vertex variant in the warm-up and the live combiner.
// A legacy Tooie override affects that ROM only. Runtime eligibility is
// checked independently before any target is borrowed.
inline bool LayeredRequested(const unsigned char* header) {
    if (!header) return false;
    const char* flag=frame_environment::Get(PolicyKey::SINGLE_PASS);
    if (!flag && TooieUS(header)) flag=frame_environment::Get(PolicyKey::TOOIE_LAYERED);
    return flag ? !std::strcmp(flag,"1") : NativeLaunch();
}
inline bool Allowed(PolicyKey variable) {
    const char* flag=frame_environment::Get(variable);
    return !flag || std::strcmp(flag,"0");
}
// Count eligible meshes in both modes. A single burst in a logo must not
// permanently enable two full-resolution blits. Budget the crossover per
// eye size and keep short cuts from oscillating between targets.
struct Demand {
    static constexpr unsigned threshold=24;
    static constexpr unsigned sparseLimit=12;
    unsigned meshes=0, sparse=0, busy=0;
    bool ready=false;
    // Some busy scenes mix eligible indexed meshes with ordinary pairs.
    // Keep the original entry cost when the surrounding work is substantial.
    bool mixedScene=false;
    void Mesh() { if (meshes<256) ++meshes; }
    bool Next(bool immediate,unsigned width=0,unsigned height=0) {
        const auto pixels=std::uint64_t(width)*height;
        const unsigned enter=mixedScene ? threshold :
                             pixels>=6000000 ? 96 : pixels>=2000000 ? 48 : threshold;
        mixedScene=false;
        if (ready) {
            sparse=meshes<enter/3 ? sparse+1 : 0;
            if (sparse>=sparseLimit) { ready=false; busy=sparse=0; }
        } else {
            busy=meshes>=enter ? busy+1 : 0;
            if (busy>=2 || meshes>=2*enter) { ready=true; busy=sparse=0; }
        }
        meshes=0;
        return ready || immediate;
    }
};

// Physical GL state while GLideN64 owns the layered eye targets. A read
// starts with the driver value, then follows the non-threaded GL wrappers.
// The deferred desktop binding remains logical and never enters this cache.
struct Bindings {
    bool tracking = false;
    int draw = -1, read = -1, program = -1, scissor = -1, front = -1;
    int viewport[4]{};
    bool hasViewport = false;

    void Begin() { *this = {}; tracking = true; }
    void End() { tracking = false; }
    void Viewport(int x, int y, int w, int h) {
        // Leave possibly clamped/invalid rectangles to the driver.
        hasViewport = w >= 0 && h >= 0 && w <= 16384 && h <= 16384;
        viewport[0]=x; viewport[1]=y; viewport[2]=w; viewport[3]=h;
    }
    template<class Query> int Read(int& field, Query query) {
        if (!tracking) return query();
        if (field < 0) field = query();
        return field;
    }
    template<class Query> void View(int* out, Query query) {
        if (!tracking) { query(out); return; }
        if (!hasViewport) { query(viewport); hasViewport = true; }
        std::memcpy(out,viewport,sizeof viewport);
    }
};
// Direct-eye targets are borrowed only within one display list. Desktop
// clipping can submit several eye-only batches before its next source draw.
// Delay just the draw-FBO restore: another eye can supersede it, but a source
// draw, query, attachment operation or end of task always materializes it.
struct State {
    Bindings gl;
    using Bind = void (*)(unsigned);
    Bind pending = nullptr;
    unsigned source = 0, lastEye = 0;
    bool matrices = false, active = false, targets = false, checkEyesFirst = false;
    bool cacheBindings = false;
    bool hudTarget = false;
    void (*resolve)() = nullptr;
    void Flush() {
        if (auto bind = pending) {
            pending = nullptr;
            bind(source);
        }
    }
    // An RSP task can finish before the next VI swaps the desktop window.
    // Finish any outstanding pair before a host can observe this task.
    void Boundary() {
        gl.End();
        Flush();
        if (auto copy = resolve) {
            resolve = nullptr;
            copy();
        }
        targets = hudTarget = false;
    }
    void Defer(unsigned desktop, unsigned eye, Bind bind) {
        source = desktop;
        lastEye = eye;
        pending = bind;
    }
    bool Reuse(unsigned eye) const { return pending && lastEye == eye; }
    bool Select(unsigned eye) {
        const bool same = Reuse(eye);
        pending = nullptr;
        return same;
    }
};
inline thread_local State state;
inline bool Enabled(const char* name) {
    const bool banjo=name && (!std::strcmp(name,"Banjo-Kazooie") || !std::strcmp(name,"BANJO TOOIE"));
    return (banjo || NativeLaunch()) && Allowed(PolicyKey::DRAW_REUSE) &&
           (!banjo || Allowed(PolicyKey::BANJO_DRAW_REUSE));
}
struct Task {
    bool parent, parentCheck, parentMatrices, parentCache;
    explicit Task(const char* name, const unsigned char* header=nullptr, bool threaded=false):
        parent(state.active), parentCheck(state.checkEyesFirst), parentMatrices(state.matrices),
        parentCache(state.cacheBindings) {
        state.Boundary();
        state.active = !threaded && Enabled(name);
        state.matrices = !threaded && (state.active || NativeLaunch()) && Allowed(PolicyKey::MATRIX_REUSE);
        state.checkEyesFirst = state.active && LayeredRequested(header);
        state.cacheBindings = state.active && Allowed(PolicyKey::STATE_CACHE) &&
                              (!TooieUS(header) || Allowed(PolicyKey::TOOIE_STATE_CACHE));
    }
    ~Task() {
        state.Boundary();
        state.active = parent;
        state.checkEyesFirst = parentCheck;
        state.matrices = parentMatrices;
        state.cacheBindings = parentCache;
    }
    Task(const Task&) = delete;
    Task& operator=(const Task&) = delete;
};
}
