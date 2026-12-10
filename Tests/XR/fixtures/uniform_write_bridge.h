#pragma once
#include "RMGXRUniformLocations.h"
namespace uniform_locations=rmgxr::uniform_locations;
// Match the production writer contract in fixtures including helper .inl files.
void SetIntegerUniform(GLint program,uniform_locations::Slot slot,int value){
 uniform_locations::Local().SetInteger(unsigned(program),slot,value,
 [](unsigned id,const char*name){return glGetUniformLocation(id,name);},
 [](int location,int v){glUniform1i(location,v);});
}
