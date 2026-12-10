#include "RMGXRInspectorDiagnostics.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace rmgxr::inspector;
int main(){
 unsigned checks=0;
 for(bool skip:{false,true})for(bool selected:{false,true})for(bool isolate:{false,true})for(bool hideSelected:{false,true}){
  assert(!Hide(false,skip,selected,isolate,hideSelected));++checks;
  assert(Hide(true,skip,selected,isolate,hideSelected)==
   (skip||(isolate&&!selected)||(hideSelected&&selected)));++checks;
 }
 // Capturing is passive: no records when disabled, empty frames are explicit.
 FrameTrace trace;trace.Add("{}");assert(trace.Finish().empty());++checks;
 trace.Begin(7);auto empty=trace.Finish();assert(empty.find("\"recorded\":0")!=std::string::npos);++checks;
 trace.Begin(7);trace.Add("{\"draw\":0}");trace.Add("{\"draw\":1}");auto first=trace.Finish();
 trace.Begin(7);trace.Add("{\"draw\":0}");trace.Add("{\"draw\":1}");assert(first==trace.Finish());++checks;
 assert(first.find("\"draw\":0")<first.find("\"draw\":1"));++checks;
 // A detailed frame beyond the former 4 MiB budget must remain complete.
 FrameTrace detailed;detailed.Begin(2);const std::string record(2600,' ');
 for(unsigned i=0;i<4000;++i)detailed.Add(record,i%2==0);
 const auto complete=detailed.Finish();assert(complete.size()>4U*1024U*1024U&&complete.size()<16U*1024U*1024U);
 assert(complete.find("\"recorded\":4000")!=std::string::npos&&complete.find("\"truncated\":false")!=std::string::npos);++checks;
 FrameTrace cappedDefault;cappedDefault.Begin(3);for(unsigned i=0;i<8000;++i)cappedDefault.Add(record);
 const auto bounded=cappedDefault.Finish();assert(bounded.size()<=16U*1024U*1024U&&bounded.find("\"truncated\":true")!=std::string::npos);++checks;
 FrameTrace limited(1024,2);limited.Begin(1);for(int i=0;i<10;++i)limited.Add("{}");
 // A dense early world must leave room for the late radar marker and its
 // outcome, without growing the hard trace limit or pretending completeness.
 FrameTrace tail(4096,100);tail.Begin(4);for(unsigned i=0;i<30;++i)tail.Add(std::string(180,' '));
 tail.Add("{\"draw\":9000,\"primitive\":\"texrect\"}",true,true);
 tail.Add("{\"draw\":9000,\"kind\":\"route-outcome\"}",false,true);
 const auto late=tail.Finish();assert(late.size()<=4096&&late.find("\"truncated\":true")!=std::string::npos&&late.find("\"draw\":9000,\"primitive\"")<late.find("\"draw\":9000,\"kind\""));++checks;
 auto capped=limited.Finish();assert(capped.find("\"dropped\":8")!=std::string::npos&&capped.size()<=1024);++checks;
 FrameTrace byteBound(1024,1000);byteBound.Begin(1);for(int i=0;i<100;++i)byteBound.Add(std::string(100,' ')+"{}");
 assert(byteBound.Finish().size()<=1024);++checks;
 trace.Begin(8);trace.Add("{}");trace.Cancel();assert(trace.Finish().empty()&&!trace.Active());++checks;
 // Display-only cycles must not consume a source-frame request. The saved
 // trace must contain exactly one complete source frame, not accumulated rows.
 SourceFrameSearch search;
 for(unsigned frame=1;frame<=3;++frame){trace.Begin(frame);trace.Add("{\"copy\":true}");assert(search.Retry(trace.HasSourceDraws()));trace.Cancel();++checks;}
 trace.Begin(4);trace.Add("{\"draw\":0}",true);trace.Add("{\"kind\":\"route-outcome\"}");
 assert(!search.Retry(trace.HasSourceDraws())&&search.Skipped()==3);++checks;
 auto source=trace.Finish();assert(source.find("\"frame\":4")!=std::string::npos&&source.find("\"recorded\":2")!=std::string::npos&&source.find("\"copy\"")==std::string::npos);++checks;
 search.Reset();trace.Begin(5);assert(!trace.HasSourceDraws());
 for(unsigned frame=0;frame<120;++frame){assert(search.Retry(false));++checks;}
 assert(!search.Retry(false)&&search.Skipped()==120);++checks;
 trace.Cancel();search.Reset();trace.Begin(6);trace.Add("{}",true);assert(!search.Retry(trace.HasSourceDraws()));++checks;
 FrameTrace full(1024,1);full.Begin(1);full.Add("{}");full.Add("{}",true);assert(!full.HasSourceDraws());++checks;
 CaptureBurst burst;assert(!burst.Active()&&!burst.Accept(10));burst.Arm(100);assert(burst.Remaining()==64);
 for(unsigned i=0;i<64;++i){assert(burst.Active()&&burst.Accept(1024));}assert(!burst.Active()&&burst.Bytes()==65536);++checks;
 burst.Arm(3);assert(burst.Accept(CaptureBurst::Budget-1));assert(!burst.Accept(2)&&!burst.Active()&&burst.Bytes()==CaptureBurst::Budget-1);++checks;
 burst.Arm(2);assert(burst.Bytes()==0&&burst.Accept(0)&&burst.Active());assert(burst.Accept(0)&&!burst.Active());++checks;
 burst.Arm(64);burst.Reset();assert(!burst.Active()&&burst.Bytes()==0);++checks;
 ReadyCaptureGate autoGate;
 for(unsigned i=0;i<120;++i){assert(!autoGate.Observe(false,true,true));assert(!autoGate.Observe(true,true,false));}++checks;
 for(unsigned i=0;i<59;++i)assert(!autoGate.Observe(true,true,true));assert(autoGate.Observe(true,true,true));
 for(unsigned i=0;i<120;++i)assert(!autoGate.Observe(true,true,true));++checks;
 autoGate.Reset();autoGate.Cancel();for(unsigned i=0;i<120;++i)assert(!autoGate.Observe(true,true,true));++checks;
 ReadyCaptureGate splitGate;
 for(unsigned i=0;i<60;++i){assert(!splitGate.ObserveSplit(false,true,true,true));assert(!splitGate.ObserveSplit(true,false,true,true));assert(!splitGate.ObserveSplit(true,true,false,false));}++checks;
 for(unsigned i=0;i<59;++i)assert(!splitGate.ObserveSplit(true,true,true,true));
 assert(!splitGate.ObserveSplit(true,true,true,false));assert(!splitGate.ObserveSplit(true,true,true,true));
 for(unsigned i=0;i<120;++i)assert(!splitGate.ObserveSplit(true,true,false,false));
 assert(splitGate.ObserveSplit(true,true,true,false));assert(!splitGate.ObserveSplit(true,true,true,false));++checks;
 splitGate.Reset();splitGate.Cancel();for(unsigned i=0;i<120;++i)assert(!splitGate.ObserveSplit(true,true,true,true));++checks;
 std::ostringstream json;float values[]={1.f,std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity()};Array(json,values,3);assert(json.str()=="[1,null,null]");++checks;
 std::cout<<checks<<" inspector checks PASS: disabled overrides inert; skip/blink/isolate policy; deterministic ordered metadata; empty/cancelled frames; count/byte bounds and nonfinite JSON\n";
}
