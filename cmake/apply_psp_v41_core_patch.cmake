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
#ifdef PSP_GE_V53
            if(op<=2u || op==0x10u || op==0x13u || op==0x14u){
                const auto a=word&0xffffffu;
                regs_.reg[op]=a;state_.registers[op]=a;
                if(op==1)state_.vertex=state_.relative(a);
                else if(op==2)state_.index=state_.relative(a);
                else if(op==0x13u)state_.offset=a<<8;
                else if(op==0x14u)state_.offset=l.pc;
                l.pc+=4;l.list_offset=state_.offset;l.previous=op;
                ++psp::v53::addresses;continue;
            }
#endif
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
#ifdef PSP_GE_V54
                        unsigned at54=l.pc,addr54=0;
#endif
                        const auto consumed=psp::v41::v45_plain_run(bytes,words,[&](std::uint32_t code,std::uint32_t arg){
#ifdef PSP_GE_V54
                            const auto pc54=at54;at54+=4;
                            if(psp::v41::address54(code)){
                                regs_.reg[code]=arg;state_.registers[code]=arg;previous=code;
                                if(code==1)state_.vertex=state_.relative(arg);
                                else if(code==2)state_.index=state_.relative(arg);
                                else if(code==0x13u)state_.offset=arg<<8;
                                else if(code==0x14u)state_.offset=pc54;
                                ++addr54;return;
                            }
#endif
                            if(regs_.reg[code]!=arg)++regs_.state_version;
                            regs_.reg[code]=arg;state_.registers[code]=arg;previous=code;
                        });
                        if(consumed){
                            l.pc+=consumed*4u;l.previous=previous;l.list_offset=state_.offset;
                            l.commands+=consumed;v40_profile.ge_commands+=consumed;budget-=consumed;
#ifdef PSP_GE_V54
                            psp::v41::mixed_addresses+=addr54;psp::v53::addresses+=addr54;
                            v41_scope.plain+=consumed-addr54;
#else
                            v41_scope.plain+=consumed;
#endif
                            psp::v41::profile.v45_bulk_commands+=consumed;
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

if(NOT _g MATCHES "v46_matrix")
v41_core_replace(_g [=[        const auto layout=ge::vertex_layout(regs_.reg[0x12]);
        if(layout.index_format)]=] [=[#ifdef PSP_GE_V46
        // Keep all fields for downstream instrumentation and address advancement.
        // Immutable by VTYPE, used only by the synchronous GE thread.
        struct Advance {std::uint32_t key=~0u; ge::VertexLayout decoded{};};
        static Advance cache[16]{};
        const auto key=regs_.reg[0x12]&0xffffffu;
        auto& entry46=cache[(key^(key>>5)^(key>>10)^(key>>15))&15u];
        if(entry46.key!=key) {
            const auto decoded=ge::vertex_layout(key);
            entry46.decoded=decoded;entry46.key=key;
            ++psp::v41::layout_misses;
        } else ++psp::v41::layout_hits;
        const auto& layout=entry46.decoded;
#else
        const auto layout=ge::vertex_layout(regs_.reg[0x12]);
#endif
        if(layout.index_format)]=])
v41_core_replace(_g [=[            execute(rt,l,word);
            l.list_offset=state_.offset;
            l.previous=op;]=] [=[            execute(rt,l,word);
            l.list_offset=state_.offset;
            l.previous=op;
#ifdef PSP_GE_V46
            // V50 also consumes the first data word after a matrix index.
            bool v46_matrix=op==0x2bu||op==0x3bu||op==0x3du||op==0x3fu||op==0x41u;
            unsigned data_op=op;
#ifdef PSP_GE_V50
            if(op==0x2au||op==0x3au||op==0x3cu||op==0x3eu||op==0x40u){
                v46_matrix=true;data_op=op+1u;
            }
#endif
            if(v46_matrix && std::endian::native==std::endian::little && !rt.stopped()) {
                const auto limit=psp::v41::matrix_window(l.pc,l.stall_address,budget);
                const auto* data=limit?static_cast<const psprecomp::GuestMemory&>(mem).raw_pointer(l.pc,4u*limit):nullptr;
                if(data) {
                    const unsigned slot=data_op==0x2bu?0u:1u+((data_op-0x3bu)>>1);
                    auto* dst=slot==0?regs_.bone.data():slot==1?regs_.world.data():slot==2?regs_.view.data():slot==3?regs_.proj.data():regs_.tgen.data();
                    const unsigned length=slot==0?regs_.bone.size():slot==3?16u:12u;
                    std::uint32_t last=0;
                    const auto n=psp::v41::matrix_run(data,limit,data_op,dst,length,state_.matrix_index[slot],regs_.state_version,last,
                        [](std::uint32_t arg){return ge::ge_float(arg);});
                    if(n) {
                        state_.registers[data_op]=last;regs_.reg[data_op]=last;l.previous=data_op;
                        l.pc+=4u*n;l.commands+=n;v40_profile.ge_commands+=n;budget-=n;
                        psp::v41::matrix_words+=n;
                    }
                }
            }
#endif]=])
file(WRITE "${_ge}" "${_g}")
endif()
