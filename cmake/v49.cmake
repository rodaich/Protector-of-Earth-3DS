set(_utils "${BEN10_P3P3DS_ROOT}/core/src/hle/utils.cpp")
file(READ "${_utils}" _src)
if(NOT _src MATCHES "direct_dma49")
  set(_old [=[            std::vector<std::uint8_t> bytes(size);
            m.copy_out(src, bytes);
            m.copy_in(dst, bytes);]=])
  set(_new [=[            const auto& read_only=m;
            const auto* from49=read_only.raw_pointer(src,size);
            const auto* to49=read_only.raw_pointer(dst,size);
            const auto a49=reinterpret_cast<std::uintptr_t>(from49);
            const auto b49=reinterpret_cast<std::uintptr_t>(to49);
            const bool direct_dma49=from49 && to49 && (a49>b49?a49-b49:b49-a49)>=size;
            if(direct_dma49){
                m.copy_in(dst,std::span<const std::uint8_t>(from49,size));
            }else{
                std::vector<std::uint8_t> bytes(size);
                m.copy_out(src,bytes);
                m.copy_in(dst,bytes);
            }]=])
  string(FIND "${_src}" "${_old}" _found)
  if(_found EQUAL -1)
    message(FATAL_ERROR "DMA copy signature changed")
  endif()
  string(REPLACE "${_old}" "${_new}" _src "${_src}")
  file(WRITE "${_utils}" "#include <span>\n#include <cstdint>\n${_src}")
endif()
