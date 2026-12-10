// Frozen pre-optimization uniform cache; independent event-trace oracle.
#pragma once
#include <array>
#include <limits>
#include <cstring>
#include <unordered_map>
#include <deque>
#include <algorithm>
namespace rmgxr::uniform_reference_122b {
enum class Slot:unsigned{BackdropEdges,CloudEnabled,DirectClipFromPlane,DirectProjectionEnabled,DirectSourceToNdc,EyeSign,GradientEnabled,NativeCameraEnabled,NativeClipFromGameClip,NativeSbsEnabled,ScreenDepth,StereoStrength,VisibleFraction,HudPass,BackgroundTexOffset,PrimitiveClipDepth,ScreenXYClip,SourceDepthMask,SourceDepthImage,SourceDepthScale,SourceDepthCompare,StereoWindow,StereoWindowScissor,Count};
inline constexpr const char* Names[]={"uRMGXRBackdropEdges","uRMGXRCloudEnabled","uRMGXRDirectClipFromPlane","uRMGXRDirectProjectionEnabled","uRMGXRDirectSourceToNdc","uRMGXREyeSign","uRMGXRGradientEnabled","uRMGXRNativeCameraEnabled","uRMGXRNativeClipFromGameClip","uRMGXRNativeSbsEnabled","uRMGXRScreenDepth","uRMGXRStereoStrength","uRMGXRVisibleFraction","uRMGXRHudPass","uRMGXRBackgroundTexOffset","uRMGXRPrimitiveClipDepth","uRMGXRScreenXYClip","uRMGXRSourceDepthMask","uRMGXRSourceDepthImage","uRMGXRSourceDepthScale","uRMGXRSourceDepthCompare","uRMGXRStereoWindow","uRMGXRStereoWindowScissor"};
// Cache locations only for registered linked combiner lifetimes. Unregistered
// special programs always query directly; missing uniforms (-1) are cached too.
class Cache {
 static constexpr int Missing=std::numeric_limits<int>::min();
 struct Program{std::array<int,unsigned(Slot::Count)>values;std::array<int,unsigned(Slot::Count)>integers{};std::array<bool,unsigned(Slot::Count)>integerValid{};std::array<float,3>primitiveDepth{};bool primitiveDepthValid=false;Program(){values.fill(Missing);}};
 std::unordered_map<unsigned,Program>programs;
 std::deque<unsigned>linkedOrder;
public:
 // Bound storage without flushing every other live program at the limit.
 // FIFO work happens only at link/delete, never in the per-draw Get path.
 void Register(unsigned id){if(!id)return;Remove(id);if(programs.size()>=512){programs.erase(linkedOrder.front());linkedOrder.pop_front();}programs.emplace(id,Program{});linkedOrder.push_back(id);}
 void Remove(unsigned id){if(!programs.erase(id))return;const auto found=std::find(linkedOrder.begin(),linkedOrder.end(),id);if(found!=linkedOrder.end())linkedOrder.erase(found);}
 // These XR-private flags have every production writer routed through SetInteger.
 // Other slots always upload; unregistered programs never retain value state.
 template<class Query,class Upload>void SetInteger(unsigned id,Slot slot,int value,Query&&query,Upload&&upload){
  const int location=Get(id,slot,query);if(location<0)return;
  auto p=programs.find(id);const unsigned i=unsigned(slot);
  const bool owned=slot==Slot::NativeSbsEnabled||slot==Slot::ScreenDepth||slot==Slot::NativeCameraEnabled||slot==Slot::DirectProjectionEnabled||slot==Slot::CloudEnabled||slot==Slot::GradientEnabled||slot==Slot::BackdropEdges;
  if(!owned||p==programs.end()){upload(location,value);return;}
  auto&state=p->second;
  if(state.integerValid[i]&&state.integers[i]==value)return;
  upload(location,value);state.integers[i]=value;state.integerValid[i]=true;
 }

 // The primitive-depth coefficient has exactly two writers: native setup and
 // source reset, both routed here. Exact bytes preserve signed zero/NaN bits.
 template<class Query,class Upload>void SetFloat3(unsigned id,Slot slot,const float*value,Query&&query,Upload&&upload){
  const int location=Get(id,slot,query);if(location<0)return;
  auto p=programs.find(id);
  if(slot!=Slot::PrimitiveClipDepth||p==programs.end()){upload(location,value);return;}
  auto&state=p->second;
  if(state.primitiveDepthValid&&std::memcmp(state.primitiveDepth.data(),value,sizeof(float)*3)==0)return;
  upload(location,value);std::memcpy(state.primitiveDepth.data(),value,sizeof(float)*3);state.primitiveDepthValid=true;
 }

 template<class Query>int Get(unsigned id,Slot slot,Query&&query){
  const unsigned i=unsigned(slot);auto p=programs.find(id);
  if(p==programs.end())return query(id,Names[i]);
  auto&v=p->second.values[i];if(v==Missing)v=query(id,Names[i]);return v;
 }
};
// The renderer owns a GL context on its rendering thread. Never share locations
// between threads/contexts; a nonregistered thread falls back to real queries.
inline Cache& Local(){static thread_local Cache state;return state;}
}
