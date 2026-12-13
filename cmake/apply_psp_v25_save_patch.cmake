set(_save "${BEN10_P3P3DS_ROOT}/core/src/hle/savedata.cpp")
configure_file("${BEN10_ROOT}/runtime/ben10/psp_save_v25.hpp" "${BEN10_P3P3DS_ROOT}/core/src/hle/psp_save_v25.hpp" COPYONLY)
file(READ "${_save}" _s)
if(NOT _s MATCHES "PSP_V25_SAVE_PATCH")
  function(_v25replace OLD NEW)
    string(FIND "${_s}" "${OLD}" _pos)
    if(_pos EQUAL -1)
      message(FATAL_ERROR "V25 savedata source drift: ${OLD}")
    endif()
    string(REPLACE "${OLD}" "${NEW}" _next "${_s}")
    set(_s "${_next}" PARENT_SCOPE)
  endfunction()
  _v25replace([=[#include "p3p3ds/hle/savedata.hpp"]=] [=[#include "p3p3ds/hle/savedata.hpp"
#ifdef PSP_GE_V25
#include "psp_save_v25.hpp" // PSP_V25_SAVE_PATCH
#endif]=])
  _v25replace([=[    std::vector<std::uint8_t> bytes(size);
    m.copy_out(address, bytes);
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(reinterpret_cast<const char *>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(out);]=] [=[#ifdef PSP_GE_V25
    auto &stats=ben10::v25::saves;
    ben10::v25::Timer timer{.sum=stats.write_us};
    ++stats.writes;
    // A verified contiguous guest view avoids allocation and an entire copy.
    // Wrapped EDRAM and all other non-contiguous views keep the original path.
    if(const auto *data=static_cast<const psprecomp::GuestMemory &>(m).raw_pointer(address,size)) {
        std::ofstream out(path,std::ios::binary|std::ios::trunc);
        out.write(reinterpret_cast<const char *>(data),static_cast<std::streamsize>(size));
        out.close();
        if(out)stats.write_bytes+=size;
        return static_cast<bool>(out);
    }
#endif
    std::vector<std::uint8_t> bytes(size);
    m.copy_out(address, bytes);
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(reinterpret_cast<const char *>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
#ifdef PSP_GE_V25
    out.close();
    if(out)stats.write_bytes+=size;
#endif
    return static_cast<bool>(out);]=])
  _v25replace([=[        sd.status_ = 1;]=] [=[        sd.status_ = 1;
#ifdef PSP_GE_V25
        ++ben10::v25::saves.init;ben10::v25::saves.mode=sd.mode_;
#endif]=])
  _v25replace([=[        // Hardware reports INIT and FINISHED once each before moving on.]=] [=[#ifdef PSP_GE_V25
        ++ben10::v25::saves.polls;
#endif
        // Hardware reports INIT and FINISHED once each before moving on.]=])
  _v25replace([=[        if (sd.status_ != 2) return;]=] [=[        if (sd.status_ != 2) return;
#ifdef PSP_GE_V25
        auto &stats=ben10::v25::saves;
        ++stats.updates;
        ben10::v25::Timer timer{.sum=stats.update_us,.maximum=&stats.max_update_us};
#endif]=])
  _v25replace([=[            ++sd.operations_;]=] [=[            ++sd.operations_;
#ifdef PSP_GE_V25
            ++stats.completed;stats.result=result;stats.mode=sd.mode_;
#endif]=])
  _v25replace([=[        if (sd.waiting_) return;]=] [=[        if (sd.waiting_) {
#ifdef PSP_GE_V25
            ++stats.waiting;
#endif
            return;
        }]=])
  file(WRITE "${_save}" "${_s}")
endif()
