# V41: exact degenerate-index removal, not distance-based LOD.
include("${BEN10_ROOT}/cmake/apply_psp_gpu_v40_patch.cmake")
function(v41_replace var old new)
  string(FIND "${${var}}" "${old}" pos)
  if(pos EQUAL -1)
    message(FATAL_ERROR "V41 GPU patch drift: ${old}")
  endif()
  string(REPLACE "${old}" "${new}" result "${${var}}")
  set(${var} "${result}" PARENT_SCOPE)
endfunction()
v41_replace(_hpp [=[#include "psp_ge_v40.hpp"]=] [=[#include "psp_ge_v40.hpp"
#include "psp_hot_v41.hpp"]=])
v41_replace(_cpp [=[    auto tri = [this, &triangles](std::uint16_t a, std::uint16_t b, std::uint16_t c) {]=] [=[    auto tri = [this, &triangles, isize](std::uint16_t a, std::uint16_t b, std::uint16_t c) {
        // Only identical-index triangles, already expanded to triangle lists;
        // no change to strip winding, visible triangles, or guest geometry.
        if(isize && psp::v41::degenerate(a,b,c)) {
            ++psp::v41::profile.degenerate;
#ifdef PSP_V41_DROP_DEGENERATE
            return;
#endif
        }]=])
file(WRITE "${_v31_dir}/gpu_renderer.cpp" "${_cpp}")
file(WRITE "${_v31_dir}/gpu_renderer.hpp" "${_hpp}")
