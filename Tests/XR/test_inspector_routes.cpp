#include "RMGXRInspectorDiagnostics.h"
#include <cassert>
#include <iostream>
#include <thread>
#include <vector>
using namespace rmgxr::inspector;
void collect(void*owner,const RouteOutcome&o){static_cast<std::vector<RouteOutcome>*>(owner)->push_back(o);}
int main(){
 unsigned checks=0,draws=0,queries=0;std::vector<RouteOutcome> results;
 auto callback=[&]{++draws;};auto target=[&]{++queries;return Pass::LeftEye;};
 {RouteScope off;ObserveDraw(callback,target);assert(!CurrentRoute());++checks;}
 assert(draws==1&&queries==0&&results.empty());++checks;
 ArmRoute(&results,collect,12,7);
 {RouteScope active;active.TriangleEvidence("PresentationIconUi");RouteReason(Reason::StereoCallbacks);std::array<float,16>m{};m[0]=2;m[15]=1;RouteCamera(0,true,m,99,1234);ObserveDraw(callback,target);ObserveDraw(callback,[&]{return Pass::RightEye;});ObserveDraw(callback,[&]{return Pass::Source;});}
 assert(RouteJson(results[0]).find("\"triangle_evidence_family\":\"PresentationIconUi\"")!=std::string::npos);
 assert(results.size()==1&&results[0].draw==7&&results[0].frame==12);++checks;
 assert(results[0].camera&&(*results[0].camera)[0].present&&(*results[0].camera)[0].enabled&&(*results[0].camera)[0].matrix[0]==2&&(*results[0].camera)[0].serial==99&&(*results[0].camera)[0].color==1234&&!(*results[0].camera)[1].present);
 assert(RouteJson(results[0]).find("cpu-upload-intent")!=std::string::npos);
 assert(RouteJson(results[0]).find("\"gpu_pixel_visibility\":null")!=std::string::npos);checks+=3;
 assert(results[0].calls[unsigned(Pass::LeftEye)]==1&&results[0].calls[unsigned(Pass::RightEye)]==1&&results[0].calls[0]==1);++checks;
 assert(draws==4&&queries==1&&!CurrentRoute());++checks;
 // Nested drawers retain distinct tokens and restore their parent's scope.
 ArmRoute(&results,collect,13,8);
 {RouteScope parent;ObserveDraw(callback,[&]{return Pass::Hud;});ArmRoute(&results,collect,13,9);
  {RouteScope child;RouteReason(Reason::HunterSkip);}
  ObserveDraw(callback,[&]{return Pass::Source;});RouteCover(0,Cover::Extended);RouteCover(1,Cover::InvalidDomain);
 }
 assert(results.size()==3&&results[1].draw==9&&results[2].draw==8);++checks;
 assert((results[1].calls==std::array<std::uint32_t,5>{}));++checks;
 assert(results[2].calls[3]==1&&results[2].calls[0]==1);++checks;
 assert(results[2].cover[0]==Cover::Extended&&results[2].cover[1]==Cover::InvalidDomain);++checks;
 assert(RouteJson(results[2])==RouteJson(results[2]));++checks;
 assert(RouteJson(results[1]).find("hunter-skip")!=std::string::npos);++checks;
 assert(MatchTarget(0,0,0,0,0)==Pass::Source);++checks;
 for(unsigned source:{0U,44U}){
  assert(MatchTarget(11,source,11,22,33)==Pass::LeftEye);assert(MatchTarget(22,source,11,22,33)==Pass::RightEye);
  assert(MatchTarget(33,source,11,22,33)==Pass::Hud);assert(MatchTarget(source,source,11,22,33)==Pass::Source);
  assert(MatchTarget(99,source,11,22,33)==Pass::Other);checks+=5;
 }
 ArmRoute(&results,collect,14,10);CancelRoute();{RouteScope cancelled;ObserveDraw(callback,target);}assert(results.size()==3&&queries==1);++checks;
 // A recording ticket must never leak from the caller thread to the GL thread.
 ArmRoute(&results,collect,15,11);std::thread worker([&]{RouteScope unrelated;ObserveDraw(callback,[&]{++queries;return Pass::Other;});});worker.join();
 assert(results.size()==3&&queries==1);++checks;
 {RouteScope main;RouteReason(Reason::CopyResolve);}assert(results.back().draw==11&&results.back().calls[0]==0);++checks;
 ArmRoute(&results,collect,16,12);{RouteScope marked;RouteReason(Reason::CoordinateBank);}assert(RouteJson(results.back()).find("coordinate-bank-normalized")!=std::string::npos);assert((results.back().calls==std::array<std::uint32_t,5>{}));checks+=2;
 std::cout<<checks<<" inspector route checks PASS: no off-state queries or extra draws; exact callback counts, nested scopes/tokens, skip/cancel, thread isolation, framebuffer identity and reason serialization\n";
}
