# V41: exact register-only GE fast path, CLUT bulk load, const read-only mappings
# and sampled elapsed-time AOT profile. V40 core patch is applied first.
function(v41_core_replace var old new)
  string(FIND "${${var}}" "${old}" pos)
  if(pos EQUAL -1)
    message(FATAL_ERROR "V41 core patch drift: ${old}")
  endif()
  string(REPLACE "${old}" "${new}" result "${${var}}")
  set(${var} "${result}" PARENT_SCOPE)
endfunction()
set(_ge "${BEN10_P3P3DS_ROOT}/core/src/hle/ge.cpp")
set(_geo "${BEN10_P3P3DS_ROOT}/core/src/ge/geometry.cpp")
set(_runtime "${BEN10_P3P3DS_ROOT}/recomp/PSPRecomp/src/runtime.cpp")
file(READ "${_ge}" _g)
file(READ "${_geo}" _geo_src)
file(READ "${_runtime}" _r)
if(NOT _g MATCHES "v41_plain")
v41_core_replace(_g [=[#include "p3p3ds/profile.hpp"]=] [=[#include "p3p3ds/profile.hpp"
#ifdef PSP_GE_V41
#include "psp_hot_v41.hpp"
#include <bit>
#endif]=])
v41_core_replace(_g [=[void GeManager::pump(psprecomp::Runtime &rt) {]=] [=[void GeManager::pump(psprecomp::Runtime &rt) {
#ifdef PSP_GE_V41
    psp::v41::GeScope v41_scope;
#endif]=])
v41_core_replace(_g [=[++v40_profile.ge_commands;]=] [=[++v40_profile.ge_commands;
#ifdef PSP_GE_V41
            // These opcodes only change register storage. Keep the exact
            // V34 state-version rule; never jump across PRIM, CLUT, matrices,
            // transfer, stall, callbacks, or any control instruction.
            const bool v41_plain=psp::v41::plain_register(op);
            if(v41_plain) {
                const auto arg=word&0xFFFFFFu;
                if(regs_.reg[op]!=arg)++regs_.state_version;
                regs_.reg[op]=arg;state_.registers[op]=arg;
                l.pc+=4;l.list_offset=state_.offset;l.previous=op;
                ++v41_scope.plain;
                continue;
            }
#endif]=])
v41_core_replace(_g [=[for(std::uint32_t i=0;i<bytes;i+=4) if(mem.contains(address+i,4)) regs_.clut[i/4]=mem.load32(address+i);]=] [=[
#ifdef PSP_GE_V41
        // The original word loop clears unmapped words. Bulk copy only
        // when the complete range is contiguous and host is little endian.
        const auto* v41_palette=bytes?static_cast<const psprecomp::GuestMemory&>(mem).raw_pointer(address,bytes):nullptr;
        if(v41_palette && std::endian::native==std::endian::little) {
            std::memcpy(regs_.clut.data(),v41_palette,bytes);
            ++psp::v41::profile.clut_bulk;
        } else {
            for(std::uint32_t i=0;i<bytes;i+=4) if(mem.contains(address+i,4)) regs_.clut[i/4]=mem.load32(address+i);
        }
#else
        for(std::uint32_t i=0;i<bytes;i+=4) if(mem.contains(address+i,4)) regs_.clut[i/4]=mem.load32(address+i);
#endif]=])
  file(WRITE "${_ge}" "${_g}")
endif()
if(NOT _g MATCHES "v45_plain_run")
v41_core_replace(_g [=[                ++v41_scope.plain;
                continue;]=] [=[                ++v41_scope.plain;
#ifdef PSP_GE_V45
                // Same plain-register semantics; no speculative execution across
                // a list stall, callback, PRIM, CLUT, jump, or command budget.
                if(std::endian::native==std::endian::little && l.pc<=0xffffff7fu && budget) {
                    std::uint32_t words=static_cast<std::uint32_t>(std::min<std::uint64_t>(32u,budget));
                    if(l.stall_address>=l.pc && l.stall_address-l.pc<words*4u && !(l.stall_address&3u))
                        words=(l.stall_address-l.pc)/4u;
                    const auto* bytes=words?static_cast<const psprecomp::GuestMemory&>(mem).raw_pointer(l.pc,words*4u):nullptr;
                    if(bytes) {
                        std::uint32_t previous=op;
                        const auto consumed=psp::v41::v45_plain_run(bytes,words,[&](std::uint32_t code,std::uint32_t arg){
                            if(regs_.reg[code]!=arg)++regs_.state_version;
                            regs_.reg[code]=arg;state_.registers[code]=arg;previous=code;
                        });
                        if(consumed){
                            l.pc+=consumed*4u;l.previous=previous;l.list_offset=state_.offset;
                            l.commands+=consumed;v40_profile.ge_commands+=consumed;budget-=consumed;
                            v41_scope.plain+=consumed;psp::v41::profile.v45_bulk_commands+=consumed;
                        }
                    }
                }
#endif
                continue;]=])
  file(WRITE "${_ge}" "${_g}")
endif()
if(NOT _g MATCHES "v42_same_palette")
v41_core_replace(_g [=[        regs_.clut.fill(0); regs_.clut_words=bytes/4u;]=] [=[#ifdef PSP_GE_V42
        // The previous CLUT tail is already zeroed. Exact equality of the
        // complete mapped little-endian palette preserves its prior hash.
        const auto* v42_palette=bytes?static_cast<const psprecomp::GuestMemory&>(mem).raw_pointer(address,bytes):nullptr;
        const bool v42_same_palette=v42_palette && std::endian::native==std::endian::little &&
            regs_.clut_words==bytes/4u && std::memcmp(regs_.clut.data(),v42_palette,bytes)==0;
        if(v42_same_palette){++psp::v41::profile.clut_reuse;break;}
#endif
        regs_.clut.fill(0); regs_.clut_words=bytes/4u;]=])
  file(WRITE "${_ge}" "${_g}")
endif()
if(NOT _geo_src MATCHES "V41 const read")
v41_core_replace(_geo_src [=[memory.raw_pointer(]=] [=[static_cast<const psprecomp::GuestMemory&>(memory).raw_pointer(]=])
  string(PREPEND _geo_src "// V41 const read mappings: all six uses only read vertex/index/texture bytes.\n")
  file(WRITE "${_geo}" "${_geo_src}")
endif()
if(NOT _r MATCHES "v41_timed")
v41_core_replace(_r [=[#include "psprecomp/common.hpp"]=] [=[#include "psprecomp/common.hpp"
#ifdef PSP_GE_V41
#include "psp_hot_v41.hpp"
#endif]=])
v41_core_replace(_r [=[                function(*this, cpu_);]=] [=[#ifdef PSP_GE_V41
                const bool v41_timed=psp::v41::profile.sample();
                const auto v41_start=v41_timed?psp::v41::now():0u;
#endif
                function(*this, cpu_);
#ifdef PSP_GE_V41
                if(v41_timed)psp::v41::profile.note(before,psp::v41::now()-v41_start);
#endif]=])
  file(WRITE "${_runtime}" "${_r}")
endif()
