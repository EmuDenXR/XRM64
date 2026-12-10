#pragma once
#include "DepthVolumeGpu.hpp"
namespace rmgxr::depth_volume {
struct NativeApi {
 template<class...A> auto AttachShader(A...args){return glAttachShader(args...);}
 template<class...A> auto BindFramebuffer(A...args){return glBindFramebuffer(args...);}
 template<class...A> auto BindVertexArray(A...args){return glBindVertexArray(args...);}
 void BlendEquation(GLenum mode){ptrBlendEquationSeparate(mode,mode);}
 template<class...A> auto BlendEquationSeparate(A...args){return ptrBlendEquationSeparate(args...);}
 template<class...A> auto BlendFuncSeparate(A...args){return glBlendFuncSeparate(args...);}
 template<class...A> auto Clear(A...args){return glClear(args...);}
 template<class...A> auto ClearStencil(A...args){return glClearStencil(args...);}
 template<class...A> auto ColorMask(A...args){return glColorMask(args...);}
 template<class...A> auto CompileShader(A...args){return glCompileShader(args...);}
 template<class...A> auto CreateProgram(A...args){return glCreateProgram(args...);}
 template<class...A> auto CreateShader(A...args){return glCreateShader(args...);}
 template<class...A> auto CullFace(A...args){return glCullFace(args...);}
 template<class...A> auto DeleteProgram(A...args){return glDeleteProgram(args...);}
 template<class...A> auto DeleteShader(A...args){return glDeleteShader(args...);}
 template<class...A> auto DeleteVertexArrays(A...args){return glDeleteVertexArrays(args...);}
 template<class...A> auto DepthFunc(A...args){return glDepthFunc(args...);}
 template<class...A> auto DepthMask(A...args){return glDepthMask(args...);}
 template<class...A> auto Disable(A...args){return glDisable(args...);}
 template<class...A> auto DrawArrays(A...args){return glDrawArrays(args...);}
 template<class...A> auto Enable(A...args){return glEnable(args...);}
 template<class...A> auto FrontFace(A...args){return glFrontFace(args...);}
 template<class...A> auto GenVertexArrays(A...args){return glGenVertexArrays(args...);}
 template<class...A> auto GetBooleanv(A...args){return glGetBooleanv(args...);}
 template<class...A> auto GetFramebufferAttachmentParameteriv(A...args){return ptrGetFramebufferAttachmentParameteriv(args...);}
 template<class...A> auto GetIntegerv(A...args){return glGetIntegerv(args...);}
 template<class...A> auto GetProgramiv(A...args){return glGetProgramiv(args...);}
 template<class...A> auto GetShaderiv(A...args){return glGetShaderiv(args...);}
 template<class...A> auto GetUniformLocation(A...args){return glGetUniformLocation(args...);}
 template<class...A> auto IsEnabled(A...args){return glIsEnabled(args...);}
 template<class...A> auto LinkProgram(A...args){return glLinkProgram(args...);}
 template<class...A> auto ShaderSource(A...args){return glShaderSource(args...);}
 template<class...A> auto StencilFunc(A...args){return glStencilFunc(args...);}
 template<class...A> auto StencilMask(A...args){return glStencilMask(args...);}
 template<class...A> auto StencilOp(A...args){return glStencilOp(args...);}
 template<class...A> auto Uniform1f(A...args){return glUniform1f(args...);}
 template<class...A> auto Uniform1i(A...args){return glUniform1i(args...);}
 template<class...A> auto Uniform4fv(A...args){return glUniform4fv(args...);}
 template<class...A> auto UseProgram(A...args){return glUseProgram(args...);}
 template<class...A> auto Viewport(A...args){return glViewport(args...);}
};
}
