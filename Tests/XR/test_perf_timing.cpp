#include "RMGXRPerfTiming.h"
#include <cassert>
#include <iostream>
int main(int argc,char**argv){
 if(argc>1){_putenv_s("RMG_XR_PERF_LOG",argv[1]);assert(rmgxr::perf::Active());for(unsigned frame=0;frame<60;++frame){rmgxr::perf::FrameScope f("test",rmgxr::perf::Bucket::Publish);assert(rmgxr::perf::Measure(rmgxr::perf::Bucket::Callback,[]{return 77;})==77);for(auto b:{rmgxr::perf::Bucket::StateSnapshot,rmgxr::perf::Bucket::TargetBridge,rmgxr::perf::Bucket::ProjectionSetup,rmgxr::perf::Bucket::EyeSetup,rmgxr::perf::Bucket::StateRestore,rmgxr::perf::Bucket::SkyPrepare,rmgxr::perf::Bucket::SkyHash,rmgxr::perf::Bucket::SkyUpload,rmgxr::perf::Bucket::SkySubmit,rmgxr::perf::Bucket::InspectorDraw,rmgxr::perf::Bucket::InspectorFrame,
    rmgxr::perf::Bucket::ShaderMiss,rmgxr::perf::Bucket::ShaderStartup,rmgxr::perf::Bucket::ColorCopy,
    rmgxr::perf::Bucket::ColorRead,rmgxr::perf::Bucket::ColorWait}){rmgxr::perf::Scope scope(b);scope.Stop();scope.Stop();}}std::ifstream in(argv[1]);std::string line;std::getline(in,line);assert(line.find("PERF domain=test frames=60")!=std::string::npos&&line.find("callback_calls=1.000")!=std::string::npos);for(const char*name:{"state_snapshot","target_bridge","projection_setup","eye_setup","state_restore","sky_prepare","sky_hash","sky_upload","sky_submit","inspector_draw","inspector_frame",
    "shader_miss","shader_startup","color_copy","color_read","color_wait"})assert(line.find(std::string(name)+"_calls=1.000")!=std::string::npos);std::cout<<"Timing enabled PASS: callbacks/results unchanged; aggregate report after 60 frames\n";return 0;}
 _putenv_s("RMG_XR_PERF_LOG","");assert(!rmgxr::perf::Active());
 unsigned calls=0;const int value=rmgxr::perf::Measure(rmgxr::perf::Bucket::WaitFrame,[&]{++calls;return 123;});assert(value==123&&calls==1);
 {rmgxr::perf::Scope s(rmgxr::perf::Bucket::Callback);s.Stop();s.Stop();}
 assert(rmgxr::perf::Local().calls[unsigned(rmgxr::perf::Bucket::Callback)]==0);
 std::cout<<"Timing disabled PASS: one callback and exact result preserved, no collection or file output when no timing path supplied\n";
}
