#pragma once
#include <3ds.h>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <new>
#include <memory>
#include <string_view>
#include "psp_source_mesh_bank_v1132.hpp"
#include "psp_mesh_stream_request_v1137.hpp"
namespace psp::v1137 {
class Worker{
 Thread thread_{};LightEvent event_{};LightLock lock_{};std::atomic<bool> running_{false};
 bool transferring_{};std::unique_ptr<psp::v1132::Bank> pending_;std::uint32_t pending_code_{},pending_request_{};std::size_t budget_{};unsigned mode_{};char boot_[65]{};
 std::atomic<unsigned> requests_{},loaded_{},refused_{},stale_{},commits_{};unsigned last_{};psp::v1132::Stats previous_{};
 static void entry(void*p){static_cast<Worker*>(p)->loop();}
 static inline Worker*self_{};
 static void wake()noexcept{if(self_)LightEvent_Signal(&self_->event_);}
 void loop()noexcept{
  std::uint32_t seen=0;
  while(running_.load(std::memory_order_acquire)){
   const auto req=mail.load(std::memory_order_acquire);
   if(req==seen){LightEvent_Wait(&event_);continue;}
   // The GPU owner may be moving a pending bank into the active slot.
   // Do not start another allocation until that transfer has released the old bank.
   LightLock_Lock(&lock_);if(transferring_){LightLock_Unlock(&lock_);LightEvent_Wait(&event_);continue;}
   seen=req;const auto c=req&0x3ffu;if(!c||c>100u){LightLock_Unlock(&lock_);continue;}++requests_;
   auto discard=std::move(pending_);pending_code_=pending_request_=0;LightLock_Unlock(&lock_);discard.reset();
   char path[160];const int len=std::snprintf(path,sizeof(path),"sdmc:/3ds/psp-iso/source-mesh-shards/%02u_01.resident.0.mesh.bin",c-1u);
   if(len<=0||std::size_t(len)>=sizeof(path)){++refused_;continue;}
   std::unique_ptr<psp::v1132::Bank> next(new(std::nothrow)psp::v1132::Bank);
   if(!next||!next->load(path,std::string_view(boot_,64),budget_)){++refused_;continue;}
   next->mode=mode_;
   if(!running_.load(std::memory_order_acquire)||mail.load(std::memory_order_acquire)!=req){++stale_;continue;}
   LightLock_Lock(&lock_);pending_=std::move(next);pending_code_=c;pending_request_=req;LightLock_Unlock(&lock_);++loaded_;
  }
 }
 public:
 bool start(std::string_view boot,std::size_t each,unsigned mode)noexcept{
  if(thread_||boot.size()!=64||each<psp::v1132::Header||each>1024u*1024u||mode<1||mode>5)return false;
  std::memcpy(boot_,boot.data(),64);boot_[64]='\0';budget_=each;mode_=mode;LightEvent_Init(&event_,RESET_ONESHOT);LightLock_Init(&lock_);mail.store(0);running_.store(true);
  self_=this;signal=&wake;thread_=threadCreate(entry,this,48u*1024u,0x3c,3,false);if(!thread_){running_.store(false);signal=nullptr;self_=nullptr;return false;}
  enabled.store(true,std::memory_order_release);return true;
 }
 bool active()const noexcept{return thread_!=nullptr;}
 std::unique_ptr<psp::v1132::Bank> take()noexcept{
  if(!thread_)return{};LightLock_Lock(&lock_);auto p=std::move(pending_);if(p)transferring_=true;auto c=pending_code_;auto req=pending_request_;pending_code_=pending_request_=0;LightLock_Unlock(&lock_);if(p&&mail.load(std::memory_order_acquire)!=req){++stale_;p.reset();finish_transfer();}if(p){++commits_;last_=c;}return p;
 }
 void finish_transfer()noexcept{LightLock_Lock(&lock_);transferring_=false;LightLock_Unlock(&lock_);LightEvent_Signal(&event_);}
 void account(const psp::v1132::Bank&b)noexcept{const auto&s=b.stats();previous_.queries+=s.queries;previous_.hits+=s.hits;previous_.misses+=s.misses;previous_.audits+=s.audits;previous_.mismatch+=s.mismatch;previous_.resident_draws+=s.resident_draws;previous_.resident_bytes_avoided+=s.resident_bytes_avoided;previous_.heavy_resident_draws+=s.heavy_resident_draws;previous_.heavy_resident_bytes+=s.heavy_resident_bytes;}
 void stop()noexcept{
  if(!thread_)return;enabled.store(false,std::memory_order_release);running_.store(false,std::memory_order_release);LightEvent_Signal(&event_);threadJoin(thread_,U64_MAX);threadFree(thread_);thread_=nullptr;signal=nullptr;self_=nullptr;pending_.reset();
 }
 void report(FILE*f,const psp::v1132::Bank&b)const noexcept{const auto&s=b.stats();if(f)std::fprintf(f,"V1137 requests=%u loaded=%u refused=%u stale=%u commits=%u active_group=%u budget=%zu queries=%llu hits=%llu audits=%llu mismatch=%llu resident_draws=%llu resident_bytes_avoided=%llu\n",requests_.load(),loaded_.load(),refused_.load(),stale_.load(),commits_.load(),last_?last_-1u:0u,budget_,(unsigned long long)(previous_.queries+s.queries),(unsigned long long)(previous_.hits+s.hits),(unsigned long long)(previous_.audits+s.audits),(unsigned long long)(previous_.mismatch+s.mismatch),(unsigned long long)(previous_.resident_draws+s.resident_draws),(unsigned long long)(previous_.resident_bytes_avoided+s.resident_bytes_avoided));}
 ~Worker(){stop();}
};
inline Worker stream;
}
