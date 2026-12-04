# Repair PSP PRX module-info discovery when section names/tables are stripped or incomplete.
# Keep the original named-section fast path, then scan mapped PT_LOAD data for a
# structurally valid SceModuleInfo whose relocated GP points into a loaded segment.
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
    const auto gp_is_mapped = [&](std::uint32_t gp) {
        if (gp == 0u || (gp & 3u) != 0u) return false;
        for (std::size_t i = 0; i < segments_.size(); ++i) {
            const auto &segment = segments_[i];
            if (segment.type != kPtLoad || segment.memory_size == 0u) continue;
            const std::uint64_t begin = segment_runtime_address(i, load_base);
            const std::uint64_t end = begin + segment.memory_size;
            if (gp >= begin && static_cast<std::uint64_t>(gp) < end && memory.contains(gp, 4u))
                return true;
        }
        return false;
    };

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
        // PSP PRX module-info GP is commonly stored as a module-relative
        // offset, not as a process-absolute address. Resolve both encodings:
        // first accept an already-relocated GP, otherwise rebase it at the
        // same module load base used for PT_LOAD segments.
        const std::uint32_t raw_gp = memory.load32(addr + 32u);
        std::uint32_t gp = raw_gp;
        if (!gp_is_mapped(gp)) {
            if (raw_gp > 0xFFFFFFFFu - load_base) return std::nullopt;
            gp = load_base + raw_gp;
            if (!gp_is_mapped(gp)) return std::nullopt;
        }
        const bool gp_rebased_from_module_offset = (gp != raw_gp);
        (void)gp_rebased_from_module_offset;
        return PspModuleInfo{
            memory.load16(addr), memory.load8(addr + 2u), memory.load8(addr + 3u),
            std::string(name, nul), gp, memory.load32(addr + 36u), memory.load32(addr + 40u),
            memory.load32(addr + 44u), memory.load32(addr + 48u), addr,
        };
    };

    // Preferred path: the canonical allocated module-info section.
    for (const auto &section : sections_) {
        if (section.name != ".rodata.sceModuleInfo" && section.name != ".sceModuleInfo") continue;
        if (section.size < sizeof(ModuleInfo32)) continue;
        if (auto info = read_candidate(section_runtime_address(section, load_base))) return info;
    }

    // Fallback: some PRX linkers strip or omit section-name metadata while
    // leaving SceModuleInfo inside a mapped PT_LOAD segment. Search aligned
    // words only, and accept a candidate only when its name is sane and its
    // relocated GP resolves inside a loaded PT_LOAD memory range.
    for (std::size_t i = 0; i < segments_.size(); ++i) {
        const auto &segment = segments_[i];
        if (segment.type != kPtLoad || segment.memory_size < sizeof(ModuleInfo32)) continue;
        const std::uint32_t begin = segment_runtime_address(i, load_base);
        const std::uint64_t end = static_cast<std::uint64_t>(begin) + segment.memory_size -
                                  sizeof(ModuleInfo32);
        for (std::uint64_t candidate = (static_cast<std::uint64_t>(begin) + 3u) & ~std::uint64_t(3u);
             candidate <= end; candidate += 4u) {
            if (auto info = read_candidate(static_cast<std::uint32_t>(candidate))) return info;
        }
    }
    return std::nullopt;
}
]=])
if(_text MATCHES "gp_rebased_from_module_offset")
  message(STATUS "PSPRecomp module-info GP fallback already applied")
else()
  string(FIND "${_text}" "${_old}" _pos)
  if(_pos EQUAL -1)
    message(FATAL_ERROR "Pinned PSPRecomp find_module_info() changed; refusing unsafe patch")
  endif()
  string(REPLACE "${_old}" "${_new}" _text "${_text}")
  file(WRITE "${_src}" "${_text}")
  message(STATUS "Applied validated PT_LOAD fallback for relocated PSP module GP")
endif()
