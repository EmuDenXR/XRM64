#pragma once
#include <QOpenGLExtraFunctions>
#include <array>

namespace rmgxr::startup_card {

// The title artwork remains in the source quad. Extend only the sampled
// background colour to the projection views, including in keyed MR.
inline void BlitCorner(QOpenGLExtraFunctions& gl, GLuint source, int sourceWidth,
                       int sourceHeight, const std::array<GLuint,2>& eyes,
                       int eyeWidth, int eyeHeight) {
    GLint read=0,write=0;
    gl.glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);
    gl.glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&write);
    const bool scissor=gl.glIsEnabled(GL_SCISSOR_TEST);
    const bool srgb=gl.glIsEnabled(GL_FRAMEBUFFER_SRGB);
    if(scissor)gl.glDisable(GL_SCISSOR_TEST);
    if(srgb)gl.glDisable(GL_FRAMEBUFFER_SRGB);
    gl.glBindFramebuffer(GL_READ_FRAMEBUFFER,source);
    // The lower edge can contain curtain geometry during the logo sequence.
    const int x=sourceWidth/8,y=sourceHeight-1-sourceHeight/8;
    for(GLuint eye:eyes){
        gl.glBindFramebuffer(GL_DRAW_FRAMEBUFFER,eye);
        gl.glBlitFramebuffer(x,y,x+1,y+1,0,0,eyeWidth,eyeHeight,GL_COLOR_BUFFER_BIT,GL_NEAREST);
    }
    gl.glBindFramebuffer(GL_READ_FRAMEBUFFER,read);
    gl.glBindFramebuffer(GL_DRAW_FRAMEBUFFER,write);
    if(srgb)gl.glEnable(GL_FRAMEBUFFER_SRGB);
    if(scissor)gl.glEnable(GL_SCISSOR_TEST);
}
}
