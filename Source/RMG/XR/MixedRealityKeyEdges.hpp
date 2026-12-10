#pragma once

#include "DesktopEyeMirror.hpp"

namespace rmgxr::mixed_reality {

// Snap near-key mixtures to one side of the silhouette before streaming.
// Pixels without a key neighbour and plausible foreground remain untouched.
class KeyEdges {
    GLuint program=0,fbo=0,texture=0,vao=0,sampler=0;
    int width=0, height=0;
    GLenum format=0;
    GLint modeLocation=-1;
    bool failed=false;

    bool Prepare(QOpenGLExtraFunctions* gl,int w,int h,GLenum colorFormat)
    {
        if(!program){
            constexpr auto vertex=R"(#version 330 core
void main(){
    vec2 corner=vec2(gl_VertexID==1 ? 3.0 : -1.0,gl_VertexID==2 ? 3.0 : -1.0);
    gl_Position=vec4(corner,0,1);
})";
            constexpr auto fragment=R"(#version 330 core
uniform sampler2D eyeImage;
uniform int mode;
out vec4 color;
const vec3 key=vec3(1,0,1);
const ivec2 axes[4]=ivec2[4](ivec2(1,0),ivec2(-1,0),ivec2(0,1),ivec2(0,-1));
vec3 readPixel(ivec2 p){
    return texelFetch(eyeImage,clamp(p,ivec2(0),textureSize(eyeImage,0)-1),0).rgb;
}
bool isKey(vec3 c){return c.r>=.99 && c.g<=.01 && c.b>=.99;}
void main(){
    ivec2 p=ivec2(gl_FragCoord.xy);
    color=texelFetch(eyeImage,p,0);
    if(mode==2){
        // Give each 2x2 chroma sample a single owner at the source resolution.
        // Copy retained foreground verbatim and only trim mixed blocks.
        if(all(equal(color.rgb,key)))return;
        ivec2 block=ivec2(p.x & ~1,p.y & ~1);
        if(all(equal(readPixel(block),key)) ||
           all(equal(readPixel(block+ivec2(1,0)),key)) ||
           all(equal(readPixel(block+ivec2(0,1)),key)) ||
           all(equal(readPixel(block+ivec2(1,1)),key))){
            color=vec4(key,1);
        }
        return;
    }
    vec3 sampleColor=color.rgb;
    if(isKey(sampleColor)||min(sampleColor.r,sampleColor.b)-sampleColor.g<.025)return;
    float best=.0036;
    vec3 corrected=sampleColor;
    for(int i=0;i<4;++i){
        ivec2 step=axes[i];
        if(!isKey(readPixel(p+step)))continue;
        vec3 foreground=readPixel(p-step);
        vec3 direction=foreground-key;
        float lengthSquared=dot(direction,direction);
        if(lengthSquared<.05)continue;
        float coverage=dot(sampleColor-key,direction)/lengthSquared;
        if(coverage<=0.0||coverage>=.93)continue;
        vec3 residual=sampleColor-(key+direction*coverage);
        float score=dot(residual,residual);
        if(score<best){
            best=score;
            corrected=coverage<.55 ? key : foreground;
        }
    }
    color.rgb=corrected;
})";
            const auto compile=[gl](GLenum type,const char* source){
                const GLuint shader=gl->glCreateShader(type);
                if(!shader)return GLuint(0);
                gl->glShaderSource(shader,1,&source,nullptr);
                gl->glCompileShader(shader);
                GLint compiled=0;gl->glGetShaderiv(shader,GL_COMPILE_STATUS,&compiled);
                if(compiled)return shader;
                gl->glDeleteShader(shader);
                return GLuint(0);
            };
            const GLuint vs=compile(GL_VERTEX_SHADER,vertex),fs=compile(GL_FRAGMENT_SHADER,fragment);
            if(vs&&fs)program=gl->glCreateProgram();
            if(program){
                gl->glAttachShader(program,vs);gl->glAttachShader(program,fs);gl->glLinkProgram(program);
            }
            if(vs)gl->glDeleteShader(vs);
            if(fs)gl->glDeleteShader(fs);
            if(!program)return false;
            GLint linked=0;gl->glGetProgramiv(program,GL_LINK_STATUS,&linked);
            if(!linked)return false;
            gl->glUseProgram(program);
            gl->glUniform1i(gl->glGetUniformLocation(program,"eyeImage"),0);
            modeLocation=gl->glGetUniformLocation(program,"mode");
            gl->glGenFramebuffers(1,&fbo);
            gl->glGenTextures(1,&texture);
            gl->glGenVertexArrays(1,&vao);
            gl->glGenSamplers(1,&sampler);
            if(!sampler)return false;
            gl->glSamplerParameteri(sampler,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
            gl->glSamplerParameteri(sampler,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        }
        if(!fbo||!texture||!vao||!sampler)return false;
        if(w!=width||h!=height||colorFormat!=format){
            gl->glBindTexture(GL_TEXTURE_2D,texture);
            gl->glTexImage2D(GL_TEXTURE_2D,0,colorFormat,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
            gl->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
            gl->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
            gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo);
            gl->glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);
            if(gl->glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)return false;
            width=w;height=h;format=colorFormat;
        }
        return true;
    }
public:
    enum class Mode : GLint { Silhouette=0, ChromaBlocks=2 };

    bool Apply(QOpenGLExtraFunctions* gl,GLuint eye,GLuint image,int w,int h,GLenum colorFormat,
               Mode mode=Mode::Silhouette)
    {
        if(failed||!eye||!image||w<=0||h<=0||
           (colorFormat!=GL_RGBA8&&colorFormat!=GL_SRGB8_ALPHA8))return false;
        mirror::DesktopEyes::State saved(gl);
        if(!Prepare(gl,w,h,colorFormat)){
            failed=true;
            return false;
        }
        const bool stencil=gl->glIsEnabled(GL_STENCIL_TEST);
        const bool dither=gl->glIsEnabled(GL_DITHER);
        gl->glDisable(GL_STENCIL_TEST);
        gl->glDisable(GL_DITHER);
        gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo);
        gl->glViewport(0,0,w,h);
        if(colorFormat==GL_SRGB8_ALPHA8)gl->glEnable(GL_FRAMEBUFFER_SRGB);
        gl->glUseProgram(program);
        gl->glUniform1i(modeLocation,static_cast<GLint>(mode));
        gl->glBindVertexArray(vao);
        gl->glBindTexture(GL_TEXTURE_2D,image);
        gl->glBindSampler(0,sampler);
        gl->glDrawArrays(GL_TRIANGLES,0,3);
        // The scratch texture already stores the chosen swapchain encoding.
        gl->glDisable(GL_FRAMEBUFFER_SRGB);
        gl->glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo);
        gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,eye);
        gl->glBlitFramebuffer(0,0,w,h,0,0,w,h,GL_COLOR_BUFFER_BIT,GL_NEAREST);
        if(stencil)gl->glEnable(GL_STENCIL_TEST);
        if(dither)gl->glEnable(GL_DITHER);
        return true;
    }

    void Destroy(QOpenGLExtraFunctions* gl)
    {
        if(gl){
            if(program)gl->glDeleteProgram(program);
            if(fbo)gl->glDeleteFramebuffers(1,&fbo);
            if(texture)gl->glDeleteTextures(1,&texture);
            if(vao)gl->glDeleteVertexArrays(1,&vao);
            if(sampler)gl->glDeleteSamplers(1,&sampler);
        }
        program=fbo=texture=vao=sampler=0;width=height=0;format=0;failed=false;
    }
};
}
