#pragma once
#include "RMGXRFrameEnvironment.h"
#include <cstdint>
#include <cstdlib>
namespace rmgxr::source_epoch {
inline bool Enabled(){const char*p=::rmgxr::frame_environment::Get(::rmgxr::frame_environment::Key::SOURCE_EPOCH);return p&&p[0]=='1';}
// Numeric lifetime only; never owns a texture or saves a draw callback.
struct State {
 std::uint64_t serial=0,generation=0;bool hudPending=false;
 void Reset(){serial=generation=0;hudPending=false;}
 void Runtime(std::uint64_t next){if(serial!=next){serial=next;hudPending=false;}}
 void Begin(std::uint64_t current,bool hadHud){Runtime(current);++generation;hudPending|=hadHud;}
 bool NeedsHud(std::uint64_t current)const{return hudPending&&serial==current;}
 void HudCleared(std::uint64_t current){if(serial==current)hudPending=false;}
};
inline State current;
}
