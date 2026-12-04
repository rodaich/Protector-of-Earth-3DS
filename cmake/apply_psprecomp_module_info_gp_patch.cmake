# Repair PSP PRX module-info discovery when section names/tables are stripped or incomplete; validate GP against actual guest memory in the runner.
# Keep the original named-section fast path, then scan mapped PT_LOAD data for a
# structurally valid SceModuleInfo while leaving GP validation to the runner's actual GuestMemory mapping.
set(_src "${CMAKE_CURRENT_LIST_DIR}/../third_party/P3P3DS/recomp/PSPRecomp/src/elf32.cpp")
if(NOT EXISTS "${_src}")
  message(FATAL_ERROR "Pinned PSPRecomp ELF source missing: ${_src}")
endif()
file(READ "${_src}" _text)
string(REPLACE "\r\n" "\n" _text "${_text}")
set(_old [=[
std::optional<PspModuleInfo> Elf32Image::find_module_info(const GuestMemory &memory, std::uint32_t load_base) const {
    const auto section_it = std::find_if(sections_.begin(), sections_.end(), [](const ElfSection &section) {
        return section.name == ".rodata.sceModuleInfo" || section.name == ".sceModuleInfo";
    });
    if (section_it == sections_.end() || section_it->size < sizeof(ModuleInfo32)) return std::nullopt;
    const std::uint32_t addr = section_runtime_address(*section_it, load_base);
    if (!memory.contains(addr, sizeof(ModuleInfo32))) return std::nullopt;

    char name[28]{};
    for (std::size_t i = 0; i < sizeof(name); ++i) {
        name[i] = static_cast<char>(memory.load8(addr + 4u + static_cast<std::uint32_t>(i)));
    }
    const auto nul = std::find(std::begin(name), std::end(name), '\0');
    return PspModuleInfo{
        memory.load16(addr), memory.load8(addr + 2u), memory.load8(addr + 3u), std::string(name, nul),
        memory.load32(addr + 32u), memory.load32(addr + 36u), memory.load32(addr + 40u),
        memory.load32(addr + 44u), memory.load32(addr + 48u), addr,
    };
}
]=])
set(_new [=[
std::optional<PspModuleInfo> Elf32Image::find_module_info(const GuestMemory &memory, std::uint32_t load_base) const {
    const auto read_candidate = [&](std::uint32_t addr) -> std::optional<PspModuleInfo> {
        if (!memory.contains(addr, sizeof(ModuleInfo32))) return std::nullopt;
        char name[28]{};
        for (std::size_t i = 0; i < sizeof(name); ++i)
            name[i] = static_cast<char>(memory.load8(addr + 4u + static_cast<std::uint32_t>(i)));
        const auto nul = std::find(std::begin(name), std::end(name), '\0');
        if (nul == std::begin(name) || nul == std::end(name)) return std::nullopt;
        for (auto it = std::begin(name); it != nul; ++it) {
            const auto ch = static_cast<unsigned char>(*it);
            if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
                  (ch >= '0' && ch <= '9') || ch == '_' || ch == '-' || ch == '.'))
                return std::nullopt;
        }
        // Return the relocated GP verbatim. The caller validates it against the
        // actual GuestMemory mapping and reports its value if it is unusable.
        return PspModuleInfo{
            memory.load16(addr), memory.load8(addr + 2u), memory.load8(addr + 3u),
            std::string(name, nul), memory.load32(addr + 32u),
            memory.load32(addr + 36u), memory.load32(addr + 40u),
            memory.load32(addr + 44u), memory.load32(addr + 48u), addr,
        };
    };
    // PSP PRX ABI: p_paddr of a PT_LOAD stores the file offset of SceModuleInfo
    // (bit 31 is a kernel-module flag). Convert that file offset to the loaded
    // segment address. Try every PT_LOAD defensively; only a valid module name
    // and a fully mapped 52-byte structure can be accepted.
    for (std::size_t i = 0; i < segments_.size(); ++i) {
        const auto &segment = segments_[i];
        if (segment.type != kPtLoad) continue;
        const std::uint32_t module_file_offset = segment.paddr & 0x7FFFFFFFu;
        if (module_file_offset < segment.offset) continue;
        const std::uint32_t delta = module_file_offset - segment.offset;
        if (delta > segment.memory_size || sizeof(ModuleInfo32) > segment.memory_size - delta) continue;
        const std::uint64_t addr64 = static_cast<std::uint64_t>(segment_runtime_address(i, load_base)) + delta;
        if (addr64 <= 0xFFFFFFFFu) {
            if (auto info = read_candidate(static_cast<std::uint32_t>(addr64))) return info;
        }
    }
    // Compatibility fallback for files retaining the canonical section name.
    for (const auto &section : sections_) {
        if (section.name != ".rodata.sceModuleInfo" && section.name != ".sceModuleInfo") continue;
        if (section.size < sizeof(ModuleInfo32)) continue;
        if (auto info = read_candidate(section_runtime_address(section, load_base))) return info;
    }
    return std::nullopt;
}
]=])
if(_text MATCHES "PSP PRX ABI: p_paddr of a PT_LOAD stores")
  message(STATUS "PSPRecomp module-info GP fallback already applied")
else()
  string(FIND "${_text}" "${_old}" _pos)
  if(_pos EQUAL -1)
    message(FATAL_ERROR "Pinned PSPRecomp find_module_info() changed; refusing unsafe patch")
  endif()
  string(REPLACE "${_old}" "${_new}" _text "${_text}")
  file(WRITE "${_src}" "${_text}")
  message(STATUS "Applied PSP p_paddr module-info lookup and post-relocation GP validation")
endif()
