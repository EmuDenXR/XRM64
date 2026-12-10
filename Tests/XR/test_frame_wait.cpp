#include "OpenXRFrameWait.hpp"
#include <atomic>
#include <cassert>
#include <iostream>
using Pipeline=rmgxr::frame_wait::Pipeline;
std::mutex gateMutex;std::condition_variable gateChanged;
bool entered=false,releaseWait=false;std::atomic<unsigned>calls{0};std::thread::id caller;
XrResult XRAPI_CALL Wait(XrSession,const XrFrameWaitInfo*,XrFrameState*out){
 std::unique_lock<std::mutex>lock(gateMutex);caller=std::this_thread::get_id();entered=true;++calls;gateChanged.notify_all();gateChanged.wait(lock,[]{return releaseWait;});out->predictedDisplayTime=1234;out->shouldRender=XR_TRUE;return XR_SUCCESS;
}
int main(){
 Pipeline pipeline;const auto session=reinterpret_cast<XrSession>(1);const auto mainThread=std::this_thread::get_id();
 assert(pipeline.Request(session,Wait));
 {std::unique_lock<std::mutex>lock(gateMutex);assert(gateChanged.wait_for(lock,std::chrono::seconds(2),[]{return entered;}));assert(caller!=mainThread);}
 XrFrameState state{XR_TYPE_FRAME_STATE};XrResult result;double ms=0;assert(!pipeline.Take(state,result,ms,false));
 for(unsigned tick=0;tick<10000;++tick)assert(pipeline.Request(session,Wait));assert(calls==1); // emulation can progress while one wait is pending
 {std::lock_guard<std::mutex>lock(gateMutex);releaseWait=true;gateChanged.notify_all();}
 assert(pipeline.Take(state,result,ms,true)&&result==XR_SUCCESS&&state.predictedDisplayTime==1234&&state.shouldRender&&ms>=0);
 assert(!pipeline.Take(state,result,ms,false));pipeline.Stop();
 assert(pipeline.Request(session,Wait));assert(pipeline.Take(state,result,ms,true));pipeline.Stop();assert(calls==2);
 // A completed but unconsumed wait survives Stop for owner-thread retirement.
 assert(pipeline.Request(session,Wait));
 while(calls<3)std::this_thread::yield();pipeline.Stop();assert(pipeline.Take(state,result,ms,false));assert(!pipeline.Take(state,result,ms,false));
 assert(!pipeline.Request(XR_NULL_HANDLE,Wait));
 const auto failure=+[](XrSession,const XrFrameWaitInfo*,XrFrameState*)->XrResult{return XR_ERROR_RUNTIME_FAILURE;};
 assert(pipeline.Request(session,failure));assert(pipeline.Take(state,result,ms,true)&&result==XR_ERROR_RUNTIME_FAILURE);pipeline.Stop();
 std::cout<<"Frame wait pipeline PASS: separate worker,10000 progress steps/single wait, nonblocking readiness, exact state/result, no duplicate take, stop/restart and pending retirement\n";
}
