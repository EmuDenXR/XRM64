#include "RMGXRPerfTiming.h"
#include <cassert>
#include <iostream>
#include <vector>
using namespace rmgxr::perf;
std::vector<std::string>lines;
void Sink(const std::string&s){lines.push_back(s);}
int main(){
 _putenv_s("RMG_XR_PERF_LOG","");assert(!Active());ConfigureAuto(Sink);
 unsigned callbacks=0,sampled=0;
 for(unsigned frame=0;frame<5000;++frame){
  if(Active()){++sampled;Auto().combinedRestores=11;Auto().separateRestores=7;}
  FrameScope present("plugin",Bucket::Publish);
  for(unsigned draw=0;draw<7;++draw){Scope dispatch(Bucket::Dispatch);const int result=Measure(Bucket::Callback,[&]{++callbacks;return 9;});assert(result==9);}
 }
 assert(callbacks==35000&&sampled==64&&lines.size()==64&&!Active());
 assert(lines.front().find("sample=1 publish=61")!=std::string::npos);
 assert(lines.back().find("sample=64 publish=3904")!=std::string::npos);
 for(const auto&s:lines)assert(s.find("fbo_combined=11 fbo_separate=7")!=std::string::npos&&s.find("dispatch_calls=7")!=std::string::npos&&s.find("callback_calls=7")!=std::string::npos&&s.find("publish_calls=1")!=std::string::npos);
 ConfigureAuto(nullptr);assert(!Active()&&Auto().reports==0&&!Auto().sink);
 ConfigureAuto(Sink);for(unsigned i=0;i<61;++i)Report("plugin");assert(Active());
 ConfigureAuto(nullptr);assert(!Active());
 // A failed observer must neither escape nor leave timing permanently on.
 ConfigureAuto(+[](const std::string&){throw 1;});for(unsigned i=0;i<62;++i)Report("plugin");assert(Auto().reports==1&&!Active());ConfigureAuto(nullptr);
 std::cout<<"Automatic frame cost PASS: 1/61 frames,64-report cap,35000 exact callbacks/results, nested counts, disable/restart/observer exception guards; no file output\n";
}
