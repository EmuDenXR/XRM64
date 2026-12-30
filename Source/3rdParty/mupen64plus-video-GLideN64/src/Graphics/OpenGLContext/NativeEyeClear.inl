#include "RMGXREyeClearSignal.h"
#include "RMGXRStereoWindow.h"
inline bool ClearTargetsIfNeeded()
{
    if (!gClearPending)
        return true;
    if (!gTargetsReady || (!gExternalTargets && !AcquireWritableRenderBank()))
        return false;

    GLint previousDrawFramebuffer = 0;
    GLfloat previousClearColor[4] = {0, 0, 0, 0};
    GLfloat previousClearDepth = 1.0f;
    GLint previousClearStencil = 0;
    GLboolean previousColorMask[4] = {GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE};
    GLboolean previousDepthMask = GL_TRUE;
    GLint previousStencilMask = 0xFFFFFFFF;

    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previousDrawFramebuffer);
    glGetFloatv(GL_COLOR_CLEAR_VALUE, previousClearColor);
    glGetFloatv(GL_DEPTH_CLEAR_VALUE, &previousClearDepth);
    glGetIntegerv(GL_STENCIL_CLEAR_VALUE, &previousClearStencil);
    glGetBooleanv(GL_COLOR_WRITEMASK, previousColorMask);
    glGetBooleanv(GL_DEPTH_WRITEMASK, &previousDepthMask);
    glGetIntegerv(GL_STENCIL_WRITEMASK, &previousStencilMask);
    const GLboolean scissorEnabled = glIsEnabled(GL_SCISSOR_TEST);

    const bool indexedMask=::rmgxr::source_epoch::Enabled()&&IS_GL_FUNCTION_VALID(ColorMaski);
    // glClear does not use the viewport. Keep the scissor box intact.
    if (scissorEnabled) glDisable(GL_SCISSOR_TEST);
    if(indexedMask)ptrColorMaski(0,GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);else glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);
    glStencilMask(0xFFFFFFFFU);
    const auto baseColor=gMixedRealityMode?::rmgxr::mixed_reality::ClearColor(gMixedRealityMode,gMixedRealityKeyRgb): (::rmgxr::stereo_window::Enabled()?std::array<float,4>{0,0,0,0}: ::rmgxr::frame_base::current.Color(gDP.colorImage.address));
    // The selected color is an encoded RGB triplet, even in an sRGB eye.
    const bool restoreSrgb=gMixedRealityMode&&gExternalTargets&&glIsEnabled(GL_FRAMEBUFFER_SRGB);
    if(restoreSrgb)glDisable(GL_FRAMEBUFFER_SRGB);
    glClearColor(baseColor[0],baseColor[1],baseColor[2],baseColor[3]);
    glClearDepth(1.0);
    glClearStencil(0);

    // Both stereo layers have the same clear values and write masks.
    if (const auto pair=LayeredClearTarget()) {
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,pair);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    } else for (std::uint32_t eye = 0; eye < 2; ++eye) {
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, gEyeFramebuffers[gRenderBank][eye]);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    }
    if(restoreSrgb)glEnable(GL_FRAMEBUFFER_SRGB);

    glClearColor(previousClearColor[0], previousClearColor[1],
                 previousClearColor[2], previousClearColor[3]);
    glClearDepth(previousClearDepth);
    glClearStencil(previousClearStencil);
    if(indexedMask)ptrColorMaski(0,previousColorMask[0],previousColorMask[1],previousColorMask[2],previousColorMask[3]);
    else glColorMask(previousColorMask[0],previousColorMask[1],previousColorMask[2],previousColorMask[3]);
    glDepthMask(previousDepthMask);
    glStencilMask(static_cast<GLuint>(previousStencilMask));
    if (scissorEnabled) glEnable(GL_SCISSOR_TEST);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<GLuint>(previousDrawFramebuffer));

    if(::rmgxr::frame_base::current.Matches(gDP.colorImage.address)){
        static unsigned logs=0;if(logs++<6)LOG(LOG_MINIMAL,"0.77A FRAME-BASE target=%x rgba=%.3f,%.3f,%.3f,%.3f; ordinary target initialization",gDP.colorImage.address,baseColor[0],baseColor[1],baseColor[2],baseColor[3]);
        ::rmgxr::frame_base::current.Reset();
    }
    ::rmgxr::eye_clear::Notify();
    gClearPending = false;
    gFrameHasDraws = false;
    gSeenStereoGeometryThisFrame = false;
    return true;
}

