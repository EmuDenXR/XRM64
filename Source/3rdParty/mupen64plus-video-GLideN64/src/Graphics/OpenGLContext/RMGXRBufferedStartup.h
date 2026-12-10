#pragma once
#include <cstdint>
#include <cstring>

namespace rmgxr::buffered_startup {
template<class Proc>
bool IsWglProcedure(Proc procedure)
{
    const auto address=reinterpret_cast<std::uintptr_t>(procedure);
    return address>3&&address!=static_cast<std::uintptr_t>(-1);
}

template<class Gen,class Bind,class Delete>
const char* MissingDesktopVao(const char* version, Gen gen, Bind bind, Delete del)
{
    if(!version || !version[0])return "GL_VERSION for a current context";
    // Match GLInfo::isGLESX. Leave the separately selected GLES path alone.
    if(std::strstr(version,"OpenGL ES"))return nullptr;
    if(!IsWglProcedure(gen))return "glGenVertexArrays";
    if(!IsWglProcedure(bind))return "glBindVertexArray";
    if(!IsWglProcedure(del))return "glDeleteVertexArrays";
    return nullptr;
}
}
