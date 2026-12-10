#pragma once
#include <array>
#include <cstdint>
#include <cmath>
namespace rmgxr::deferred_clear {
struct Key {std::uint64_t game=0;unsigned color=0,depth=0,width=0,height=0;
 bool Same(const Key&o)const{return game==o.game&&color==o.color&&depth==o.depth&&width==o.width&&height==o.height;}};
// Scalar source initialization only. Never holds a source texture, acquired
// eye handle or draw callback. Survives at most the following VI boundary.
struct Pending {
 Key key{};std::array<float,4>rgba{};std::uint64_t tick=0,stagedTick=0;bool valid=false;
 void Reset(){*this={};}
 bool Stage(const Key&k,const std::array<float,4>&color){
  if(!k.color||k.color==k.depth||k.width<64||k.height<64)return false;
  for(float v:color)if(!std::isfinite(v)||v<0||v>1)return false;
  if(color[3]<.999f)return false;key=k;rgba=color;stagedTick=tick;valid=true;return true;
 }
 bool Matches(const Key&k)const{return valid&&tick-stagedTick<=1&&key.Same(k);}
 bool Take(const Key&k,std::array<float,4>&color){if(!Matches(k))return false;color=rgba;valid=false;return true;}
 void Advance(){++tick;if(valid&&tick-stagedTick>1)valid=false;}
};
}
