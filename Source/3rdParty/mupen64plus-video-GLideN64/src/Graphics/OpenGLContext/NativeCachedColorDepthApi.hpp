#pragma once
#include "CachedColorDepthGpu.hpp"
#include "CachedStereoSnapshot.hpp"
#include "CachedStereoPolicy.h"
namespace rmgxr::cached_color_depth {
struct NativeApi {
 template<class...A>auto ActiveTexture(A...a){return ::glActiveTexture(a...);}
 template<class...A>auto AttachShader(A...a){return ::glAttachShader(a...);}
 template<class...A>auto BindFramebuffer(A...a){return ::glBindFramebuffer(a...);}
 template<class...A>auto BindTexture(A...a){return ::glBindTexture(a...);}
 template<class...A>auto BindVertexArray(A...a){return ::glBindVertexArray(a...);}
 template<class...A>auto CompileShader(A...a){return ::glCompileShader(a...);}
 template<class...A>auto CreateProgram(A...a){return ::glCreateProgram(a...);}
 template<class...A>auto CreateShader(A...a){return ::glCreateShader(a...);}
 template<class...A>auto DeleteProgram(A...a){return ::glDeleteProgram(a...);}
 template<class...A>auto DeleteShader(A...a){return ::glDeleteShader(a...);}
 template<class...A>auto DeleteVertexArrays(A...a){return ::glDeleteVertexArrays(a...);}
 template<class...A>auto DepthFunc(A...a){return ::glDepthFunc(a...);}
 template<class...A>auto DepthMask(A...a){return ::glDepthMask(a...);}
 template<class...A>auto DepthRangef(A...a){return ::glDepthRangef(a...);}
 template<class...A>auto Disable(A...a){return ::glDisable(a...);}
 template<class...A>auto DrawArrays(A...a){return ::glDrawArrays(a...);}
 template<class...A>auto Enable(A...a){return ::glEnable(a...);}
 template<class...A>auto GenVertexArrays(A...a){return ::glGenVertexArrays(a...);}
 template<class...A>auto GetBooleanv(A...a){return ::glGetBooleanv(a...);}
 template<class...A>auto GetFloatv(A...a){return ::glGetFloatv(a...);}
 template<class...A>auto GetIntegerv(A...a){return ::glGetIntegerv(a...);}
 template<class...A>auto GetProgramiv(A...a){return ::glGetProgramiv(a...);}
 template<class...A>auto GetShaderiv(A...a){return ::glGetShaderiv(a...);}
 template<class...A>auto GetUniformLocation(A...a){return ::glGetUniformLocation(a...);}
 template<class...A>auto IsEnabled(A...a){return ::glIsEnabled(a...);}
 template<class...A>auto LinkProgram(A...a){return ::glLinkProgram(a...);}
 template<class...A>auto ShaderSource(A...a){return ::glShaderSource(a...);}
 template<class...A>auto Uniform1i(A...a){return ::glUniform1i(a...);}
 template<class...A>auto Uniform2i(A...a){return ::glUniform2i(a...);}
 template<class...A>auto Uniform4fv(A...a){return ::glUniform4fv(a...);}
 template<class...A>auto UseProgram(A...a){return ::glUseProgram(a...);}
 template<class...A>auto Viewport(A...a){return ::glViewport(a...);}
 template<class...A>auto BindBuffer(A...a){return ::glBindBuffer(a...);}
 template<class...A>auto GenTextures(A...a){return ::glGenTextures(a...);}
 template<class...A>auto GenFramebuffers(A...a){return ::glGenFramebuffers(a...);}
 template<class...A>auto DeleteTextures(A...a){return ::glDeleteTextures(a...);}
 template<class...A>auto DeleteFramebuffers(A...a){return ::glDeleteFramebuffers(a...);}
 template<class...A>auto TexImage2D(A...a){return ::glTexImage2D(a...);}
 template<class...A>auto TexParameteri(A...a){return ::glTexParameteri(a...);}
 template<class...A>auto FramebufferTexture2D(A...a){return ::glFramebufferTexture2D(a...);}
 template<class...A>auto CheckFramebufferStatus(A...a){return ::glCheckFramebufferStatus(a...);}
 template<class...A>auto BlitFramebuffer(A...a){return ::glBlitFramebuffer(a...);}
 template<class...A>auto GetFramebufferAttachmentParameteriv(A...a){return ptrGetFramebufferAttachmentParameteriv(a...);}
};
}
