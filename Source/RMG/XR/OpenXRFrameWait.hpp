#pragma once
#include <openxr/openxr.h>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
namespace rmgxr::frame_wait {
enum class Mode { Synchronous, AfterEnd, BeforeEnd };
inline bool OwnsSessionEvent(XrSession current,XrSession reported){return current&&current==reported;}
inline bool CanSubmitRetirement(XrSession session,bool running,bool fatal,XrResult waitResult){
 return session&&running&&!fatal&&waitResult!=XR_SESSION_LOSS_PENDING;
}
inline Mode ParseMode(const char* value){
 if(!value||!value[0]||value[1])return Mode::Synchronous;
 if(value[0]=='1')return Mode::AfterEnd;
 if(value[0]=='2')return Mode::BeforeEnd;
 return Mode::Synchronous;
}
// Phase guard: never launch before a successful current xrBeginFrame, from an
// unfinished source epoch, on an idle/no-render frame, or during termination.
inline bool ShouldPrefetchBeforeEnd(Mode mode,bool begun,bool layerAllowed,bool fresh,
                                   bool shouldRender,bool focused,bool running,bool stopping){
 return mode==Mode::BeforeEnd&&begun&&layerAllowed&&fresh&&shouldRender&&focused&&running&&!stopping;
}
// Exactly one wait operation may be queued/running/ready. No GL, begin/end,
// session management or view location is performed by the worker.
class Pipeline {
 std::mutex mutex;std::condition_variable changed;std::thread worker;
 bool stopping=false,queued=false,running=false,ready=false;
 XrSession session=XR_NULL_HANDLE;PFN_xrWaitFrame function=nullptr;
 XrFrameState state{XR_TYPE_FRAME_STATE};XrResult result=XR_ERROR_RUNTIME_FAILURE;double elapsed=0;
 void Run(){
  std::unique_lock<std::mutex>lock(mutex);
  for(;;){
   changed.wait(lock,[&]{return stopping||queued;});
   if(stopping&&!queued)break;
   // Cancel work that has not reached the runtime; successful completed waits
   // remain available for owner-thread begin/end retirement during shutdown.
   if(stopping){queued=false;changed.notify_all();break;}
   const auto call=function;const auto target=session;queued=false;running=true;lock.unlock();
   XrFrameState next{XR_TYPE_FRAME_STATE};XrFrameWaitInfo info{XR_TYPE_FRAME_WAIT_INFO};
   const auto start=std::chrono::steady_clock::now();const auto status=call(target,&info,&next);
   const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
   lock.lock();state=next;result=status;elapsed=ms;running=false;ready=true;changed.notify_all();
  }
 }
public:
 Pipeline()=default;Pipeline(const Pipeline&)=delete;Pipeline&operator=(const Pipeline&)=delete;
 ~Pipeline(){Stop();}
 bool Request(XrSession target,PFN_xrWaitFrame call){
  std::lock_guard<std::mutex>lock(mutex);
  if(!target||!call)return false;
  // A pending result belongs to its original session/runtime dispatch. Never
  // claim that a different session's request is already queued.
  if(queued||running||ready)return !stopping&&session==target&&function==call;
  if(!worker.joinable()){
   stopping=false;
   try{worker=std::thread([this]{Run();});}catch(...){return false;}
  }
  if(stopping)return false;
  session=target;function=call;queued=true;changed.notify_all();return true;
 }
 bool Take(XrFrameState&out,XrResult&status,double&ms,bool block,bool*readyBeforeBlock=nullptr){
  std::unique_lock<std::mutex>lock(mutex);
  if(readyBeforeBlock)*readyBeforeBlock=ready;
  if(block)changed.wait(lock,[&]{return ready||(!queued&&!running);});
  if(!ready)return false;
  out=state;status=result;ms=elapsed;ready=false;return true;
 }
 void Stop(){
  {std::lock_guard<std::mutex>lock(mutex);stopping=true;changed.notify_all();}
  if(worker.joinable())worker.join();
 }
};
} // namespace rmgxr::frame_wait
