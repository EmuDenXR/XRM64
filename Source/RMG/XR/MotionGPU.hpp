#pragma once
#include "MotionShaders.hpp"
#include "MotionProjection.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <type_traits>

// Only used on the async worker's private GL context. No Qt thread-local
// dispatch, CPU readback, changes to the guest renderer or writes to released
// swapchain images. Use two complete stereo pairs for motion estimation.
namespace rmgxr::async_xr {
class MotionGPU {
    GLuint source[2][2]{},output[2]{},flow=0;
    GLuint match=0,depth=0,warp=0;
    int width=0,height=0,index=0;
    bool resolved=false,srgb=false,dirty=false;
    GLenum (APIENTRY *error)()=nullptr;
    void (APIENTRY *gen)(GLsizei,GLuint*)=nullptr;
    void (APIENTRY *remove)(GLsizei,const GLuint*)=nullptr;
    void (APIENTRY *active)(GLenum)=nullptr;
    void (APIENTRY *bind)(GLenum,GLuint)=nullptr;
    void (APIENTRY *param)(GLenum,GLenum,GLint)=nullptr;
    void (APIENTRY *storage)(GLenum,GLsizei,GLenum,GLsizei,GLsizei)=nullptr;
    void (APIENTRY *image)(GLuint,GLuint,GLint,GLboolean,GLint,GLenum,GLenum)=nullptr;
    void (APIENTRY *dispatch)(GLuint,GLuint,GLuint)=nullptr;
    void (APIENTRY *barrier)(GLbitfield)=nullptr;
    GLuint (APIENTRY *shader)(GLenum)=nullptr;
    void (APIENTRY *shaderSource)(GLuint,GLsizei,const char*const*,const GLint*)=nullptr;
    void (APIENTRY *compile)(GLuint)=nullptr;
    void (APIENTRY *delShader)(GLuint)=nullptr;
    GLuint (APIENTRY *program)()=nullptr;
    void (APIENTRY *attach)(GLuint,GLuint)=nullptr;
    void (APIENTRY *link)(GLuint)=nullptr;
    void (APIENTRY *status)(GLuint,GLenum,GLint*)=nullptr;
    void (APIENTRY *delProgram)(GLuint)=nullptr;
    void (APIENTRY *use)(GLuint)=nullptr;
    void (APIENTRY *setInt)(GLint,GLint)=nullptr;
    void (APIENTRY *setFloat)(GLint,GLfloat)=nullptr;
    void (APIENTRY *setVector)(GLint,GLsizei,const GLfloat*)=nullptr;
    void (APIENTRY *setMatrix)(GLint,GLsizei,GLboolean,const GLfloat*)=nullptr;
    GLuint Compile(const char* code) {
        auto s=shader(GL_COMPUTE_SHADER);
        if(!s)return 0;
        shaderSource(s,1,&code,nullptr);compile(s);
        auto p=program();
        if(p){attach(p,s);link(p);}
        delShader(s);
        GLint ok=0;
        if(p)status(p,GL_LINK_STATUS,&ok);
        if(!ok&&p){delProgram(p);return 0;}
        return p;
    }
    void Sample(unsigned i,GLuint texture){
        active(GL_TEXTURE0+i);bind(GL_TEXTURE_2D,texture);
    }
    bool Allocate(GLuint& t,GLenum format,int w,int h){
        gen(1,&t);
        if(!t)return false;
        Sample(0,t);
        storage(GL_TEXTURE_2D,1,format,w,h);
        param(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        param(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        param(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        param(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        return error()==GL_NO_ERROR;
    }
    void RunStereo(unsigned groupsX,unsigned groupsY){
        // Each workgroup belongs to one eye. Synchronize once per stage,
        // after both eyes have written their independent destinations.
        dispatch(groupsX,groupsY,2);
        barrier(GL_TEXTURE_FETCH_BARRIER_BIT|GL_TEXTURE_UPDATE_BARRIER_BIT|GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
    }
public:
    template<class Resolve> void Load(Resolve resolve){
        resolved=resolve(error,"glGetError")&&resolve(gen,"glGenTextures")&&resolve(remove,"glDeleteTextures")
            &&resolve(active,"glActiveTexture")&&resolve(bind,"glBindTexture")&&resolve(param,"glTexParameteri")
            &&resolve(storage,"glTexStorage2D")&&resolve(image,"glBindImageTexture")
            &&resolve(dispatch,"glDispatchCompute")&&resolve(barrier,"glMemoryBarrier")
            &&resolve(shader,"glCreateShader")&&resolve(shaderSource,"glShaderSource")&&resolve(compile,"glCompileShader")
            &&resolve(delShader,"glDeleteShader")&&resolve(program,"glCreateProgram")&&resolve(attach,"glAttachShader")
            &&resolve(link,"glLinkProgram")&&resolve(status,"glGetProgramiv")&&resolve(delProgram,"glDeleteProgram")
            &&resolve(use,"glUseProgram")&&resolve(setInt,"glUniform1i")&&resolve(setFloat,"glUniform1f")
            &&resolve(setMatrix,"glUniformMatrix3fv")&&resolve(setVector,"glUniform4fv");
    }
    bool Init(GLenum format,int w,int h){
        if(!resolved || (format!=GL_RGBA8&&format!=GL_SRGB8_ALPHA8) || w<64||h<64 ||
           std::uint64_t(w)*h>16u*1024u*1024u)return false;
        if(warp)return w==width && h==height && srgb==(format==GL_SRGB8_ALPHA8);
        width=w;height=h;srgb=format==GL_SRGB8_ALPHA8;
        match=Compile(MotionSearch);depth=Compile(MotionDepth);warp=Compile(MotionResolve);
        if(!match || !depth || !warp){Clear();return false;}
        // Global fit and bounds per eye followed by two 16x16 correction maps.
        if(!Allocate(flow,GL_RGBA32F,16,34)){Clear();return false;}
        for(int i=0;i<2;++i)
            if(!Allocate(source[0][i],format,w,h)||!Allocate(source[1][i],format,w,h)||
               !Allocate(output[i],GL_RGBA8,w,h)){Clear();return false;}
        return true;
    }
    template<class Copy> bool Capture(const GLuint* eyes,Copy copy){
        index^=1;dirty=true;
        for(int eye=0;eye<2;++eye)
            copy(eyes[eye],GL_TEXTURE_2D,0,0,0,0,source[index][eye],GL_TEXTURE_2D,0,0,0,0,width,height,1);
        return error()==GL_NO_ERROR;
    }
    const GLuint* Latest()const{return source[index];}
    using EyeRotations=std::array<MotionRotationPair,2>;
    const GLuint* Render(float t,const EyeRotations* rotations=nullptr){
        if(t<=0)return source[index^1];
        if(t>=1)return source[index];
        for(int i=0;i<2;++i){
            Sample(i,source[index^1][i]);Sample(2+i,source[index][i]);
        }
        static constexpr float identity[]={1,0,0,0,1,0,0,0,1};
        static constexpr float flat[]={.5f,.5f,0,0};
        if(dirty){
            use(match);
            for(int i=0;i<2;++i){
                setMatrix(i,1,GL_FALSE,rotations?(*rotations)[i].forward.data():identity);
                setVector(2+i,1,rotations?(*rotations)[i].lens.data():flat);
            }
            image(0,flow,0,GL_FALSE,0,GL_WRITE_ONLY,GL_RGBA32F);
            RunStereo(1,1);
            use(depth);
            for(int i=0;i<2;++i)
                setMatrix(i,1,GL_FALSE,rotations?(*rotations)[i].forward.data():identity);
            image(0,flow,0,GL_FALSE,0,GL_READ_WRITE,GL_RGBA32F);
            RunStereo(16,2);
        }
        use(warp);Sample(4,flow);setFloat(0,t);setInt(1,srgb);
        for(int i=0;i<2;++i){
            const float* map=identity;
            if(rotations)map=(t<.5f?(*rotations)[i].forward:(*rotations)[i].reverse).data();
            setMatrix(2+i,1,GL_FALSE,map);
            setVector(4+i,1,rotations?(*rotations)[i].lens.data():flat);
            image(i,output[i],0,GL_FALSE,0,GL_WRITE_ONLY,GL_RGBA8);
        }
        RunStereo((width+7)/8,(height+7)/8);
        use(0);dirty=false;
        return error()==GL_NO_ERROR ? output : nullptr;
    }
    void Clear(){
        if(!resolved)return;
        if(match)delProgram(match);
        if(depth)delProgram(depth);
        if(warp)delProgram(warp);
        if(match||depth||warp){
            remove(2,source[0]);remove(2,source[1]);remove(2,output);
            remove(1,&flow);
        }
        for(auto& pair:source)pair[0]=pair[1]=0;
        output[0]=output[1]=flow=match=depth=warp=0;
        index=0;dirty=false;
    }
};
}
