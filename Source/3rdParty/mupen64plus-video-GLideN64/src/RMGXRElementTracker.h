#pragma once

#include "Graphics/Context.h"
#include "RMGXRHunterAPI.h"

namespace rmgxr {

class ElementTracker
{
public:
    static ElementTracker& get();

    void beginSession();
    void endSession();
    void endFrame();

    // Records the draw and returns the action the caller should take.
    RMGXRHunterDrawRoute recordTriangles(const graphics::Context::DrawTriangleParameters& params);
    RMGXRHunterDrawRoute recordRects(const graphics::Context::DrawRectParameters& params);
    RMGXRHunterDrawRoute recordLine(float width, const SPVertex* vertices);

    // 0.7A.7 safe mirror fallback: call only AFTER the original GLideN64 rectangle
    // draw completed. When true is returned, issue the same rectangle draw a
    // second time, then call endMirroredDraw(). The original draw is never
    // redirected or suppressed by this path.
    bool beginMirroredDraw(RMGXRHunterDrawRoute route);
    void endMirroredDraw();

    int getHunterState(RMGXRHunterState* state) const;
    int getHunterCandidate(std::uint32_t index, RMGXRHunterCandidate* candidate) const;
    int getOverlayFrame(RMGXRHunterOverlayFrame* frame) const;
    int previewHunterProfile(const char* gameName,const char* csv,std::uint32_t bytes,std::uint32_t dirty);
    int sendHunterCommand(std::uint32_t command, std::uint64_t value);

private:
    ElementTracker();
    ~ElementTracker();
    ElementTracker(const ElementTracker&) = delete;
    ElementTracker& operator=(const ElementTracker&) = delete;

    struct Impl;
    Impl* m_impl;
};

} // namespace rmgxr
