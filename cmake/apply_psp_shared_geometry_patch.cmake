# Keep the software EDRAM authoritative. Share the exact decoded guest
# geometry with the native sink instead of decoding, skinning and lighting twice.
set(_v5_header "${BEN10_P3P3DS_ROOT}/core/include/p3p3ds/ge/renderer.hpp")
set(_v5_src "${BEN10_P3P3DS_ROOT}/core/src/ge/software_renderer.cpp")
configure_file("${BEN10_ROOT}/runtime/ben10/psp_ge_fast_reject.hpp"
    "${BEN10_P3P3DS_ROOT}/core/src/ge/psp_ge_fast_reject.hpp" COPYONLY)
file(READ "${_v5_header}" _v5_h)
if(NOT _v5_h MATCHES "PSP_SHARED_GEOMETRY_API")
  set(_old [=[class SoftwareRenderer final : public GeRenderer {]=])
  set(_new [=[struct ScreenVertex;
class SoftwareRenderer final : public GeRenderer {]=])
  string(FIND "${_v5_h}" "${_old}" _pos)
  if(_pos EQUAL -1)
    message(FATAL_ERROR "Pinned software renderer header changed")
  endif()
  string(REPLACE "${_old}" "${_new}" _v5_h "${_v5_h}")
  set(_old [=[    void set_texture_pack(std::shared_ptr<const TexturePack> pack);]=])
  set(_new [=[    void set_texture_pack(std::shared_ptr<const TexturePack> pack);
    // PSP_SHARED_GEOMETRY_API: optionally reuse the caller's vertex buffer.
    void draw_with_vertices(psprecomp::GuestMemory &memory, const GeRegisters &regs,
        Prim prim, std::uint32_t count, std::uint32_t vertex_address,
        std::uint32_t index_address, std::vector<ScreenVertex> &vertices);]=])
  string(FIND "${_v5_h}" "${_old}" _pos)
  if(_pos EQUAL -1)
    message(FATAL_ERROR "Pinned texture pack declaration changed")
  endif()
  string(REPLACE "${_old}" "${_new}" _v5_h "${_v5_h}")
  file(WRITE "${_v5_header}" "${_v5_h}")
endif()
file(READ "${_v5_src}" _v5)
if(NOT _v5 MATCHES "PSP_SHARED_GEOMETRY_IMPL")
  function(_v5_replace OLD NEW)
    string(FIND "${_v5}" "${OLD}" _pos)
    if(_pos EQUAL -1)
      message(FATAL_ERROR "Pinned software renderer changed: ${OLD}")
    endif()
    string(REPLACE "${OLD}" "${NEW}" _next "${_v5}")
    set(_v5 "${_next}" PARENT_SCOPE)
  endfunction()
  _v5_replace([=[#include "psp_fast_texel.hpp"]=] [=[#include "psp_ge_fast_reject.hpp"
#include "psp_fast_texel.hpp"]=])
  _v5_replace([=[                            std::uint32_t vertex_address, std::uint32_t index_address) {
    Context c{memory, regs};]=] [=[                            std::uint32_t vertex_address, std::uint32_t index_address) {
    std::vector<ScreenVertex> scratch;
    draw_with_vertices(memory, regs, prim, count, vertex_address, index_address, scratch);
}
// PSP_SHARED_GEOMETRY_IMPL
void SoftwareRenderer::draw_with_vertices(psprecomp::GuestMemory &memory, const GeRegisters &regs,
    Prim prim, std::uint32_t count, std::uint32_t vertex_address, std::uint32_t index_address,
    std::vector<ScreenVertex> &vertices) {
    Context c{memory, regs};]=])
  _v5_replace([=[    std::vector<Vertex> vertices;
    decode_screen_vertices(memory, regs, count, vertex_address, index_address, vertices);
    stats_.vertices += count;]=] [=[    stats_.vertices += count;
#ifdef PSP_GPU_FIRST_V5
    if (ben10::ge_draw_has_no_effect(c.r(0xD3),c.r(0x24),c.r(0x22),c.r(0xDB))) {
        vertices.clear();
        return;
    }
#endif
    decode_screen_vertices(memory, regs, count, vertex_address, index_address, vertices);]=])
  file(WRITE "${_v5_src}" "${_v5}")
endif()

file(READ "${_v5_src}" _v14)
if(NOT _v14 MATCHES "PSP_GE_V14")
  set(_old [=[    decode_screen_vertices(memory, regs, count, vertex_address, index_address, vertices);]=])
  set(_new [=[#ifdef PSP_GE_V14
    const auto lo=c.r(0xD4), hi=c.r(0xD5);
    if(count==0u || (lo&1023u)>(hi&1023u) || ((lo>>10)&1023u)>((hi>>10)&1023u)) {
        vertices.clear();
        return;
    }
#endif
    decode_screen_vertices(memory, regs, count, vertex_address, index_address, vertices);]=])
  string(REPLACE "${_old}" "${_new}" _next "${_v14}")
  if(_next STREQUAL _v14)
    message(FATAL_ERROR "V14 scissor patch drift")
  endif()
  file(WRITE "${_v5_src}" "${_next}")
endif()
