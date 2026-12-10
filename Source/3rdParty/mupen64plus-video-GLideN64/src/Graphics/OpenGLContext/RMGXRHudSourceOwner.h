#pragma once
#include <cstdint>
namespace rmgxr::hud_source {
struct Owner{
 std::uint64_t serial=0;unsigned color=0;bool known=false;
 bool Replace(std::uint64_t frame,unsigned target,bool hasDraws){
  if(!known||serial!=frame||!hasDraws){serial=frame;color=target;known=true;return false;}
  const bool changed=color!=target;color=target;return changed;
 }
};
}
