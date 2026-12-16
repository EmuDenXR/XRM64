#pragma once

#include "RMGXRDirectEyeAPI.h"
#include "../../../Source/RMG/XR/NativeCameraProjection.hpp"
#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

namespace sm64 {
// A single hidden GL context owns all three targets until this test exits.
// The harness advances the serial once per VI, never once per draw.
inline unsigned eyeSerial = 1;
inline bool eyeError = false;
inline unsigned lockMode = 2;
inline RMGXRDirectEyeFrame targets;

inline bool createTargets(RMGXRDirectEyeFrame& frame) {
#define LOAD_GL(type, name) \
    const auto name = reinterpret_cast<type>(SDL_GL_GetProcAddress(#name)); \
    if (!name) return false
    LOAD_GL(PFNGLGENFRAMEBUFFERSPROC, glGenFramebuffers);
    LOAD_GL(PFNGLBINDFRAMEBUFFERPROC, glBindFramebuffer);
    LOAD_GL(PFNGLCHECKFRAMEBUFFERSTATUSPROC, glCheckFramebufferStatus);
    LOAD_GL(PFNGLFRAMEBUFFERTEXTURE2DPROC, glFramebufferTexture2D);
    LOAD_GL(PFNGLBINDBUFFERPROC, glBindBuffer);
#undef LOAD_GL
    constexpr int width = 320, height = 240;
    GLint draw, texture, unpack;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &texture);
    glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &unpack);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
    GLuint fb[3]{}, color[3]{}, depth[3]{};
    glGenFramebuffers(3, fb);
    glGenTextures(3, color);
    glGenTextures(3, depth);
    bool complete = true;
    for (unsigned i = 0; i < 3; ++i) {
        if (!fb[i] || !color[i] || !depth[i]) { complete = false; break; }
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fb[i]);
        for (auto t : {color[i], depth[i]}) {
            glBindTexture(GL_TEXTURE_2D, t);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            const bool z = t == depth[i];
            glTexImage2D(GL_TEXTURE_2D, 0, z ? GL_DEPTH24_STENCIL8 : GL_RGBA8, width, height,
                         0, z ? GL_DEPTH_STENCIL : GL_RGBA, z ? GL_UNSIGNED_INT_24_8 : GL_UNSIGNED_BYTE, nullptr);
            glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, z ? GL_DEPTH_STENCIL_ATTACHMENT : GL_COLOR_ATTACHMENT0,
                                   GL_TEXTURE_2D, t, 0);
        }
        if (glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) complete = false;
    }
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, draw);
    glBindTexture(GL_TEXTURE_2D, texture);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, unpack);
    if (!complete) return false;

    // Fixed virtual head, 64 mm IPD. Use the production world and plane projection.
    std::array<XrView, 2> views{};
    for (unsigned i = 0; i < 2; ++i) {
        views[i].pose.orientation.w = 1;
        views[i].pose.position.x = i ? .032f : -.032f;
        views[i].fov = {-.85f, .85f, .72f, -.72f};
    }
    XrPosef origin{};
    origin.orientation.w = 1;
    std::array<rmgxr::projection::Matrix, 2> world{}, plane{};
    if (!rmgxr::projection::BuildNative(views, origin, 100.f, world) ||
        !rmgxr::projection::BuildAnchoredPlane(views, origin, 2.f, 2.5f, plane)) return false;
    for (unsigned i = 0; i < 2; ++i) {
        frame.framebuffer[i] = fb[i];
        std::copy(world[i].begin(), world[i].end(), frame.clipFromGameView[i]);
        std::copy(plane[i].begin(), plane[i].end(), frame.clipFromPlane[i]);
    }
    frame.hudFramebuffer = fb[2];
    frame.width = frame.hudWidth = width;
    frame.height = frame.hudHeight = height;
    return true;
}

inline bool clearHud(GLuint fbo) {
    static const auto bind = reinterpret_cast<PFNGLBINDFRAMEBUFFERPROC>(SDL_GL_GetProcAddress("glBindFramebuffer"));
    static const auto clear = reinterpret_cast<PFNGLCLEARBUFFERFVPROC>(SDL_GL_GetProcAddress("glClearBufferfv"));
    if (!bind || !clear) return false;
    GLint draw;
    GLboolean mask[4], depthMask;
    const auto scissor = glIsEnabled(GL_SCISSOR_TEST);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw);
    glGetBooleanv(GL_COLOR_WRITEMASK, mask);
    glGetBooleanv(GL_DEPTH_WRITEMASK, &depthMask);
    bind(GL_DRAW_FRAMEBUFFER, fbo);
    glDisable(GL_SCISSOR_TEST);
    glColorMask(1, 1, 1, 1);
    glDepthMask(1);
    const GLfloat transparent[4]{}, farDepth = 1.f;
    clear(GL_COLOR, 0, transparent);
    clear(GL_DEPTH, 0, &farDepth);
    glDepthMask(depthMask);
    glColorMask(mask[0], mask[1], mask[2], mask[3]);
    if (scissor) glEnable(GL_SCISSOR_TEST);
    bind(GL_DRAW_FRAMEBUFFER, draw);
    return true;
}

// Compare actual stereo color buffers between paired runs. No screenshots
// leave the process. Ignore alpha so compositor-only changes don't count.
inline bool fingerprint(unsigned eye, std::uint64_t& hash, unsigned& edges) {
    if (!targets.width || !SDL_GL_GetCurrentContext()) return false;
    static auto bind = reinterpret_cast<PFNGLBINDFRAMEBUFFERPROC>(SDL_GL_GetProcAddress("glBindFramebuffer"));
    static auto buffer = reinterpret_cast<PFNGLBINDBUFFERPROC>(SDL_GL_GetProcAddress("glBindBuffer"));
    if (!bind || !buffer) return false;
    GLint prior, pack, length, rows, skip;
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &prior);
    glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &pack);
    glGetIntegerv(GL_PACK_ROW_LENGTH, &length);
    glGetIntegerv(GL_PACK_SKIP_ROWS, &rows);
    glGetIntegerv(GL_PACK_SKIP_PIXELS, &skip);
    buffer(GL_PIXEL_PACK_BUFFER, 0);
    glPixelStorei(GL_PACK_ROW_LENGTH, 0);
    glPixelStorei(GL_PACK_SKIP_ROWS, 0);
    glPixelStorei(GL_PACK_SKIP_PIXELS, 0);
    bind(GL_READ_FRAMEBUFFER, targets.framebuffer[eye]);
    static std::array<std::uint32_t,320*240> pixels;
    pixels.fill(0);
    glReadPixels(0, 0, targets.width, targets.height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    bind(GL_READ_FRAMEBUFFER, prior);
    glPixelStorei(GL_PACK_ROW_LENGTH, length);
    glPixelStorei(GL_PACK_SKIP_ROWS, rows);
    glPixelStorei(GL_PACK_SKIP_PIXELS, skip);
    buffer(GL_PIXEL_PACK_BUFFER, pack);
    hash = 14695981039346656037ULL;
    edges = 0;
    unsigned last = 0;
    for (auto rgba : pixels) {
        const auto rgb = rgba & 0xffffffu;
        hash = (hash ^ rgb) * 1099511628211ULL;
        if (rgb != last) ++edges;
        last = rgb;
    }
    return true;
}

inline int beginEye(void*, RMGXRDirectEyeFrame* frame) {
    static unsigned hudSerial = 0;
    if (!frame || frame->version != RMGXR_DIRECT_EYE_ABI || frame->size != sizeof(*frame)) eyeError = true;
    if (eyeError) return 0;
    if (!frame->requestStateOnly) {
        if (!targets.width && !createTargets(targets)) { eyeError = true; return 0; }
        const auto hud = frame->requestHud;
        *frame = targets;
        frame->requestHud = hud;
        if (!hud) frame->hudFramebuffer = 0;
        else if (hudSerial != eyeSerial) {
            if (!clearHud(frame->hudFramebuffer)) { eyeError = true; return 0; }
            hudSerial = eyeSerial;
        }
    }
    frame->serial = eyeSerial;
    frame->nativeCamera = 1;
    frame->mixedRealityMode = 1;
    frame->gameCameraLock = lockMode;
    return 1;
}
}
