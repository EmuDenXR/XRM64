#pragma once
#include <array>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <string>
#include <sstream>
namespace rmgxr::perf {
using Clock=std::chrono::steady_clock;
enum class Bucket:unsigned{Dispatch,Camera,Callback,EyeCallbacks,Publish,WaitFrame,WaitImage,EndFrame,HostPresent,StateSnapshot,TargetBridge,ProjectionSetup,EyeSetup,StateRestore,SkyPrepare,SkyHash,SkyUpload,SkySubmit,WaitWorker,InspectorDraw,InspectorFrame,ShaderMiss,ShaderStartup,ColorCopy,ColorRead,ColorWait,Count};
inline constexpr const char*Names[]={"dispatch","camera","callback","eye_callbacks","publish","xr_wait_frame","xr_wait_image","xr_end_frame","host_present","state_snapshot","target_bridge","projection_setup","eye_setup","state_restore","sky_prepare","sky_hash","sky_upload","sky_submit","xr_wait_worker","inspector_draw","inspector_frame","shader_miss","shader_startup","color_copy","color_read","color_wait"};
static_assert(sizeof(Names)/sizeof(Names[0])==unsigned(Bucket::Count));
struct Stats{std::array<double,unsigned(Bucket::Count)>ms{};std::array<unsigned long long,unsigned(Bucket::Count)>calls{};unsigned frames=0;Clock::time_point start=Clock::now();};
inline Stats& Local(){static thread_local Stats stats;return stats;}
inline const char* Path(){static const std::string path=[](){const char*p=std::getenv("RMG_XR_PERF_LOG");return std::string(p?p:"");}();return path.c_str();}
struct AutoSamples{
 // Odd prime avoids always sampling the empty half of a two/three-VI game.
 static constexpr unsigned Period=61,Limit=64;
 void(*sink)(const std::string&)=nullptr;unsigned frames=0,reports=0;bool sample=false;
 unsigned combinedRestores=0,separateRestores=0;
};
inline AutoSamples& Auto(){static thread_local AutoSamples state;return state;}
inline void ConfigureAuto(void(*sink)(const std::string&)){Auto()=AutoSamples{};Auto().sink=sink;Local()=Stats{};}
inline bool Active(){return Path()[0]||Auto().sample;}
struct Scope{
 Bucket bucket;bool active;Clock::time_point start;
 explicit Scope(Bucket b):bucket(b),active(Active()){if(active)start=Clock::now();}
 void Stop(){if(!active)return;auto&s=Local();const auto i=unsigned(bucket);s.ms[i]+=std::chrono::duration<double,std::milli>(Clock::now()-start).count();++s.calls[i];active=false;}
 ~Scope(){Stop();}
};
inline void Report(const char*domain){
 if(!Path()[0]){
  auto&a=Auto();if(!a.sink||a.reports>=AutoSamples::Limit)return;
  if(a.sample){
   const unsigned sample=++a.reports;
   try{auto&s=Local();std::ostringstream out;out<<std::fixed<<std::setprecision(3)
       <<"1.22I AUTO-COST domain="<<domain<<" sample="<<sample<<" publish="<<a.frames
       <<" fbo_combined="<<a.combinedRestores<<" fbo_separate="<<a.separateRestores
       <<" cpu_interval_ms="<<std::chrono::duration<double,std::milli>(Clock::now()-s.start).count();
   for(unsigned i=0;i<unsigned(Bucket::Count);++i)if(s.calls[i])out<<' '<<Names[i]<<"_ms="<<s.ms[i]<<' '<<Names[i]<<"_calls="<<s.calls[i];
   a.sink(out.str());}catch(...){} // Observation failure must not stop rendering.
   a.sample=false;
  }
  a.sample=a.reports<AutoSamples::Limit&&++a.frames%AutoSamples::Period==0;
  if(a.sample){Local()=Stats{};a.combinedRestores=a.separateRestores=0;}
  return;
 }
 auto&s=Local();if(++s.frames<60)return;
 const auto now=Clock::now();
 try{std::ofstream out(Path(),std::ios::app);if(out&&out.tellp()<16*1024*1024){out<<std::fixed<<std::setprecision(3)<<"PERF domain="<<domain<<" frames="<<s.frames<<" wall_ms="<<std::chrono::duration<double,std::milli>(now-s.start).count()/s.frames;for(unsigned i=0;i<unsigned(Bucket::Count);++i)if(s.calls[i])out<<" "<<Names[i]<<"_ms="<<s.ms[i]/s.frames<<" "<<Names[i]<<"_calls="<<double(s.calls[i])/s.frames;out<<"\n";}}catch(...){}
 s=Stats{};s.start=now;
}
struct FrameScope{const char*domain;Scope scope;FrameScope(const char*d,Bucket b):domain(d),scope(b){}~FrameScope(){scope.Stop();Report(domain);}};
template<class Fn>auto Measure(Bucket bucket,Fn&&fn)->decltype(fn()){Scope scope(bucket);return fn();}
}
