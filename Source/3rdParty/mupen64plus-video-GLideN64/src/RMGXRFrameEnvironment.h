#pragma once
#include <array>
#include <cstdlib>
#include <string>
namespace rmgxr::frame_environment {
enum class Key:unsigned{TRACE_2D,DIRECT_EYES,GENERIC_PROJECTION,LEGACY_2D,NATIVE_CAMERA,NATIVE_HUD,NATIVE_SBS_PROBE,NATIVE_STEREO_STRENGTH,NATIVE_VISIBLE_FRACTION,NATIVE_WORLD_ONLY,SHARED_2D,NATIVE_UNCLIPPED,NATIVE_BILLBOARDS,GAME_CAMERA_ZOOM,PROJECTIVE_SKY,FLAT_REPEAT,RASTER_PANORAMA,SCENE_SURFACE,CLOUD_OVERSCAN,CLOUD_NO_REPEAT,STABLE_CLOUDS,SOURCE_EPOCH,
    SINGLE_PASS,TOOIE_LAYERED,DRAW_REUSE,BANJO_DRAW_REUSE,MATRIX_REUSE,STATE_CACHE,TOOIE_STATE_CACHE,Count};
inline constexpr const char* Names[]={"RMG_XR_2D_TRACE","RMG_XR_DIRECT_EYES","RMG_XR_GENERIC_PROJECTION","RMG_XR_LEGACY_2D","RMG_XR_NATIVE_CAMERA","RMG_XR_NATIVE_HUD","RMG_XR_NATIVE_SBS_PROBE","RMG_XR_NATIVE_STEREO_STRENGTH","RMG_XR_NATIVE_VISIBLE_FRACTION","RMG_XR_NATIVE_WORLD_ONLY","RMG_XR_SHARED_2D","RMG_XR_NATIVE_UNCLIPPED","RMG_XR_NATIVE_BILLBOARDS","RMG_XR_GAME_CAMERA_ZOOM","RMG_XR_EXPERIMENTAL_PROJECTIVE_SKY","RMG_XR_EXPERIMENTAL_FLAT_REPEAT","RMG_XR_EXPERIMENTAL_RASTER_PANORAMA","RMG_XR_EXPERIMENTAL_SCENE_SURFACE","RMG_XR_EXPERIMENTAL_CLOUD_OVERSCAN","RMG_XR_EXPERIMENTAL_CLOUD_NO_REPEAT","RMG_XR_EXPERIMENTAL_STABLE_CLOUDS","RMG_XR_EXPERIMENTAL_SOURCE_EPOCH"
    ,"RMG_XR_SINGLE_PASS","RMG_XR_TOOIE_LAYERED","RMG_XR_DRAW_REUSE","RMG_XR_BANJO_DRAW_REUSE","RMG_XR_MATRIX_REUSE","RMG_XR_STATE_CACHE","RMG_XR_TOOIE_STATE_CACHE"};
static_assert(std::size(Names)==unsigned(Key::Count));
class Cache {
 struct Value{bool read=false,present=false;std::string text;};
 std::array<Value,unsigned(Key::Count)>values{};bool active=false;
public:
 void Activate(){active=true;}
 void NextFrame(){for(auto&v:values)v.read=false;}
 void Reset(){active=false;NextFrame();}
 template<class Read>const char*Get(Key key,Read&&read){
  const unsigned i=unsigned(key);if(!active)return read(Names[i]);
  auto&v=values[i];if(!v.read){const char*p=read(Names[i]);v.present=p!=nullptr;v.text=p?p:"";v.read=true;}
  return v.present?v.text.c_str():nullptr;
 }
};
inline Cache& Local(){static thread_local Cache state;return state;}
inline const char*Get(Key key){return Local().Get(key,[](const char*name){return std::getenv(name);});}
struct EndFrame{~EndFrame(){Local().NextFrame();}};
}
