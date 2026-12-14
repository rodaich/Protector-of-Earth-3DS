# V34: preserve all GE command side effects; invalidate only for changed render state.
function(v34_core_replace var old new)
  string(FIND "${${var}}" "${old}" pos)
  if(pos EQUAL -1)
    message(FATAL_ERROR "V34 core patch drift: ${old}")
  endif()
  string(REPLACE "${old}" "${new}" result "${${var}}")
  set(${var} "${result}" PARENT_SCOPE)
endfunction()
set(_v34_ge "${BEN10_P3P3DS_ROOT}/core/src/hle/ge.cpp")
file(READ "${_v34_ge}" _g)
if(NOT _g MATCHES "v34_matrix_write")
v34_core_replace(_g [=[    regs_.reg[op]=arg;
    switch(op) { // list control, VADDR, IADDR, PRIM, BASE, OFFSET, ORIGIN leave the render state
    case 0x00: case 0x01: case 0x02: case 0x04: case 0x08: case 0x09: case 0x0A: case 0x0B: case 0x0C:
    case 0x0E: case 0x0F: case 0x10: case 0x13: case 0x14: break;
    default: ++regs_.state_version; break;
    }
]=] [=[    const bool value_changed = regs_.reg[op] != arg;
    regs_.reg[op]=arg;
    switch(op) { // list control leaves render state; matrix slots checked below.
    case 0x00: case 0x01: case 0x02: case 0x04: case 0x08: case 0x09: case 0x0A: case 0x0B: case 0x0C:
    case 0x0E: case 0x0F: case 0x10: case 0x13: case 0x14:
    case 0x2A: case 0x2B: case 0x3A: case 0x3B: case 0x3C: case 0x3D:
    case 0x3E: case 0x3F: case 0x40: case 0x41: break;
    // CLUT and transfer can change memory even when the opcode operand repeats.
    case 0xC4: case 0xEA: ++regs_.state_version; break;
    default:
        // Only proven register-only ranges can omit an unchanged write.
        if(value_changed || !((op>=0x12u&&op<=0x29u)||(op>=0x42u&&op<=0xC3u)||(op>=0xC5u&&op<=0xE9u)))
            ++regs_.state_version;
        break;
    }
    auto v34_matrix_write=[&](float &slot) {
        const float value=ge::ge_float(arg);
        if(std::memcmp(&slot,&value,sizeof(value))!=0) ++regs_.state_version;
        slot=value;
    };
]=])
v34_core_replace(_g [=[regs_.bone[i]=ge::ge_float(arg);]=] [=[v34_matrix_write(regs_.bone[i]);]=])
v34_core_replace(_g [=[regs_.world[i]=ge::ge_float(arg);]=] [=[v34_matrix_write(regs_.world[i]);]=])
v34_core_replace(_g [=[regs_.view[i]=ge::ge_float(arg);]=] [=[v34_matrix_write(regs_.view[i]);]=])
v34_core_replace(_g [=[regs_.proj[i]=ge::ge_float(arg);]=] [=[v34_matrix_write(regs_.proj[i]);]=])
v34_core_replace(_g [=[regs_.tgen[i]=ge::ge_float(arg);]=] [=[v34_matrix_write(regs_.tgen[i]);]=])
  file(WRITE "${_v34_ge}" "${_g}")
endif()
set(_v34_rh "${BEN10_P3P3DS_ROOT}/recomp/PSPRecomp/include/psprecomp/runtime.hpp")
set(_v34_rc "${BEN10_P3P3DS_ROOT}/recomp/PSPRecomp/src/runtime.cpp")
file(READ "${_v34_rh}" _h)
file(READ "${_v34_rc}" _c)
if(NOT _h MATCHES "g_v34_aot_profile")
v34_core_replace(_h [=[extern bool g_runtime_chain_observers_active;]=] [=[extern bool g_runtime_chain_observers_active;
#ifdef PSP_GE_V34
extern bool g_v34_aot_profile;
void v34_sample_aot(std::uint32_t pc) noexcept;
#endif]=])
v34_core_replace(_h [=[        if constexpr (DirectEntryId != 0u &&
                      std::is_invocable_v<decltype(Function), Runtime &, AllegrexContext &, std::uint16_t,]=] [=[#ifdef PSP_GE_V34
        if (g_v34_aot_profile) v34_sample_aot(DirectTargetPc != 0u ? DirectTargetPc : ctx.pc);
#endif
        if constexpr (DirectEntryId != 0u &&
                      std::is_invocable_v<decltype(Function), Runtime &, AllegrexContext &, std::uint16_t,]=])
v34_core_replace(_c [=[#include "psprecomp/common.hpp"]=] [=[#include "psprecomp/common.hpp"
#ifdef PSP_GE_V34
#include "psp_ge_v24.hpp"
#endif]=])
v34_core_replace(_c [=[bool g_runtime_chain_observers_active = false;]=] [=[bool g_runtime_chain_observers_active = false;
#ifdef PSP_GE_V34
bool g_v34_aot_profile = false;
void v34_sample_aot(std::uint32_t pc) noexcept {
    static std::uint32_t samples=0;
    if ((++samples & 511u)==0u) ben10::v24::hot_pc.note(pc);
}
#endif]=])
v34_core_replace(_c [=[    const std::uint32_t target_pc = ctx.pc;]=] [=[    const std::uint32_t target_pc = ctx.pc;
#ifdef PSP_GE_V34
    if (g_v34_aot_profile) v34_sample_aot(target_pc);
#endif]=])
v34_core_replace(_c [=[g_runtime_dispatch_pc = before;]=] [=[g_runtime_dispatch_pc = before;
#ifdef PSP_GE_V34
        if (g_v34_aot_profile) v34_sample_aot(before);
#endif]=])
  file(WRITE "${_v34_rh}" "${_h}")
  file(WRITE "${_v34_rc}" "${_c}")
endif()
