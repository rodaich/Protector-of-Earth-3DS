// Current runtime side, no upstream State or conflicting headers here.
#include "wire.hpp"
#include "psprecomp/runtime.hpp"
#include "psprecomp/common.hpp"
#include <cstring>
#include <bit>
#include <stdexcept>
namespace prism02 {
constexpr std::uint32_t code_begin=0x08804000u,code_end=0x088eab74u;
inline std::uint64_t native_slices{},imports{},outside{},entries{},helpers{},errors{};
bool contains(std::uint32_t address)noexcept{
 const auto c=address&0x1fffffffu;
 return !(c&3u)&&c>=code_begin&&c<code_end;
}
void copy_to(Wire&w,const psprecomp::AllegrexContext&c){
 w.gpr=c.gpr;w.hi=c.hi;w.lo=c.lo;w.pc=c.pc;w.fcr31=c.fcr31;w.ctrl=c.vfpu_ctrl;
 std::memcpy(w.fpr.data(),c.fpr.data(),sizeof(w.fpr));std::memcpy(w.vfpu.data(),c.vfpu.data(),sizeof(w.vfpu));
}
void copy_back(psprecomp::AllegrexContext&c,const Wire&w){
 c.gpr=w.gpr;c.hi=w.hi;c.lo=w.lo;c.pc=w.pc;c.fcr31=w.fcr31;c.vfpu_ctrl=w.ctrl;
 std::memcpy(c.fpr.data(),w.fpr.data(),sizeof(w.fpr));std::memcpy(c.vfpu.data(),w.vfpu.data(),sizeof(w.vfpu));
}
std::uint32_t read(void*opaque,unsigned kind,std::uint32_t a,std::uint32_t old){
 auto&m=*static_cast<psprecomp::GuestMemory*>(opaque);
 switch(kind){case 1:return m.aot_load8(a);case 2:return m.aot_load16(a);case 4:return m.aot_load32(a);case 5:return m.aot_load_word_left(a,old);case 6:return m.aot_load_word_right(a,old);}
 throw psprecomp::Error("PRISM02 invalid slow memory read kind");
}
void write(void*opaque,unsigned kind,std::uint32_t a,std::uint32_t v){
 auto&m=*static_cast<psprecomp::GuestMemory*>(opaque);
 switch(kind){case 1:m.aot_store8(a,v);return;case 2:m.aot_store16(a,v);return;case 4:m.aot_store32(a,v);return;case 5:m.aot_store_word_left(a,v);return;case 6:m.aot_store_word_right(a,v);return;}
 throw psprecomp::Error("PRISM02 invalid slow memory write kind");
}
void dispatch(psprecomp::Runtime&rt,psprecomp::AllegrexContext&ctx){
 auto&m=rt.memory();
 // Owner-only ordinary RAM fast path. Do not use direct ptr on configurations
 // requiring tracked stores or live snapshot fences; V843 known no epochs.
#if !defined(PSPRECOMP_AOT_ASSUME_NO_WRITE_WATCH) || defined(PSP_V40_MEMORY_EPOCH) || defined(PSP_V95_GE_HAZARD) || defined(PSP_V111_GE_OWNER_FENCE)
 rt.stop("PRISM02 incompatible memory observer profile");return;
#endif
#ifdef PSP_V114_SNAPSHOT_BINDING
 if(psp::v114::active){rt.stop("PRISM02 snapshot path not supported");return;}
#endif
 auto fast=m.aot_fast_view();
 if(!fast.v403_span(psprecomp::GuestMemory::kPhysicalBase,1u)||!fast.v403_span(0x09ffffffu,1u)){
  rt.stop("PRISM02 ordinary RAM observer guard rejected");return;
 }
 Wire w{};copy_to(w,ctx);w.ram=m.raw_pointer(psprecomp::GuestMemory::kPhysicalBase,m.size());w.ram_base=psprecomp::GuestMemory::kPhysicalBase;w.ram_size=m.size();w.opaque=&m;w.read=read;w.write=write;
 if(!w.ram||w.ram_size!=(32u<<20)){rt.stop("PRISM02 guest RAM layout mismatch");return;}
 struct Back{psprecomp::AllegrexContext&c;Wire&w;~Back(){copy_back(c,w);}}back{ctx,w};
 const auto o=prism02_engine_run(&w,4096);
 ++native_slices;entries+=o.direct_entries;helpers+=o.helper_steps;
 if(o.result==Result::BoundaryImport){++imports;return;}
 if(o.result==Result::Slice)return;
 if(o.result==Result::ExitOutside){++outside;return;}
 ++errors;rt.stop("PRISM02 engine exit reason="+std::to_string(unsigned(o.result))+" pc="+std::to_string(o.pc)+" fault="+std::to_string(o.fault_address)+" word="+std::to_string(o.fault_word));
}
std::string report(){
 return "slices="+std::to_string(native_slices)+" direct_entries="+std::to_string(entries)+" native_helper_steps="+std::to_string(helpers)+" import_boundaries="+std::to_string(imports)+" outside="+std::to_string(outside)+" errors="+std::to_string(errors);
}
}
