// SPDX-License-Identifier: GPL-3.0-or-later
// Adapted from psprism (Copyright (C) 2026 Anthony Hofmeister), commit 5bee4129098966a44c2122e820d2d7752cb0dcc2.
// Upstream: https://github.com/anthonyhfm/psprism ; interface and implementation changed for this research.
// Direct psprism ARM11 bridge, isolated namespace. No Refract HLE call.
// Original existing runtime is the sole import/scheduler/memory authority.
#include "wire.hpp"
#include "arm11_aot.hpp"
#include <prism_backend/runtime.hpp>
#include <algorithm>
#include <cstring>
using prism_backend::State;using prism_backend::StopReason;
namespace {
using Step=void(*)(State&,std::uint32_t);
struct FastRam{std::uintptr_t bias;std::uint32_t read_words,write_words;};
struct Range{std::uint32_t begin,end;const std::int32_t*offsets;const Step*pages;};
extern "C" const Range psprism_arm11_ranges[];
extern "C" std::uint32_t psprism_arm11_enter(std::uint32_t*,const void*,const FastRam*,std::uint32_t*);
static_assert(offsetof(State,fpr)==136&&offsetof(State,fcr31)==264&&offsetof(State,vfpu)==268&&offsetof(State,vfpu_ctrl)==780&&offsetof(State,pc)==844&&offsetof(State,scratchpad)==860&&offsetof(State,scratchpad_size)==864);
const Range* find_range(std::uint32_t pc){
 for(auto*r=psprism_arm11_ranges;r->end;++r)if(pc>=r->begin&&pc<r->end)return r;
 return nullptr;
}
void copy_in(State&s,const prism02::Wire&w){
 std::memcpy(s.gpr,w.gpr.data(),sizeof(s.gpr));std::memcpy(s.fpr,w.fpr.data(),sizeof(s.fpr));std::memcpy(s.vfpu_ctrl,w.ctrl.data(),sizeof(s.vfpu_ctrl));
 for(unsigned i=0;i<128;++i)s.vfpu[i]=w.vfpu[prism02::context_index(i)];
 s.hi=w.hi;s.lo=w.lo;s.pc=w.pc;s.fcr31=w.fcr31;
 s.memory=w.ram;s.memory_base=w.ram_base;s.memory_size=w.ram_size;
 s.bridge_opaque=w.opaque;s.bridge_read=w.read;s.bridge_write=w.write;
 s.direct_memory_access=false;
}
void copy_out(prism02::Wire&w,const State&s){
 std::memcpy(w.gpr.data(),s.gpr,sizeof(s.gpr));std::memcpy(w.fpr.data(),s.fpr,sizeof(s.fpr));std::memcpy(w.ctrl.data(),s.vfpu_ctrl,sizeof(s.vfpu_ctrl));
 for(unsigned i=0;i<128;++i)w.vfpu[prism02::context_index(i)]=s.vfpu[i];
 w.hi=s.hi;w.lo=s.lo;w.pc=s.pc;w.fcr31=s.fcr31;
}
}
namespace prism_backend::arm11 {
bool prepare_store(State&cpu,std::uint32_t pc,std::uint32_t address,unsigned bytes){
 const auto a=address&0x1fffffffu;
 for(auto*r=psprism_arm11_ranges;r->end;++r)if(a<r->end&&std::uint64_t(a)+bytes>r->begin){cpu.stop_reason=StopReason::code_write;cpu.fault_pc=pc;cpu.fault_address=address;return false;}
 if(cpu.reservation){const auto* p=mapped_address(cpu,address,bytes);const auto x=reinterpret_cast<std::uintptr_t>(p),y=reinterpret_cast<std::uintptr_t>(cpu.reservation);if(p&&x<y+4&&x+bytes>y)cpu.reservation=nullptr;}
 return true;
}
std::uint32_t load_linked(State&cpu,std::uint32_t address){
 const auto v=load32(cpu,address);cpu.reservation=cpu.stop_reason==StopReason::running?mapped_address(cpu,address,4):nullptr;return v;
}
std::uint32_t store_conditional(State&cpu,std::uint32_t pc,std::uint32_t address,std::uint32_t value){
 const auto* linked=cpu.reservation;cpu.reservation=nullptr;
 if(!prepare_store(cpu,pc,address,4))return 0;
 auto*p=mapped_address(cpu,address,4);
 if(!p||(address&3)){note_memory_fault(cpu,address);return 0;}
 if(p!=linked)return 0;store32(cpu,address,value);return cpu.stop_reason==StopReason::running;
}
}
extern "C" prism02::Outcome prism02_engine_run(prism02::Wire*wire,std::uint32_t budget){
 using R=prism02::Result;
 State cpu{};copy_in(cpu,*wire);
 struct Back{prism02::Wire&w;State&s;~Back(){copy_out(w,s);}}back{*wire,cpu};
 prism02::Outcome info{};
 auto finish=[&](R r){info.result=r;info.pc=cpu.pc;info.reason=unsigned(cpu.stop_reason);info.fault_pc=cpu.fault_pc;info.fault_address=cpu.fault_address;info.fault_word=cpu.fault_instruction;return info;};
 constexpr std::uint32_t ram_end=0x0a000000u;
 if(!cpu.memory||cpu.memory_base>=ram_end||cpu.memory_size!=ram_end-cpu.memory_base||!cpu.bridge_read||!cpu.bridge_write)return finish(R::Fault);
 std::uint32_t writable_base=cpu.memory_base;for(auto*r=psprism_arm11_ranges;r->end;++r)writable_base=std::max(writable_base,r->end);
 FastRam ram{reinterpret_cast<std::uintptr_t>(cpu.memory)-cpu.memory_base,static_cast<std::uint32_t>(cpu.memory_size/4),0};
 // No guest LL/SC in the pinned original .text. In any unanticipated
 // reservation situation, disable native writes until helper can resolve it.
 const auto writable_words=writable_base<ram_end?(ram_end-writable_base)/4:0;
 while(budget||cpu.branch_pending){
  const std::uint32_t canonical=cpu.pc&0x1fffffffu;
  const auto*range=find_range(canonical);
  if(!range)return finish(R::ExitOutside);
  if(cpu.pc&3u)return finish(R::InvalidPC);
  if(cpu.pc!=canonical)cpu.pc=canonical;
  if(!cpu.branch_pending){
   const auto*slot=range->offsets+(cpu.pc-range->begin)/4;
   const auto fragment=reinterpret_cast<const void*>(reinterpret_cast<std::uintptr_t>(slot)+*slot);
   ram.write_words=cpu.reservation?0:writable_words;
   const auto next=psprism_arm11_enter(cpu.gpr,fragment,&ram,&budget);
   ++info.direct_entries;
   if(budget)--budget;
   if(next==0x60000000u)continue;
   cpu.pc=next&0x1fffffffu;
   if(next&0x40000000u)break;
   if(next&0x20000000u)continue;
   if(next&0x80000000u)return finish(R::BoundaryImport);
   range=find_range(cpu.pc);
   if(!range)return finish(R::ExitOutside);
  }else if(budget)--budget;
  const auto step=range->pages[(cpu.pc-range->begin)/1024];
  if(!step)return finish(R::InvalidPC);
  const auto pc=cpu.pc;const bool delayed=cpu.branch_pending;const auto target=cpu.branch_target;
  cpu.branch_pending=false;cpu.pc=pc+4;step(cpu,pc);++info.helper_steps;cpu.gpr[0]=0;
  if(cpu.stop_reason==StopReason::memory_fault){cpu.pc=cpu.fault_pc=pc;}
  if(delayed&&cpu.stop_reason==StopReason::running)cpu.pc=target;
  if(cpu.stop_reason!=StopReason::running)return finish(cpu.stop_reason==StopReason::unsupported_instruction?R::Unsupported:R::Fault);
 }
 // If a slice ends before the first instruction of a delay slot, the
 // loop condition forces the slot to completion before returning.
 if(cpu.branch_pending)return finish(R::Fault);
 return finish(R::Slice);
}
