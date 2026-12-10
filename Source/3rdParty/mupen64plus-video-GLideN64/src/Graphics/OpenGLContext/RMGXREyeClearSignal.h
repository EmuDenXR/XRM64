#pragma once
namespace rmgxr::eye_clear {
inline void(*callback)()=nullptr;
inline void Notify(){if(callback)callback();}
}
