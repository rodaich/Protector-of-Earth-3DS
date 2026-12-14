# V40: exact RAM page epochs and full-PC positive dispatch front cache.
function(v40_core_replace var old new)
  string(FIND "${${var}}" "${old}" pos)
  if(pos EQUAL -1)
    message(FATAL_ERROR "V40 core patch drift: ${old}")
  endif()
  string(REPLACE "${old}" "${new}" result "${${var}}")
  set(${var} "${result}" PARENT_SCOPE)
endfunction()
set(_v40_mh "${BEN10_P3P3DS_ROOT}/recomp/PSPRecomp/include/psprecomp/guest_memory.hpp")
set(_v40_mc "${BEN10_P3P3DS_ROOT}/recomp/PSPRecomp/src/guest_memory.cpp")
set(_v40_rh "${BEN10_P3P3DS_ROOT}/recomp/PSPRecomp/include/psprecomp/runtime.hpp")
set(_v40_rc "${BEN10_P3P3DS_ROOT}/recomp/PSPRecomp/src/runtime.cpp")
configure_file("${BEN10_ROOT}/runtime/ben10/psp_memory_epoch_v40.hpp" "${BEN10_P3P3DS_ROOT}/recomp/PSPRecomp/include/psprecomp/psp_memory_epoch_v40.hpp" COPYONLY)
configure_file("${BEN10_ROOT}/runtime/ben10/psp_dispatch_v40.hpp" "${BEN10_P3P3DS_ROOT}/recomp/PSPRecomp/include/psprecomp/psp_dispatch_v40.hpp" COPYONLY)
file(READ "${_v40_mh}" _mh)
file(READ "${_v40_mc}" _mc)
file(READ "${_v40_rh}" _rh)
file(READ "${_v40_rc}" _rc)
if(NOT _mh MATCHES "v40_texture_epoch")
v40_core_replace(_mh [=[#include <functional>]=] [=[#include <functional>
#ifdef PSP_V40_MEMORY_EPOCH
#include "psp_memory_epoch_v40.hpp"
#endif]=])
v40_core_replace(_mh [=[    [[nodiscard]] bool contains(std::uint32_t address, std::size_t length = 1u) const noexcept;]=] [=[    [[nodiscard]] bool contains(std::uint32_t address, std::size_t length = 1u) const noexcept;
#ifdef PSP_GE_V40
    std::uint32_t v40_texture_epoch(std::uint32_t address,std::size_t size) noexcept {
#ifdef PSP_V40_MEMORY_EPOCH
        return v40_epochs_.token(canonical(address)-kPhysicalBase,size);
#else
        (void)address;(void)size;return 0;
#endif
    }
    // GE command fetch: exactly one RAM bounds check on the common path.
    [[nodiscard]] PSPRECOMP_MEMORY_FAST_PATH bool v40_ge_word(std::uint32_t address,std::uint32_t& word) const {
        const auto offset=ram_offset_of(address);
        if(offset<=ram_limit32_) {word=read_le32(ram_data_+offset);return true;}
        if(!contains(address,4u))return false;
        word=aot_load32(address);return true;
    }
#endif]=])
v40_core_replace(_mh [=[                ram_data_[offset] = value;
                return;]=] [=[                ram_data_[offset] = value;
#ifdef PSP_V40_MEMORY_EPOCH
                psp::v40::MemoryEpoch::mark_fast<1>(owner_->v40_epochs_.dirty_data(),offset);
#endif
                return;]=])
v40_core_replace(_mh [=[                GuestMemory::write_le16(ram_data_ + offset, value);
                return;]=] [=[                GuestMemory::write_le16(ram_data_ + offset, value);
#ifdef PSP_V40_MEMORY_EPOCH
                psp::v40::MemoryEpoch::mark_fast<2>(owner_->v40_epochs_.dirty_data(),offset);
#endif
                return;]=])
v40_core_replace(_mh [=[                GuestMemory::write_le32(ram_data_ + offset, value);
                return;]=] [=[                GuestMemory::write_le32(ram_data_ + offset, value);
#ifdef PSP_V40_MEMORY_EPOCH
                psp::v40::MemoryEpoch::mark_fast<4>(owner_->v40_epochs_.dirty_data(),offset);
#endif
                return;]=])
v40_core_replace(_mh [=[            ram_data_[offset] = value;
            return;]=] [=[            ram_data_[offset] = value;
#ifdef PSP_V40_MEMORY_EPOCH
            psp::v40::MemoryEpoch::mark_fast<1>(v40_epochs_.dirty_data(),offset);
#endif
            return;]=])
v40_core_replace(_mh [=[            write_le16(ram_data_ + offset, value);
            return;]=] [=[            write_le16(ram_data_ + offset, value);
#ifdef PSP_V40_MEMORY_EPOCH
            psp::v40::MemoryEpoch::mark_fast<2>(v40_epochs_.dirty_data(),offset);
#endif
            return;]=])
v40_core_replace(_mh [=[            write_le32(ram_data_ + offset, value);
            return;]=] [=[            write_le32(ram_data_ + offset, value);
#ifdef PSP_V40_MEMORY_EPOCH
            psp::v40::MemoryEpoch::mark_fast<4>(v40_epochs_.dirty_data(),offset);
#endif
            return;]=])
v40_core_replace(_mh [=[    std::vector<std::uint8_t> vram_;]=] [=[#ifdef PSP_V40_MEMORY_EPOCH
    psp::v40::MemoryEpoch v40_epochs_;
#endif
    std::vector<std::uint8_t> vram_;]=])
v40_core_replace(_mc [=[    ram_data_ = bytes_.data();]=] [=[    ram_data_ = bytes_.data();
#ifdef PSP_V40_MEMORY_EPOCH
    v40_epochs_.init(bytes_.size());
#endif]=])
v40_core_replace(_mc [=[        bytes_[static_cast<std::size_t>(c - kPhysicalBase)] = value;]=] [=[        bytes_[static_cast<std::size_t>(c - kPhysicalBase)] = value;
#ifdef PSP_V40_MEMORY_EPOCH
        v40_epochs_.mark(c-kPhysicalBase,1);
#endif]=])
v40_core_replace(_mc [=[    if (data != nullptr && offset + 2u <= data->size()) {
        (*data)[offset] = static_cast<std::uint8_t>(value & 0xFFu);]=] [=[    if (data != nullptr && offset + 2u <= data->size()) {
        (*data)[offset] = static_cast<std::uint8_t>(value & 0xFFu);
#ifdef PSP_V40_MEMORY_EPOCH
        v40_epochs_.mark(offset,2);
#endif]=])
v40_core_replace(_mc [=[    if (data != nullptr && offset + 4u <= data->size()) {
        (*data)[offset] = static_cast<std::uint8_t>(value & 0xFFu);]=] [=[    if (data != nullptr && offset + 4u <= data->size()) {
        (*data)[offset] = static_cast<std::uint8_t>(value & 0xFFu);
#ifdef PSP_V40_MEMORY_EPOCH
        v40_epochs_.mark(offset,4);
#endif]=])
v40_core_replace(_mc [=[    std::size_t copied = std::min(distance, total);]=] [=[#ifdef PSP_V40_MEMORY_EPOCH
    if(destination_resolved.region==Region::Ram)v40_epochs_.mark(destination_offset,total);
#endif
    std::size_t copied = std::min(distance, total);]=])
v40_core_replace(_mc [=[    return const_cast<std::uint8_t *>(
        static_cast<const GuestMemory *>(this)->raw_pointer(address, length));]=] [=[    auto* ptr=const_cast<std::uint8_t *>(
        static_cast<const GuestMemory *>(this)->raw_pointer(address, length));
#ifdef PSP_V40_MEMORY_EPOCH
    if(ptr)v40_epochs_.expose(canonical(address)-kPhysicalBase,length);
#endif
    return ptr;]=])
v40_core_replace(_mc [=[    data[r.offset] = value;]=] [=[    data[r.offset] = value;
#ifdef PSP_V40_MEMORY_EPOCH
    if(r.region==Region::Ram)v40_epochs_.mark(r.offset,1);
#endif]=])
v40_core_replace(_mc [=[        region_bytes(r.region)[r.offset] = byte;]=] [=[        region_bytes(r.region)[r.offset] = byte;
#ifdef PSP_V40_MEMORY_EPOCH
        if(r.region==Region::Ram)v40_epochs_.mark(r.offset,1);
#endif]=])
v40_core_replace(_mc [=[        std::copy_n(source.begin() + static_cast<std::ptrdiff_t>(copied), chunk,]=] [=[#ifdef PSP_V40_MEMORY_EPOCH
        if(r.region==Region::Ram)v40_epochs_.mark(r.offset,chunk);
#endif
        std::copy_n(source.begin() + static_cast<std::ptrdiff_t>(copied), chunk,]=])
v40_core_replace(_mc [=[        std::fill_n(data.begin() + static_cast<std::ptrdiff_t>(r.offset), chunk, 0u);]=] [=[#ifdef PSP_V40_MEMORY_EPOCH
        if(r.region==Region::Ram)v40_epochs_.mark(r.offset,chunk);
#endif
        std::fill_n(data.begin() + static_cast<std::ptrdiff_t>(r.offset), chunk, 0u);]=])
  file(WRITE "${_v40_mh}" "${_mh}")
  file(WRITE "${_v40_mc}" "${_mc}")
endif()
if(NOT _rh MATCHES "v40_dispatch_cache_")
v40_core_replace(_rh [=[#include "psprecomp/guest_memory.hpp"]=] [=[#include "psprecomp/guest_memory.hpp"
#ifdef PSP_GE_V40
#include "psp_dispatch_v40.hpp"
#endif]=])
v40_core_replace(_rh [=[    void register_function(std::uint32_t address, RecompiledFunction function, std::string name);]=] [=[    void register_function(std::uint32_t address, RecompiledFunction function, std::string name);
#ifdef PSP_GE_V40
    std::uint32_t v40_dispatch_hits()const noexcept{return v40_dispatch_cache_.hits();}
    std::uint32_t v40_dispatch_misses()const noexcept{return v40_dispatch_cache_.misses();}
#endif]=])
v40_core_replace(_rh [=[    std::unordered_map<std::uint32_t, FunctionEntry> functions_;]=] [=[    std::unordered_map<std::uint32_t, FunctionEntry> functions_;
#ifdef PSP_GE_V40
    psp::v40::DispatchCache<RecompiledFunction> v40_dispatch_cache_;
#endif]=])
v40_core_replace(_rc [=[    functions_[address] = FunctionEntry{function, std::move(name)};]=] [=[#ifdef PSP_GE_V40
    // Any registration can replace an import or a canonical alias.
    v40_dispatch_cache_.invalidate();
#endif
    functions_[address] = FunctionEntry{function, std::move(name)};]=])
v40_core_replace(_rc [=[            if (function == nullptr) function = lookup_function(before);]=] [=[            if (function == nullptr) {
#ifdef PSP_GE_V40
                function=v40_dispatch_cache_.get(before,[this](std::uint32_t pc){return lookup_function(pc);});
#else
                function=lookup_function(before);
#endif
            }]=])
  file(WRITE "${_v40_rh}" "${_rh}")
  file(WRITE "${_v40_rc}" "${_rc}")
endif()
set(_v40_ge "${BEN10_P3P3DS_ROOT}/core/src/hle/ge.cpp")
file(READ "${_v40_ge}" _g)
if(NOT _g MATCHES "v40_ge_word")
v40_core_replace(_g [=[    auto &mem=rt.memory();
    while(!queue_.empty() && !rt.stopped()) {]=] [=[    auto &mem=rt.memory();
    auto& v40_profile=host_profile();
    while(!queue_.empty() && !rt.stopped()) {]=])
v40_core_replace(_g [=[            if((l.pc&3) || !mem.contains(l.pc,4)) {rt.stop("GE invalid command fetch at "+psprecomp::hex32(l.pc));return;}
            const auto word=mem.aot_load32(l.pc), op=word>>24;
            ++l.commands;
            ++host_profile().ge_commands;]=] [=[#ifdef PSP_GE_V40
            std::uint32_t word=0;
            if((l.pc&3) || !mem.v40_ge_word(l.pc,word)) {rt.stop("GE invalid command fetch at "+psprecomp::hex32(l.pc));return;}
            const auto op=word>>24;
#else
            if((l.pc&3) || !mem.contains(l.pc,4)) {rt.stop("GE invalid command fetch at "+psprecomp::hex32(l.pc));return;}
            const auto word=mem.aot_load32(l.pc), op=word>>24;
#endif
            ++l.commands;
            ++v40_profile.ge_commands;]=])
  file(WRITE "${_v40_ge}" "${_g}")
endif()
