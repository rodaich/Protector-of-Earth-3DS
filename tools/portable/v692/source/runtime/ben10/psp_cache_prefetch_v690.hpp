#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <climits>
#include "psp_atrac_worker_v574.hpp"

namespace ben10::atrac_detail::v690 {
// Only one asynchronous cache read at a time. Owner-only submission and
// retirement, worker touches only its reader's FILE and private result.
// Same original packet and PCM checks remain in Reader::hit.
inline bool enabled=false;
inline v574::Worker worker;
struct Stats {
  unsigned submitted{}, ready{}, waited{}, unused{}, refused{}, failed{}, fallback{};
};
inline Stats stats;
template<class Worker,Worker& task_worker>
class PendingT {
  std::array<std::uint8_t,8581> bytes_{};
  std::FILE* f_{};
  unsigned index_{}, length_{};
  std::uint64_t offset_{};
  bool queued_{}, ok_{}, seek_{};
  std::atomic<bool> complete_{true};
  static void execute(void* opaque) noexcept {
    auto& p=*static_cast<PendingT*>(opaque);
    p.ok_=p.offset_<=LONG_MAX && (!p.seek_ || !std::fseek(p.f_,static_cast<long>(p.offset_),SEEK_SET))
       && std::fread(p.bytes_.data(),1,p.length_,p.f_)==p.length_;
    p.complete_.store(true,std::memory_order_release);
  }
public:
  PendingT()=default;PendingT(const PendingT&)=delete;PendingT& operator=(const PendingT&)=delete;
  ~PendingT(){discard();}
  [[nodiscard]] bool queued()const noexcept{return queued_;}
  bool submit(std::FILE* f, unsigned idx, std::uint64_t off, unsigned len,bool seek) noexcept {
    if(!enabled || queued_ || !f || !len || len>bytes_.size() || off>LONG_MAX)return false;
    f_=f; index_=idx; offset_=off; length_=len; seek_=seek; ok_=false;complete_.store(false,std::memory_order_relaxed);
    if(!task_worker.submit(&execute,this)){complete_.store(true,std::memory_order_relaxed);++stats.refused;return false;}
    queued_=true;++stats.submitted;return true;
  }
  // Return 0 when no lookahead existed, 1 for usable exact bytes, -1 when
  // a different or failed job was retired. Caller must force seek on -1.
  int take(unsigned idx,unsigned len,std::uint8_t* dst,int* tag=nullptr) noexcept {
    if(!queued_)return 0;
    if(complete_.load(std::memory_order_acquire))++stats.ready;
    else {++stats.waited;task_worker.wait();}
    // wait() is an acquire fence; the worker only publishes after I/O.
    if(!complete_.load(std::memory_order_acquire)){++stats.failed;queued_=false;return -1;}
    queued_=false;
    if(!ok_){++stats.failed;std::clearerr(f_);return -1;}
    if(idx!=index_||len!=length_||!dst){++stats.unused;return -1;}
    if(tag){
      if(len<389){++stats.failed;return -1;}
      std::memcpy(dst,bytes_.data(),388);*tag=bytes_[388];
      std::memcpy(dst+388,bytes_.data()+389,len-389);
    }else std::memcpy(dst,bytes_.data(),len);
    return 1;
  }
  void discard() noexcept {
    if(!queued_)return;
    if(!complete_.load(std::memory_order_acquire))task_worker.wait();
    queued_=false;++stats.unused;
  }
};
using Pending=PendingT<v574::Worker,worker>;
}
