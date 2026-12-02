# Apply a conservative code/data boundary fix to the pinned PSPRecomp checkout.
# Prefer ELF sections explicitly marked SHF_ALLOC|SHF_EXECINSTR, intersected with
# executable PT_LOAD segments. Fall back to PT_LOAD only when section metadata is
# absent or unusable (common in stripped PRX files).
set(_psprecomp_analysis "${CMAKE_CURRENT_LIST_DIR}/../third_party/P3P3DS/recomp/PSPRecomp/src/program_analysis.cpp")
if(NOT EXISTS "${_psprecomp_analysis}")
  message(FATAL_ERROR "Pinned PSPRecomp source missing: ${_psprecomp_analysis}")
endif()
file(READ "${_psprecomp_analysis}" _psprecomp_source)
string(REPLACE "\r\n" "\n" _psprecomp_source "${_psprecomp_source}")
string(FIND "${_psprecomp_source}" "SHF_EXECINSTR" _already_patched)
if(_already_patched EQUAL -1)
  set(_old [=[
std::vector<ExecutableRange> executable_ranges(const Elf32Image &elf, std::uint32_t load_base) {
    std::vector<ExecutableRange> ranges;
    for (std::size_t i = 0; i < elf.segments().size(); ++i) {
        const auto &segment = elf.segments()[i];
        if (segment.type != 1u || (segment.flags & 1u) == 0u || segment.file_size == 0u) continue;
        const std::uint32_t start = elf.segment_runtime_address(i, load_base);
        const std::uint64_t end64 = static_cast<std::uint64_t>(start) + segment.file_size;
        if (end64 > std::numeric_limits<std::uint32_t>::max()) continue;
        ranges.push_back({start, static_cast<std::uint32_t>(end64)});
    }
    std::sort(ranges.begin(), ranges.end(), [](const auto &a, const auto &b) { return a.start < b.start; });
    return ranges;
}
]=])
  set(_new [=[
std::vector<ExecutableRange> executable_ranges(const Elf32Image &elf, std::uint32_t load_base) {
    constexpr std::uint32_t kPtLoad = 1u;
    constexpr std::uint32_t kPfExecute = 1u;
    constexpr std::uint32_t kShfAlloc = 0x2u;
    constexpr std::uint32_t kShfExecInstr = 0x4u;
    constexpr std::uint32_t kShtNobits = 8u;
    std::vector<ExecutableRange> load_ranges;
    for (std::size_t i = 0; i < elf.segments().size(); ++i) {
        const auto &segment = elf.segments()[i];
        if (segment.type != kPtLoad || (segment.flags & kPfExecute) == 0u || segment.file_size == 0u) continue;
        const std::uint32_t start = elf.segment_runtime_address(i, load_base);
        const std::uint64_t end64 = static_cast<std::uint64_t>(start) + segment.file_size;
        if (end64 <= std::numeric_limits<std::uint32_t>::max())
            load_ranges.push_back({start, static_cast<std::uint32_t>(end64)});
    }

    // PT_LOAD|PF_X can contain literal pools, strings, jump tables and packed
    // resources. If ELF section flags are available, decode only actual
    // SHF_ALLOC|SHF_EXECINSTR sections and clamp them to mapped executable bytes.
    std::vector<ExecutableRange> section_ranges;
    for (const auto &section : elf.sections()) {
        if ((section.flags & (kShfAlloc | kShfExecInstr)) != (kShfAlloc | kShfExecInstr) ||
            section.type == kShtNobits || section.size == 0u) continue;
        const std::uint32_t section_start = elf.section_runtime_address(section, load_base);
        const std::uint64_t section_end64 = static_cast<std::uint64_t>(section_start) + section.size;
        if (section_end64 > std::numeric_limits<std::uint32_t>::max()) continue;
        const auto section_end = static_cast<std::uint32_t>(section_end64);
        for (const auto &load : load_ranges) {
            const auto start = std::max(section_start, load.start);
            const auto end = std::min(section_end, load.end);
            if (start < end) section_ranges.push_back({start, end});
        }
    }

    auto &ranges = section_ranges.empty() ? load_ranges : section_ranges;
    std::sort(ranges.begin(), ranges.end(), [](const auto &a, const auto &b) { return a.start < b.start; });
    std::vector<ExecutableRange> merged;
    for (const auto &range : ranges) {
        if (!merged.empty() && range.start <= merged.back().end)
            merged.back().end = std::max(merged.back().end, range.end);
        else
            merged.push_back(range);
    }
    return merged;
}
]=])
  string(FIND "${_psprecomp_source}" "${_old}" _old_pos)
  if(_old_pos EQUAL -1)
    message(FATAL_ERROR "Pinned PSPRecomp executable_ranges() changed; refusing to apply code/data boundary patch")
  endif()
  string(REPLACE "${_old}" "${_new}" _psprecomp_source "${_psprecomp_source}")
  file(WRITE "${_psprecomp_analysis}" "${_psprecomp_source}")
  message(STATUS "Applied PSPRecomp SHF_EXECINSTR code/data boundary patch")
else()
  message(STATUS "PSPRecomp SHF_EXECINSTR code/data boundary patch already present")
endif()
