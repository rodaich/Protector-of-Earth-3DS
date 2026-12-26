#pragma once
#include <atomic>
#include <cstdint>
#ifdef __3DS__
#include <3ds.h>
#if __has_include("ge_worker_launch.hpp")
#include "ge_worker_launch.hpp"
#else
#include "../../platform/3ds-ben10/ge_worker_launch.hpp"
#endif
#endif
namespace ben10::atrac_detail::v574 {
// One immutable posted media job. The owner alone writes guest memory and
// retires each job. Atomic release/acquire protects result publication.
// The optional New3DS core is requested using normal libctru permissions.
class Worker {
public:
 using Run=void(*)(void*)noexcept;
private:
#ifdef __3DS__
 inline static ben10::GeWorkerLaunch launch_{};
 inline static std::atomic<int> raw_{-1},ideal_{-1};
 struct Platform {
  bool create(void(*fn)(void*),void*arg,void*&handle)noexcept{
   handle=threadCreate(fn,arg,64u*1024u,0x3a,3,false);return handle!=nullptr;
  }
  std::uint64_t now_ms()noexcept{return svcGetSystemTick()/268112ULL;}
  void sleep_ms(unsigned ms)noexcept{svcSleepThread(static_cast<s64>(ms)*1000000LL);}
 };
 Thread thread_{};
 LightEvent wake_{},done_event_{};
 std::atomic<bool> request_{false},done_{true},stopping_{false};
 Run run_{};void* arg_{};
 static void entry(void*p){static_cast<Worker*>(p)->loop();}
 void loop()noexcept{
  for(;;){
   if(request_.exchange(false,std::memory_order_acq_rel)){
    run_(arg_);done_.store(true,std::memory_order_release);LightEvent_Signal(&done_event_);
   }else if(stopping_.load(std::memory_order_acquire))return;
   else LightEvent_Wait(&wake_);
  }
 }
#endif
 unsigned status_{};
public:
 Worker()=default;Worker(const Worker&)=delete;Worker&operator=(const Worker&)=delete;
 ~Worker(){shutdown();}
 bool start()noexcept{
#ifdef __3DS__
  if(status_)return status_==1;
  bool model=false;if(APT_CheckNew3DS(&model)!=0||!model){status_=4;return false;}
  LightEvent_Init(&wake_,RESET_ONESHOT);LightEvent_Init(&done_event_,RESET_ONESHOT);
  launch_.entry=&entry;launch_.arg=this;launch_.on_started=[](){
    raw_.store(svcGetProcessorID(),std::memory_order_relaxed);
    s32 id=-1;if(R_SUCCEEDED(svcGetThreadIdealProcessor(&id,CUR_THREAD_HANDLE)))ideal_.store(id,std::memory_order_relaxed);
  };
  launch_.state.store(ben10::GeWorkerLaunch::kPending);
  Platform platform;void* h=nullptr;
  auto s=ben10::start_ge_worker(platform,&launch_,h,500u);
  if(s!=ben10::GeWorkerStart::Running){status_=s==ben10::GeWorkerStart::CreateFailed?2:3;return false;}
  thread_=static_cast<Thread>(h);status_=1;return true;
#else
  status_=4;return false;
#endif
 }
 bool submit(Run fn,void*arg)noexcept{
#ifdef __3DS__
  if(!thread_||!fn||!done_.load(std::memory_order_acquire)||request_.load(std::memory_order_acquire))return false;
  run_=fn;arg_=arg;done_.store(false,std::memory_order_relaxed);
  request_.store(true,std::memory_order_release);LightEvent_Signal(&wake_);return true;
#else
  (void)fn;(void)arg;return false;
#endif
 }
 [[nodiscard]] bool done()const noexcept{
#ifdef __3DS__
  return done_.load(std::memory_order_acquire);
#else
  return true;
#endif
 }
 void wait()noexcept{
#ifdef __3DS__
  while(!done_.load(std::memory_order_acquire))LightEvent_Wait(&done_event_);
#endif
 }
 void shutdown()noexcept{
#ifdef __3DS__
  if(!thread_)return;
  wait();stopping_.store(true,std::memory_order_release);LightEvent_Signal(&wake_);
  threadJoin(thread_,U64_MAX);threadFree(thread_);thread_=nullptr;
#endif
 }
 [[nodiscard]] int raw_core()const noexcept{
#ifdef __3DS__
  return raw_.load(std::memory_order_relaxed);
#else
  return -1;
#endif
 }
 [[nodiscard]] int ideal_core()const noexcept{
#ifdef __3DS__
  return ideal_.load(std::memory_order_relaxed);
#else
  return -1;
#endif
 }
 [[nodiscard]] unsigned status()const noexcept{return status_;}
};
}
