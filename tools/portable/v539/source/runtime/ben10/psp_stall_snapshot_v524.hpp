#pragma once
#include "p3p3ds/hle/threadman.hpp"
#include <cstdio>
#include <algorithm>
#include <cstdint>
namespace psp::v524 {
// Read-only scheduler state from the guest owner on a confirmed stall. No
// guest memory edits, no wakeups, no timing adjustments. Bounded text logs.
template<class Report>
void snapshot(const p3p3ds::hle::ThreadManager& tm,const psprecomp::AllegrexContext& active,std::uint64_t vb,Report&& report){
 using namespace p3p3ds::hle;
 char out[512];const auto current=tm.current_thread_id();
 std::snprintf(out,sizeof(out),"vblank=%llu now_us=%llu active=%d threads=%u ready=%u idle_advances=%llu recent_events=%llu",(unsigned long long)vb,(unsigned long long)tm.now(),current,(unsigned)tm.thread_count(),(unsigned)tm.diagnostic_ready524(),(unsigned long long)tm.idle_advances(),(unsigned long long)tm.diagnostic_event_total524());report("v524-stall-scheduler",out);
 unsigned n=0;
 for(const auto& [uid,t]:tm.diagnostic_threads524()){
  if(n++>=64)break;
  const auto& ctx=uid==current?active:t.context;const auto& w=t.wait;
  char name[41]{};for(unsigned i=0;i<t.name.size()&&i<40;++i){const auto c=static_cast<unsigned char>(t.name[i]);name[i]=c>=32&&c<127?static_cast<char>(c):'?';}
  std::snprintf(out,sizeof(out),"vblank=%llu uid=%d name=%s state=%u priority=%d entry=%08lX pc=%08lX ra=%08lX wait=%u object=%d deadline=%llu argA=%08lX argB=%08lX argC=%08lX retry=%u wakeups=%d suspended=%u exit=%d",(unsigned long long)vb,uid,name,(unsigned)t.status,t.current_priority,(unsigned long)t.entry_pc,(unsigned long)ctx.pc,(unsigned long)ctx.gpr[31],(unsigned)w.type,w.object,(unsigned long long)w.deadline,(unsigned long)w.a,(unsigned long)w.b,(unsigned long)w.c,(unsigned)w.retry,t.wakeup_count,(unsigned)t.suspended,t.exit_status);report("v524-stall-thread",out);
  if(w.type==WaitType::Sema){if(const auto* s=tm.get_sema(w.object)){std::snprintf(out,sizeof(out),"uid=%d object=%d sema_count=%d max=%d waiters=%u",uid,w.object,s->count,s->max,(unsigned)s->waiters.size());report("v524-stall-object",out);}}
  else if(w.type==WaitType::EventFlag){if(const auto* s=tm.get_event_flag(w.object)){std::snprintf(out,sizeof(out),"uid=%d object=%d event_bits=%08lX waiters=%u",uid,w.object,(unsigned long)s->bits,(unsigned)s->waiters.size());report("v524-stall-object",out);}}
  else if(w.type==WaitType::Mutex){if(const auto* s=tm.get_mutex(w.object)){std::snprintf(out,sizeof(out),"uid=%d object=%d mutex_owner=%d count=%d waiters=%u",uid,w.object,s->owner,s->count,(unsigned)s->waiters.size());report("v524-stall-object",out);}}
  else if(w.type==WaitType::ThreadEnd){if(const auto* s=tm.get_thread(w.object)){std::snprintf(out,sizeof(out),"uid=%d object=%d target_state=%u target_exit=%d",uid,w.object,(unsigned)s->status,s->exit_status);report("v524-stall-object",out);}}
 }
 const auto total=tm.diagnostic_event_total524();const auto* ring=tm.diagnostic_events524();if(!ring)return;
 const auto first=total>24?total-24:0;
 for(auto i=first;i<total;++i){const auto&e=(*ring)[i%ring->size()];std::snprintf(out,sizeof(out),"seq=%llu now_us=%llu kind=%u uid=%d pc=%08lX ra=%08lX wait=%u object=%d a=%08lX b=%08lX c=%08lX deadline=%llu result=%d",(unsigned long long)i,(unsigned long long)e.now,e.kind,e.uid,(unsigned long)e.pc,(unsigned long)e.ra,(unsigned)e.wait.type,e.wait.object,(unsigned long)e.wait.a,(unsigned long)e.wait.b,(unsigned long)e.wait.c,(unsigned long long)e.wait.deadline,e.result);report("v524-stall-event",out);}
}
}
