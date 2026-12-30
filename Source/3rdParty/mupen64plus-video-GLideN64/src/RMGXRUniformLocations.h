#pragma once
#include <array>
#include <limits>
#include <cstring>
#include <unordered_map>
#include <deque>
#include <algorithm>
#include <utility>
#include <initializer_list>
namespace rmgxr::uniform_locations {
enum class Slot:unsigned{BackdropEdges,CloudEnabled,DirectClipFromPlane,DirectProjectionEnabled,DirectSourceToNdc,EyeSign,GradientEnabled,NativeCameraEnabled,NativeClipFromGameClip,NativeSbsEnabled,ScreenDepth,StereoStrength,VisibleFraction,HudPass,BackgroundTexOffset,PrimitiveClipDepth,ScreenXYClip,SourceDepthMask,SourceDepthImage,SourceDepthScale,SourceDepthCompare,StereoWindow,StereoWindowScissor,HunterTint,LayerBase,Count};
inline constexpr const char* Names[]={"uRMGXRBackdropEdges","uRMGXRCloudEnabled","uRMGXRDirectClipFromPlane","uRMGXRDirectProjectionEnabled","uRMGXRDirectSourceToNdc","uRMGXREyeSign","uRMGXRGradientEnabled","uRMGXRNativeCameraEnabled","uRMGXRNativeClipFromGameClip","uRMGXRNativeSbsEnabled","uRMGXRScreenDepth","uRMGXRStereoStrength","uRMGXRVisibleFraction","uRMGXRHudPass","uRMGXRBackgroundTexOffset","uRMGXRPrimitiveClipDepth","uRMGXRScreenXYClip","uRMGXRSourceDepthMask","uRMGXRSourceDepthImage","uRMGXRSourceDepthScale","uRMGXRSourceDepthCompare","uRMGXRStereoWindow","uRMGXRStereoWindowScissor","uRMGXRHunterTint","uRMGXRLayerBase"};
// Only a successful matrix pair can select both layers in one draw.
inline constexpr int NativeCameraSelector(bool active,bool paired,unsigned eye,bool layered){
 if(!active)return 0;
 if(!paired)return 1;
 return layered ? 6 : 4+int(eye);
}
// Cache locations only for registered linked combiner lifetimes. Unregistered
// special programs always query directly; missing uniforms (-1) are cached too.
class Cache {
 static constexpr int Missing=std::numeric_limits<int>::min();
 struct Program{std::array<int,unsigned(Slot::Count)>values;std::array<int,unsigned(Slot::Count)>integers{};std::array<bool,unsigned(Slot::Count)>integerValid{};std::array<float,3>primitiveDepth{};bool primitiveDepthValid=false;
  int nativePairLocation=Missing;std::array<float,32>nativePair{};bool nativePairValid=false;
  Program(){values.fill(Missing);}};
 std::unordered_map<unsigned,Program>programs;
 std::deque<unsigned>linkedOrder;
 unsigned lastId=0;Program*lastProgram=nullptr;bool lastKnown=false;
 void ClearLast(){lastKnown=false;lastProgram=nullptr;}
 Program*Find(unsigned id){
  if(lastKnown&&lastId==id)return lastProgram;
  const auto found=programs.find(id);lastId=id;lastKnown=true;
  lastProgram=found==programs.end()?nullptr:&found->second;return lastProgram;
 }
 template<class Query>int Resolve(Program*p,unsigned id,Slot slot,Query&&query){
  if(!p)return query(id,Names[unsigned(slot)]);
  auto&v=p->values[unsigned(slot)];if(v==Missing)v=query(id,Names[unsigned(slot)]);return v;
 }
public:
 Cache()=default;
 // A copied/moved cache owns different nodes; never copy the fast pointer.
 Cache(const Cache&other):programs(other.programs),linkedOrder(other.linkedOrder){}
 Cache&operator=(const Cache&other){ClearLast();if(this!=&other){programs=other.programs;linkedOrder=other.linkedOrder;}return *this;}
 Cache(Cache&&other):programs(std::move(other.programs)),linkedOrder(std::move(other.linkedOrder)){other.ClearLast();}
 Cache&operator=(Cache&&other){ClearLast();if(this!=&other){programs=std::move(other.programs);linkedOrder=std::move(other.linkedOrder);other.ClearLast();}return *this;}
 // Bound storage without flushing every other live program at the limit.
 // FIFO work happens only at link/delete, never in the per-draw Get path.
 void Register(unsigned id){if(!id)return;Remove(id);if(programs.size()>=512){programs.erase(linkedOrder.front());linkedOrder.pop_front();}programs.emplace(id,Program{});linkedOrder.push_back(id);}
 void Remove(unsigned id){ClearLast();if(!programs.erase(id))return;const auto found=std::find(linkedOrder.begin(),linkedOrder.end(),id);if(found!=linkedOrder.end())linkedOrder.erase(found);}
 // These XR-private flags have every production writer routed through SetInteger.
 // Other slots always upload; unregistered programs never retain value state.
 template<class Query,class Upload>void SetInteger(unsigned id,Slot slot,int value,Query&&query,Upload&&upload){
  const int location=Get(id,slot,query);if(location<0)return;
  auto*p=Find(id);
  const unsigned i=unsigned(slot);
  const bool owned=slot==Slot::NativeSbsEnabled||slot==Slot::ScreenDepth||slot==Slot::NativeCameraEnabled||slot==Slot::DirectProjectionEnabled||slot==Slot::CloudEnabled||slot==Slot::GradientEnabled||slot==Slot::BackdropEdges;
  if(!owned||!p){upload(location,value);return;}
  auto&state=*p;
  if(state.integerValid[i]&&state.integers[i]==value)return;
  upload(location,value);state.integers[i]=value;state.integerValid[i]=true;
 }

 // Registered owned zeros already have a known GPU value and resolved location.
 // Check the whole group with one program lookup. Unknown programs decline so
 // the caller retains its exact old query/upload fallback.
 template<class Query,class Upload>bool TryResetZeros(unsigned id,std::initializer_list<Slot>zeroFlags,Query&&query,Upload&&upload){
  auto*p=Find(id);if(!p)return false;
  for(Slot slot:zeroFlags){const unsigned i=unsigned(slot);
   if(p&&p->integerValid[i]&&p->integers[i]==0)continue;
   SetInteger(id,slot,0,query,upload);p=Find(id);
  }
  return true;
 }

 // The primitive-depth coefficient has exactly two writers: native setup and
 // source reset, both routed here. Exact bytes preserve signed zero/NaN bits.
 template<class Query,class Upload>void SetFloat3(unsigned id,Slot slot,const float*value,Query&&query,Upload&&upload){
  const int location=Get(id,slot,query);if(location<0)return;
  auto*p=Find(id);
  if(slot!=Slot::PrimitiveClipDepth||!p){upload(location,value);return;}
  auto&state=*p;
  if(state.primitiveDepthValid&&std::memcmp(state.primitiveDepth.data(),value,sizeof(float)*3)==0)return;
  upload(location,value);std::memcpy(state.primitiveDepth.data(),value,sizeof(float)*3);state.primitiveDepthValid=true;
 }

 // Only this method writes the private triangle pair array [0..7].
 // Legacy/special programs keep their original [0..3] and scalar gate1 path.
 // Store both eyes once per exact change, rather than overwriting one matrix
 // left/right on every batch. Relink/delete/FIFO reset the whole Program.
 template<class Query,class Upload>bool TryNativePair(unsigned id,const float*left,const float*right,Query&&query,Upload&&upload){
  auto*p=Find(id);if(!p)return false;
  if(p->nativePairLocation==Missing){
   const int location=query(id,"uRMGXRNativeClipPair[0]");
   p=Find(id);if(!p)return false;p->nativePairLocation=location;
  }
  if(p->nativePairLocation<0)return false;
  if(p->nativePairValid&&std::memcmp(p->nativePair.data(),left,16*sizeof(float))==0&&
     std::memcmp(p->nativePair.data()+16,right,16*sizeof(float))==0)return true;
  std::array<float,32>pair;std::memcpy(pair.data(),left,16*sizeof(float));std::memcpy(pair.data()+16,right,16*sizeof(float));
  upload(p->nativePairLocation,pair.data());p->nativePair=pair;p->nativePairValid=true;return true;
 }

 template<class Query>int Get(unsigned id,Slot slot,Query&&query){
  return Resolve(Find(id),id,slot,query);
 }
};
// The renderer owns a GL context on its rendering thread. Never share locations
// between threads/contexts; a nonregistered thread falls back to real queries.
inline Cache& Local(){static thread_local Cache state;return state;}
}
