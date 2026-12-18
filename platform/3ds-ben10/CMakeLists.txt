cmake_minimum_required(VERSION 3.20)
project(Ben10Native3DS LANGUAGES C CXX)

if(NOT NINTENDO_3DS)
  message(FATAL_ERROR "Configure with devkitPro's cmake/3DS.cmake toolchain")
endif()

get_filename_component(BEN10_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
include("${BEN10_ROOT}/cmake/apply_psprecomp_code_section_patch.cmake")
include("${BEN10_ROOT}/cmake/apply_psprecomp_break_patch.cmake")
include("${BEN10_ROOT}/cmake/apply_psprecomp_module_info_gp_patch.cmake")
option(PSP_BUILD_GENERIC_ISO_LAUNCHER "Build the generic user-supplied PSP ISO runtime" OFF)
option(PSP_GENERIC_AOT "Link locally generated PSPRecomp code into the generic ISO runtime" OFF)
option(PSP_GENERIC_AOT_PICA200 "Use GE-to-PICA200 submission in the generic AOT runtime" ON)
option(PSP_NEW3DS_GE_WORKER "Experiment: asynchronous GE worker on New3DS core 2" OFF)
if(PSP_NEW3DS_GE_WORKER AND (NOT PSP_GENERIC_AOT OR NOT PSP_GENERIC_AOT_PICA200))
  message(FATAL_ERROR "PSP_NEW3DS_GE_WORKER requires generic AOT with PICA200")
endif()
if(PSP_GENERIC_AOT AND NOT PSP_BUILD_GENERIC_ISO_LAUNCHER)
  message(FATAL_ERROR "PSP_GENERIC_AOT requires PSP_BUILD_GENERIC_ISO_LAUNCHER")
endif()
set(BEN10_AOT_DIR "" CACHE PATH "Directory containing PSPRecomp generated_registry.cpp and generated_unit_*.cpp")
option(BEN10_ALLOW_EMPTY_AOT_FOR_CI "Compile-check the runner with an empty generated AOT registry (never a game build)" OFF)
set(BEN10_ISO_PATH "" CACHE FILEPATH "User-owned ULUS10307 ISO (used only as build provenance)")
set(BEN10_EXPECTED_BOOT_SHA256 "" CACHE STRING "SHA-256 of BOOT.BIN used to generate this AOT build")
if(BEN10_EXPECTED_BOOT_SHA256)
  string(LENGTH "${BEN10_EXPECTED_BOOT_SHA256}" BEN10_EXPECTED_BOOT_SHA256_LENGTH)
  if(NOT BEN10_EXPECTED_BOOT_SHA256_LENGTH EQUAL 64 OR
     NOT BEN10_EXPECTED_BOOT_SHA256 MATCHES "^[0-9a-fA-F]+$")
    message(FATAL_ERROR "BEN10_EXPECTED_BOOT_SHA256 must be exactly 64 hexadecimal characters")
  endif()
elseif(PSP_GENERIC_AOT OR (NOT BEN10_ALLOW_EMPTY_AOT_FOR_CI AND NOT PSP_BUILD_GENERIC_ISO_LAUNCHER))
  message(FATAL_ERROR
    "A game 3DSX requires BEN10_EXPECTED_BOOT_SHA256 from the exact BOOT.BIN used for AOT. "
    "Only the explicitly empty CI compile-check may omit it.")
endif()
set(BEN10_LOAD_BASE "0x08804000" CACHE STRING "PSP PRX load base; must match PSPRecomp AOT generation")
set(BEN10_AOT_OPT "-Os -fno-gcse -fno-schedule-insns -fno-schedule-insns2" CACHE STRING "AOT optimization flags")
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT PSP_BUILD_GENERIC_ISO_LAUNCHER OR PSP_GENERIC_AOT)
if(NOT BEN10_AOT_DIR OR NOT EXISTS "${BEN10_AOT_DIR}/generated_registry.cpp" OR
   NOT EXISTS "${BEN10_AOT_DIR}/generated_units.hpp")
  message(FATAL_ERROR "Missing generated AOT. Run the Windows Builder first and set BEN10_AOT_DIR.")
endif()
file(GLOB BEN10_AOT_SOURCES CONFIGURE_DEPENDS "${BEN10_AOT_DIR}/generated_unit_*.cpp")
if(NOT BEN10_AOT_SOURCES AND (PSP_GENERIC_AOT OR NOT BEN10_ALLOW_EMPTY_AOT_FOR_CI))
  message(FATAL_ERROR "PSPRecomp emitted no generated_unit_*.cpp files.")
endif()
if(BEN10_ALLOW_EMPTY_AOT_FOR_CI AND NOT BEN10_AOT_SOURCES)
  message(WARNING "Building a compile-only runner with no game AOT; this artifact cannot boot Ben 10.")
endif()
if(NOT BEN10_EXPECTED_BOOT_SHA256 AND BEN10_AOT_SOURCES)
  message(FATAL_ERROR
    "Generated game AOT is present but BEN10_EXPECTED_BOOT_SHA256 is empty. "
    "Refusing to produce a 3DSX that can run against an unrelated ISO.")
endif()
list(APPEND BEN10_AOT_SOURCES "${BEN10_AOT_DIR}/generated_registry.cpp")
endif()

set(BEN10_P3P3DS_ROOT "${BEN10_ROOT}/third_party/P3P3DS")
if(NOT EXISTS "${BEN10_P3P3DS_ROOT}/cmake/p3p3ds_sources.cmake")
  message(FATAL_ERROR "Pinned P3P3DS submodule is missing; initialize submodules recursively.")
endif()
include("${BEN10_ROOT}/cmake/apply_psp_thread_lifecycle_patch.cmake")
include("${BEN10_ROOT}/cmake/apply_psp_io_safety_patch.cmake")
include("${BEN10_ROOT}/cmake/apply_psp_iso_bounds_patch.cmake")
if(PSP_BUILD_GENERIC_ISO_LAUNCHER)
  option(PSP_VFPU_V13 "Fast default destination prefix" OFF)
  option(PSP_GE_V38 "GPU-resident medium geometry tier" OFF)
  option(PSP_V40_NO_EPOCHS "Disable RAM write instrumentation for V40 A/B control" OFF)
  option(PSP_GE_V55 "Stable texture intervals" OFF)
  option(PSP_GE_V54 "Mixed GE runs" OFF)
  option(PSP_GE_V53 "Direct index emission" OFF)
  option(PSP_GE_V50 "Matrix index fusion" OFF)
  option(PSP_GE_V49 "Direct DMA" OFF)
  option(PSP_GE_V48 "Adaptive pacing and audio" OFF)
  option(PSP_GE_V47 "Extended geometry cache" OFF)
  option(PSP_GE_V46 "Matrix runs and GE timing" OFF)
  option(PSP_GE_V45 "Exact GE register runs, set-associative AOT dispatch and native audio queue" OFF)
  option(PSP_GE_V44 "Fused vertex conversion and staggered texture validation" OFF)
  option(PSP_V44_EFFECTS "Experimental reduced translucent effects" OFF)
  option(PSP_GE_V43 "Bounded fast texture revalidation and late pacing" OFF)
  option(PSP_GE_V42 "Exact CLUT reuse and optional performance quality" OFF)
  option(PSP_V42_FAST "Half-size targets and simplified model lighting" OFF)
  option(PSP_GE_V41 "Exact GE command paths and timed AOT profile" OFF)
  option(PSP_V41_EXPERIMENT_EPOCHS "Experimental V41 texture page proofs" OFF)
  option(PSP_V41_DROP_DEGENERATE "Experimental duplicate-index triangle removal" OFF)
  option(PSP_GE_V40 "Exact write epochs, batched state comparison and hot AOT dispatch" OFF)
  option(PSP_GE_V39 "Native prepared geometry, material templates and core 2 read-ahead" OFF)
  option(PSP_GE_V36 "Exact texture identity memo and fast scanout" OFF)
  option(PSP_GE_V35 "GPU-resident model vertices and direct index batches" OFF)
  option(PSP_GE_V34 "Exact GE state reuse, larger arena and AOT sampling" OFF)
  option(PSP_GE_V33 "Resident native bank and selective GPU texture recovery" OFF)
  option(PSP_GE_V32 "Offline native texture cache and exact upload optimization" OFF)
  option(PSP_GE_V31 "PICA200 texture allocation recovery and diagnostics" OFF)
  option(PSP_GE_V30 "Direct PICA200 framebuffer backend and loose resources" OFF)
  option(PSP_GE_V29 "Exact dense texels and GPU target diagnostics" OFF)
  option(PSP_GE_V28 "Early native admission and progress diagnostics" OFF)
  option(PSP_GE_V27 "Adaptive native admission and exact fragment shortcuts" OFF)
  option(PSP_GE_V26 "Reusable decoded texture working set" OFF)
  option(PSP_GE_V25 "Selective target synchronization and savedata telemetry" OFF)
  option(PSP_GE_V24 "V24 bounded GE batch coalescing and opt-in diagnostic profiling" OFF)
  option(PSP_GE_V23 "Exact sprite row and depth pretest; selectable scanout-only control" OFF)
  option(PSP_GE_V22 "Exact scanout reuse and synchronous texture memo" OFF)
  option(PSP_GE_V20 "Exact texture reuse and skip discarded native work" OFF)
  option(PSP_GE_V18 "Extended bounded native batch capacity" OFF)
  option(PSP_GE_V14 "Reuse converted strip/fan vertices" OFF)
  option(PSP_MEDIA_V15 "Reuse codec packets and video chroma" OFF)
  option(PSP_NATIVE_V19 "Apply precision-safe native optimization to launcher and exclude AOT from LTO" OFF)
  option(PSP_NATIVE_LTO_V16 "Native runtime link-time optimization" OFF)
  foreach(feature PSP_VFPU_V13 PSP_GE_V14 PSP_MEDIA_V15 PSP_GE_V18 PSP_GE_V20)
    if(${feature})
      add_compile_definitions(${feature}=1)
    endif()
  endforeach()
  if(PSP_VFPU_V13)
    include("${BEN10_ROOT}/cmake/apply_psp_vfpu_v13_patch.cmake")
  endif()
  option(PSP_RESOURCE_PACK_V8 "Indexed local resource archive" OFF)
  option(PSP_TEXTURE_V9 "Exact snapshot fast texture keys" OFF)
  option(PSP_CACHE_V11 "Reuse contiguous reads" OFF)
  if(PSP_TEXTURE_V9)
    add_compile_definitions(PSP_TEXTURE_V9=1)
  endif()
  if(PSP_CACHE_V11)
    add_compile_definitions(PSP_CACHE_V11=1)
  endif()
  option(PSP_NATIVE_OPT_V10 "Optimize native hot code" OFF)
  if(PSP_RESOURCE_PACK_V8)
    add_compile_definitions(PSP_RESOURCE_PACK_V8=1)
    include("${BEN10_ROOT}/cmake/apply_psp_resource_pack_patch.cmake")
  endif()
  option(PSP_ISO_CACHE "Bounded read-only ISO block cache" OFF)
  set(PSP_ISO_CACHE_MIB "2" CACHE STRING "ISO cache limit (2, 4, 8 or 16 MiB)")
  if(NOT PSP_ISO_CACHE_MIB MATCHES "^(2|4|8|16)$")
    message(FATAL_ERROR "PSP_ISO_CACHE_MIB must be 2, 4, 8 or 16")
  endif()
  math(EXPR _iso_cache_sets "${PSP_ISO_CACHE_MIB} * 16")
  include("${BEN10_ROOT}/cmake/apply_psp_iso_cache_patch.cmake")
  include("${BEN10_ROOT}/cmake/apply_psp_iso_plan_patch.cmake")
  option(PSP_ISO_PLAN_V6 "Offline ISO hot-block plan and bounded trace" OFF)
  if(PSP_ISO_PLAN_V6)
    if(NOT PSP_ISO_CACHE)
      message(FATAL_ERROR "PSP_ISO_PLAN_V6 requires PSP_ISO_CACHE")
    endif()
    add_compile_definitions(PSP_ISO_PLAN_V6=1)
  endif()
  if(PSP_ISO_CACHE)
    add_compile_definitions(PSP_ISO_CACHE=1 PSP_ISO_CACHE_SETS=${_iso_cache_sets})
  endif()
  option(PSP_GPU_FIRST_V5 "Experimental shared native/EDRAM geometry and guaranteed no-effect elimination" OFF)
  if(PSP_GPU_FIRST_V5)
    add_compile_definitions(PSP_GPU_FIRST_V5=1)
  endif()
  option(PSP_FAST_GRAPHICS "Reduce opaque 3D fragment shading cost; preserve UI and depth" ON)
  if(PSP_FAST_GRAPHICS)
    add_compile_definitions(PSP_FAST_GRAPHICS=1)
  endif()
  include("${BEN10_ROOT}/cmake/apply_psp_mpeg_decoder_patch.cmake")
  # Bound the decoded instruction cache on memory-constrained systems.
  # Consecutive PCs occupy distinct slots; both branch and delay slot remain valid.
  # Every fetch still verifies the actual guest word (self-modifying code).
  set(_interp_h "${BEN10_P3P3DS_ROOT}/core/include/p3p3ds/interpreter.hpp")
  set(_interp_cpp "${BEN10_P3P3DS_ROOT}/core/src/interpreter.cpp")
  file(READ "${_interp_h}" _ih)
  file(READ "${_interp_cpp}" _ic)
  if(NOT _ih MATCHES "hot_decode_")
    set(_ih_old [=[    std::unordered_map<std::uint32_t, Cached> cache_;]=])
    set(_ih_new [=[    struct HotDecode { std::uint32_t pc{}; bool valid{}; Cached node{}; };
    using DecodeTable = std::array<HotDecode, 8192>;
    std::unique_ptr<DecodeTable> hot_decode_;]=])
    string(FIND "${_ih}" "${_ih_old}" _ih_offset)
    if(_ih_offset EQUAL -1)
      message(FATAL_ERROR "Pinned interpreter header no longer matches hot-decode patch.")
    endif()
    string(REPLACE "${_ih_old}" "${_ih_new}" _ih "${_ih}")
    string(REPLACE "#include <cstdint>" "#include <array>\n#include <memory>\n#include <cstdint>" _ih "${_ih}")
    file(WRITE "${_interp_h}" "${_ih}")
  endif()
  if(NOT _ic MATCHES "hot_decode_")
    set(_ic_old [=[    const std::uint32_t word = memory.load32(pc);
    auto [it, inserted] = cache_.try_emplace(pc);
    if (inserted || it->second.word != word) {
        it->second.word = word;
        it->second.decoded = psprecomp::decode_allegrex(word);
    }
    return it->second.decoded;]=])
    set(_ic_new [=[    const std::uint32_t word = memory.aot_load32(pc);
    if (!hot_decode_) hot_decode_ = std::make_unique<DecodeTable>();
    auto &hot = (*hot_decode_)[(pc >> 2u) & (hot_decode_->size() - 1u)];
    if (!hot.valid || hot.pc != pc || hot.node.word != word) {
        hot.node.decoded = psprecomp::decode_allegrex(word);
        hot.node.word = word;
        hot.pc = pc;
        hot.valid = true;
    }
    return hot.node.decoded;]=])
    string(FIND "${_ic}" "${_ic_old}" _ic_offset)
    if(_ic_offset EQUAL -1)
      message(FATAL_ERROR "Pinned interpreter implementation no longer matches hot-decode patch.")
    endif()
    string(REPLACE "${_ic_old}" "${_ic_new}" _ic "${_ic}")
    set(_bounds_old [=[    const std::uint64_t start = executed_;
    while (executed_ - start < max_instructions) {]=])
    set(_bounds_new [=[    const std::uint64_t start = executed_;
    const auto &memory = rt.memory();
    const auto ram_limit = memory.size() - 4u;
    while (executed_ - start < max_instructions) {]=])
    string(REPLACE "${_bounds_old}" "${_bounds_new}" _ic "${_ic}")
    string(REPLACE "if (!rt.memory().contains(ctx.pc, 4u)) {" "if ((psprecomp::GuestMemory::canonical(ctx.pc) - psprecomp::GuestMemory::kPhysicalBase > ram_limit) && !memory.contains(ctx.pc, 4u)) {" _ic "${_ic}")
    string(REPLACE "unordered_map node references stay valid across the second decode." "Adjacent instruction addresses have distinct cache slots." _ic "${_ic}")
    file(WRITE "${_interp_cpp}" "${_ic}")
  endif()
  # Direct texture reads retain the checked path for wrapped EDRAM.
  set(_geometry_cpp "${BEN10_P3P3DS_ROOT}/core/src/ge/geometry.cpp")
  file(READ "${_geometry_cpp}" _geometry)
  if(NOT _geometry MATCHES "PSP_GENERIC_DIRECT_TEXEL")
    set(_geometry_old [=[    if (!memory.contains(a, bpp >= 16 ? bpp / 8u : 1u)) return {0, 0, 0, 0};
    std::uint32_t raw;
    switch (bpp) {
    case 4: raw = (memory.load8(a) >> ((xbits & 4u) ? 4 : 0)) & 0xF; break;
    case 8: raw = memory.load8(a); break;
    case 16: raw = memory.load16(a); break;
    default: raw = memory.load32(a); break;
    }
]=])
    set(_geometry_new [=[    // PSP_GENERIC_DIRECT_TEXEL: one bounds check for contiguous guest data.
    const std::uint32_t bytes = bpp >= 16 ? bpp / 8u : 1u;
    const auto *p = memory.raw_pointer(a, bytes);
    std::uint32_t raw;
    if (p != nullptr) {
        raw = p[0];
        if (bytes >= 2) raw |= static_cast<std::uint32_t>(p[1]) << 8u;
        if (bytes == 4) raw |= (static_cast<std::uint32_t>(p[2]) << 16u) |
                               (static_cast<std::uint32_t>(p[3]) << 24u);
        if (bpp == 4) raw = (raw >> ((xbits & 4u) ? 4 : 0)) & 0xF;
    } else {
        if (!memory.contains(a, bytes)) return {0, 0, 0, 0};
        switch (bpp) {
        case 4: raw = (memory.load8(a) >> ((xbits & 4u) ? 4 : 0)) & 0xF; break;
        case 8: raw = memory.load8(a); break;
        case 16: raw = memory.load16(a); break;
        default: raw = memory.load32(a); break;
        }
    }
]=])
    string(FIND "${_geometry}" "${_geometry_old}" _geometry_offset)
    if(_geometry_offset EQUAL -1)
      message(FATAL_ERROR "Pinned GE texel source no longer matches direct-read patch.")
    endif()
    string(REPLACE "${_geometry_old}" "${_geometry_new}" _geometry "${_geometry}")
    file(WRITE "${_geometry_cpp}" "${_geometry}")
  endif()
  # Reject occluded fragments before interpolation/texture sampling. Clear
  # operations, disabled depth tests and invalid depth pointers keep old path.
  set(_sw_cpp "${BEN10_P3P3DS_ROOT}/core/src/ge/software_renderer.cpp")
  file(READ "${_sw_cpp}" _sw)
  if(NOT _sw MATCHES "PSP_GENERIC_EARLY_DEPTH")
    set(_sw_old [=[    auto sprite = [&](const Vertex &a, const Vertex &b) {]=])
    set(_sw_new [=[    // PSP_GENERIC_EARLY_DEPTH: read-only equivalent of write_pixel's test.
    const bool early_depth = c.enabled(0x23) && !(c.r(0xD3) & 1u);
    const auto depth_function = c.r(0xDE);
    auto depth_pass = [&](std::int32_t x, std::int32_t y, float z) {
        if (!early_depth || x < 0 || y < 0) return true;
        const auto *dp = pixel_ptr(c, target.depth_address +
            (static_cast<std::uint32_t>(y) * target.depth_stride + static_cast<std::uint32_t>(x)) * 2u, 2u);
        if (!dp) return true;
        std::uint16_t dz;
        std::memcpy(&dz, dp, 2);
        const auto zi = static_cast<std::uint16_t>(std::clamp(z, 0.0f, 65535.0f));
        return compare(depth_function, zi, dz);
    };
    auto sprite = [&](const Vertex &a, const Vertex &b) {]=])
    string(FIND "${_sw}" "${_sw_old}" _sw_offset)
    if(_sw_offset EQUAL -1)
      message(FATAL_ERROR "Pinned software rasterizer no longer matches depth patch.")
    endif()
    string(REPLACE "${_sw_old}" "${_sw_new}" _sw "${_sw}")
    string(REPLACE "                const float u = a.u + (x + 0.5f - a.x) * du, v = a.v + (y + 0.5f - a.y) * dv;" "                if (!depth_pass(x,y,b.z)) continue;\n                const float u = a.u + (x + 0.5f - a.x) * du, v = a.v + (y + 0.5f - a.y) * dv;" _sw "${_sw}")
    string(REPLACE "                std::array<std::uint8_t, 4> color = d.color;" "                const float z = w0 * a.z + w1 * b.z + w2 * d.z;\n                if (!depth_pass(x,y,z)) continue;\n                std::array<std::uint8_t, 4> color = d.color;" _sw "${_sw}")
    string(REPLACE "                float u, v;\n                if (layout.through)" "                float u=0.0f, v=0.0f;\n                if (tex == nullptr) {}\n                else if (layout.through)" _sw "${_sw}")
    string(REPLACE "shade(c, tex, color, u, v), w0 * a.z + w1 * b.z + w2 * d.z, stats_);" "shade(c, tex, color, u, v), z, stats_);" _sw "${_sw}")
    file(WRITE "${_sw_cpp}" "${_sw}")
  endif()
  # Capture sparse work-in-progress checkpoints even when the guest is
  # inside a long synchronous GE call and no display VBlank occurs.
  file(READ "${_sw_cpp}" _sw)
  if(NOT _sw MATCHES "PSP_GENERIC_GE_WORK")
    string(REPLACE "#include <cstring>" "#include <cstring>\n#include <cstdio>" _sw "${_sw}")
    set(_sw_count [=[    ++stats_.prims;]=])
    set(_sw_meter [=[    ++stats_.prims;
    // PSP_GENERIC_GE_WORK
    if ((stats_.prims & 8191u) == 0u) {
        if (std::FILE *report = std::fopen("sdmc:/3ds/psp-iso/boot-report.txt", "a")) {
            std::fprintf(report, "ge_work=prims:%llu vertices:%llu pixels:%llu\n",
                static_cast<unsigned long long>(stats_.prims),
                static_cast<unsigned long long>(stats_.vertices),
                static_cast<unsigned long long>(stats_.pixels));
            std::fclose(report);
        }
    }]=])
    string(REPLACE "${_sw_count}" "${_sw_meter}" _sw "${_sw}")
    file(WRITE "${_sw_cpp}" "${_sw}")
  endif()
  # Double-buffered PSP games alternate addresses every frame. Do not let
  # verbose console output consume ARM11 time in a normal launcher build.
  set(_display_cpp "${BEN10_P3P3DS_ROOT}/core/src/hle/display.cpp")
  file(READ "${_display_cpp}" _display)
  if(NOT _display MATCHES "PSP_GENERIC_QUIET_SCANOUT")
    string(REPLACE "                std::cout << \"[DISPLAY] PSP framebuffer request: addr=0x\"" "                // PSP_GENERIC_QUIET_SCANOUT\n                if (rt.frontier_diagnostics) std::cout << \"[DISPLAY] PSP framebuffer request: addr=0x\"" _display "${_display}")
    file(WRITE "${_display_cpp}" "${_display}")
  endif()
  # Validated contiguous render target spans avoid two guest mapping calls
  # per pixel, without ever crossing guest RAM/EDRAM allocation boundaries.
  file(READ "${_sw_cpp}" _sw)
  if(NOT _sw MATCHES "PSP_GENERIC_TARGET_SPANS")
    string(REPLACE "    std::int32_t x1{}, y1{}, x2{}, y2{}; // inclusive scissor" "    std::int32_t x1{}, y1{}, x2{}, y2{}; // inclusive scissor\n    // PSP_GENERIC_TARGET_SPANS\n    std::uint8_t *color_base{}, *depth_base{};" _sw "${_sw}")
    set(_cp_old [=[    auto *cp = pixel_ptr(c, t.color_address + (static_cast<std::uint32_t>(y) * t.color_stride + static_cast<std::uint32_t>(x)) * bpp, bpp);
    if (cp == nullptr) return;
    auto *dp = pixel_ptr(c, t.depth_address + (static_cast<std::uint32_t>(y) * t.depth_stride + static_cast<std::uint32_t>(x)) * 2u, 2u);]=])
    set(_cp_new [=[    const auto co = (static_cast<std::uint32_t>(y) * t.color_stride + static_cast<std::uint32_t>(x)) * bpp;
    auto *cp = t.color_base ? t.color_base + co : pixel_ptr(c, t.color_address + co, bpp);
    if (cp == nullptr) return;
    const auto doff = (static_cast<std::uint32_t>(y) * t.depth_stride + static_cast<std::uint32_t>(x)) * 2u;
    auto *dp = t.depth_base ? t.depth_base + doff : pixel_ptr(c, t.depth_address + doff, 2u);]=])
    string(FIND "${_sw}" "${_cp_old}" _cp_offset)
    if(_cp_offset EQUAL -1)
      message(FATAL_ERROR "Pinned software rasterizer no longer matches render target patch.")
    endif()
    string(REPLACE "${_cp_old}" "${_cp_new}" _sw "${_sw}")
    set(_span_old [=[    if (target.color_stride == 0u) return;]=])
    set(_span_new [=[    if (target.color_stride == 0u) return;
    if (target.x2 >= 0 && target.y2 >= 0) {
        const auto span_for = [&](std::uint32_t stride, std::uint32_t bytes) {
            return (static_cast<std::uint64_t>(target.y2) * stride +
                    static_cast<std::uint32_t>(target.x2) + 1u) * bytes;
        };
        const auto color_span = span_for(target.color_stride, target.format == 3 ? 4u : 2u);
        const auto depth_span = span_for(target.depth_stride, 2u);
        if (color_span <= 0xFFFFFFFFull && static_cast<std::uint64_t>(target.color_address) + color_span <= 0x100000000ull)
            target.color_base = memory.raw_pointer(target.color_address, static_cast<std::size_t>(color_span));
        if (depth_span <= 0xFFFFFFFFull && static_cast<std::uint64_t>(target.depth_address) + depth_span <= 0x100000000ull)
            target.depth_base = memory.raw_pointer(target.depth_address, static_cast<std::size_t>(depth_span));
    }]=])
    string(REPLACE "${_span_old}" "${_span_new}" _sw "${_sw}")
    set(_depth_old [=[        if (!early_depth || x < 0 || y < 0) return true;
        const auto *dp = pixel_ptr(c, target.depth_address +
            (static_cast<std::uint32_t>(y) * target.depth_stride + static_cast<std::uint32_t>(x)) * 2u, 2u);]=])
    set(_depth_new [=[        if (!early_depth || x < 0 || y < 0 || x > target.x2 || y > target.y2) return true;
        const auto doff = (static_cast<std::uint32_t>(y) * target.depth_stride + static_cast<std::uint32_t>(x)) * 2u;
        const auto *dp = target.depth_base ? target.depth_base + doff : pixel_ptr(c, target.depth_address + doff, 2u);]=])
    string(REPLACE "${_depth_old}" "${_depth_new}" _sw "${_sw}")
    file(WRITE "${_sw_cpp}" "${_sw}")
  endif()
  include("${BEN10_ROOT}/cmake/apply_psp_live_texel_patch.cmake")
  include("${BEN10_ROOT}/cmake/apply_psp_shared_geometry_patch.cmake")
  if(PSP_FAST_GRAPHICS)
    include("${BEN10_ROOT}/cmake/apply_psp_fast_graphics_patch.cmake")
  endif()
  option(PSP_RASTER_V7 "Conservative row clipping and opaque sprite spans" OFF)
  if(PSP_RASTER_V7 AND NOT PSP_FAST_GRAPHICS)
    message(FATAL_ERROR "PSP_RASTER_V7 requires PSP_FAST_GRAPHICS")
  endif()
  if(PSP_FAST_GRAPHICS)
    include("${BEN10_ROOT}/cmake/apply_psp_raster_v7_patch.cmake")
  endif()
  if(PSP_GE_V20)
    include("${BEN10_ROOT}/cmake/apply_psp_raster_v20_patch.cmake")
  endif()
  if(PSP_GE_V22)
    add_compile_definitions(PSP_GE_V22=1)
    if(NOT PSP_NEW3DS_GE_WORKER)
      add_compile_definitions(PSP_V22_TEXEL_MEMO=1)
    endif()
    include("${BEN10_ROOT}/cmake/apply_psp_performance_v22_patch.cmake")
  endif()
  if(PSP_GE_V23)
    if(NOT PSP_GE_V22 OR NOT PSP_FAST_GRAPHICS)
      message(FATAL_ERROR "V23 requires V22 and the fast rasterizer")
    endif()
    add_compile_definitions(PSP_GE_V23=1)
    if(NOT PSP_NEW3DS_GE_WORKER)
      add_compile_definitions(PSP_V23_SPRITE_ROW=1)
    endif()
    include("${BEN10_ROOT}/cmake/apply_psp_raster_v23_patch.cmake")
  endif()
  if(PSP_GE_V24)
    if(NOT PSP_GE_V23 OR NOT PSP_GE_V20)
      message(FATAL_ERROR "V24 requires V23 and V20")
    endif()
    add_compile_definitions(PSP_GE_V24=1)
    if(NOT PSP_NEW3DS_GE_WORKER)
      add_compile_definitions(PSP_V24_AUDIT=1)
    endif()
    include("${BEN10_ROOT}/cmake/apply_psp_v24_audit_patch.cmake")
  endif()
  if(PSP_GE_V25)
    if(NOT PSP_GE_V24)
      message(FATAL_ERROR "V25 requires V24")
    endif()
    add_compile_definitions(PSP_GE_V25=1)
    if(NOT PSP_NEW3DS_GE_WORKER)
      add_compile_definitions(PSP_V25_SYNC=1)
    endif()
    include("${BEN10_ROOT}/cmake/apply_psp_v25_save_patch.cmake")
  endif()
  if(PSP_GE_V26)
    if(NOT PSP_GE_V25)
      message(FATAL_ERROR "V26 requires V25")
    endif()
    add_compile_definitions(PSP_GE_V26=1)
    if(NOT PSP_NEW3DS_GE_WORKER)
      add_compile_definitions(PSP_V26_TEXTURE_CACHE=1)
    endif()
    include("${BEN10_ROOT}/cmake/apply_psp_texture_v26_patch.cmake")
  endif()
  if(PSP_GE_V27)
    if(NOT PSP_GE_V26)
      message(FATAL_ERROR "V27 requires V26")
    endif()
    add_compile_definitions(PSP_GE_V27=1)
    include("${BEN10_ROOT}/cmake/apply_psp_raster_v27_patch.cmake")
  endif()
  if(PSP_GE_V28)
    if(NOT PSP_GE_V27)
      message(FATAL_ERROR "V28 requires V27")
    endif()
    add_compile_definitions(PSP_GE_V28=1)
  endif()
  if(PSP_GE_V29)
    if(NOT PSP_GE_V28)
      message(FATAL_ERROR "V29 requires V28")
    endif()
    add_compile_definitions(PSP_GE_V29=1)
    include("${BEN10_ROOT}/cmake/apply_psp_shade_v29_patch.cmake")
  endif()
  if(PSP_GE_V30)
    if(NOT PSP_GE_V29)
      message(FATAL_ERROR "V30 requires V29")
    endif()
    add_compile_definitions(PSP_GE_V30=1)
  endif()
  if(PSP_RASTER_V7)
    add_compile_definitions(PSP_RASTER_V7=1)
  endif()
  # PSP GE regular CALL has two hardware return registers. Extra regular
  # calls are ignored (SIGNAL calls are a separate firmware mechanism).
  # Advance non-indexed vertices by all morph targets, not just one.
  set(_ge_compat_cpp "${BEN10_P3P3DS_ROOT}/core/src/hle/ge.cpp")
  file(READ "${_ge_compat_cpp}" _ge_compat)
  if(NOT _ge_compat MATCHES "PSP_GENERIC_GE_CALL_DEPTH")
    string(REPLACE "        if(l.call_stack.size()>=32) { rt.stop(\"GE call stack overflow\"); return; }" "        // PSP_GENERIC_GE_CALL_DEPTH\n        if(l.call_stack.size()>=2u) break;" _ge_compat "${_ge_compat}")
    string(REPLACE "        else state_.vertex+=count*layout.size;" "        else state_.vertex+=count*layout.size*(layout.through?1u:std::max<std::uint32_t>(1u,layout.morphs));" _ge_compat "${_ge_compat}")
    file(WRITE "${_ge_compat_cpp}" "${_ge_compat}")
  endif()
  # The BBOX command consumes vertex/index data even if the object remains
  # visible. Use conservative XY frustum rejection for ordinary eight-corner
  # boxes; uncertain formats remain visible (never drop ambiguous geometry).
  file(READ "${_ge_compat_cpp}" _ge_compat)
  if(NOT _ge_compat MATCHES "PSP_GENERIC_BBOX")
    string(REPLACE "#include <cstring>" "#include <cstring>\n#include <cmath>" _ge_compat "${_ge_compat}")
    set(_bb_old [=[    case 0x07: l.bbox_failed=false; break; // [INFERRED] bounding boxes treated as visible]=])
    set(_bb_new [=[    case 0x07: { // PSP_GENERIC_BBOX
        l.bbox_failed=false;
        const auto count=arg&0xFFFFu;
        if(!count) break;
        const auto layout=ge::vertex_layout(regs_.reg[0x12]);
        const auto stride=layout.size*(layout.through?1u:std::max<std::uint32_t>(1u,layout.morphs));
        const auto index_bytes=layout.index_format==1u?1u:2u;
        const bool valid=layout.index_format?
            mem.contains(state_.vertex,std::max<std::uint32_t>(1u,stride)) && mem.contains(state_.index,count*index_bytes):
            stride!=0u && mem.contains(state_.vertex,count*stride);
        if(!valid) break;
        if(count==8u && !layout.through && !layout.index_format &&
           !layout.weights && layout.morphs==1u && layout.pos_format) {
            std::vector<ge::ScreenVertex> corners;
            ge::decode_screen_vertices(mem,regs_,count,state_.vertex,state_.index,corners);
            const auto reg=[&](unsigned n){return regs_.reg[n]&0xFFFFFFu;};
            const float sx=std::fabs(ge::ge_float(reg(0x42))), sy=std::fabs(ge::ge_float(reg(0x43)));
            const float cx=ge::ge_float(reg(0x45))-static_cast<float>(reg(0x4C)&0xFFFFu)/16.0f;
            const float cy=ge::ge_float(reg(0x46))-static_cast<float>(reg(0x4D)&0xFFFFu)/16.0f;
            bool left=true,right=true,above=true,below=true;
            bool certain=corners.size()==8u && std::isfinite(sx) && std::isfinite(sy) &&
                std::isfinite(cx) && std::isfinite(cy) && sx>0.0f && sy>0.0f;
            for(const auto &v:corners) {
                if(v.clipped || !std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.w) || v.w<=0.0f) {
                    certain=false; break;
                }
                left &= v.x<cx-sx-1.0f; right &= v.x>cx+sx+1.0f;
                above &= v.y<cy-sy-1.0f; below &= v.y>cy+sy+1.0f;
            }
            l.bbox_failed=certain && (left||right||above||below);
        }
        if(layout.index_format) state_.index+=count*index_bytes;
        else state_.vertex+=count*stride;
        break;
    }]=])
    string(FIND "${_ge_compat}" "${_bb_old}" _bb_offset)
    if(_bb_offset EQUAL -1)
      message(FATAL_ERROR "Pinned GE bounding box source no longer matches patch.")
    endif()
    string(REPLACE "${_bb_old}" "${_bb_new}" _ge_compat "${_ge_compat}")
    file(WRITE "${_ge_compat_cpp}" "${_ge_compat}")
  endif()
  # Record the exact command address in long render workloads. This
  # distinguishes a busy real scene from a cyclic/misaddressed GE list.
  file(READ "${_ge_compat_cpp}" _ge_compat)
  if(NOT _ge_compat MATCHES "PSP_GENERIC_GE_TRACE")
    set(_trace_old [=[        if(!skip_rasterization) renderer_->draw(mem,regs_,static_cast<ge::Prim>(type),count,state_.vertex,state_.index);]=])
    set(_trace_new [=[        // PSP_GENERIC_GE_TRACE
        if(!skip_rasterization) {
            renderer_->draw(mem,regs_,static_cast<ge::Prim>(type),count,state_.vertex,state_.index);
            const auto prims=renderer_->stats().prims;
            if ((prims&4095u)==0u) {
#ifdef __3DS__
                auto *log=std::fopen("sdmc:/3ds/psp-iso/boot-report.txt","a");
#else
                auto *log=stderr;
#endif
                if(log) {
                    std::fprintf(log,"ge_trace=prims:%llu list:%u pc:%08lX stall:%08lX start:%08lX offset:%08lX stack:%u commands:%llu vertex:%08lX type:%u count:%u\n",
                        static_cast<unsigned long long>(prims),static_cast<unsigned>(l.id),
                        static_cast<unsigned long>(l.pc),static_cast<unsigned long>(l.stall_address),
                        static_cast<unsigned long>(l.list_address),static_cast<unsigned long>(state_.offset),
                        static_cast<unsigned>(l.call_stack.size()),static_cast<unsigned long long>(l.commands),
                        static_cast<unsigned long>(state_.vertex),static_cast<unsigned>(type),static_cast<unsigned>(count));
#ifdef __3DS__
                    std::fclose(log);
#else
                    std::fflush(log);
#endif
                }
            }
        }]=])
    string(REPLACE "${_trace_old}" "${_trace_new}" _ge_compat "${_ge_compat}")
    file(WRITE "${_ge_compat_cpp}" "${_ge_compat}")
  endif()
  # OFFSETADDR starts at zero for a newly enqueued list, and is restored
  # when that list resumes. BASE/register state remains global.
  set(_ge_header "${BEN10_P3P3DS_ROOT}/core/include/p3p3ds/hle/ge.hpp")
  file(READ "${_ge_header}" _ge_h)
  if(NOT _ge_h MATCHES "list_offset")
    string(REPLACE "    std::uint32_t previous{}, finish_token{};" "    std::uint32_t previous{}, finish_token{}, list_offset{};" _ge_h "${_ge_h}")
    file(WRITE "${_ge_header}" "${_ge_h}")
  endif()
  file(READ "${_ge_compat_cpp}" _ge_compat)
  if(NOT _ge_compat MATCHES "PSP_GENERIC_LIST_OFFSET")
    string(REPLACE "        if(l.status==GeStatus::Paused) return;" "        if(l.status==GeStatus::Paused) return;\n        // PSP_GENERIC_LIST_OFFSET\n        state_.offset=l.list_offset;" _ge_compat "${_ge_compat}")
    string(REPLACE "            execute(rt,l,word);\n            l.previous=op;" "            execute(rt,l,word);\n            l.list_offset=state_.offset;\n            l.previous=op;" _ge_compat "${_ge_compat}")
    file(WRITE "${_ge_compat_cpp}" "${_ge_compat}")
  endif()
  # Generic dispatches are sparse (HLE and dynamic exports). A conservative
  # presence filter avoids a map/table function call on most interpreted PCs.
  # Low address bits are alias-invariant; collisions only cause extra lookups.
  set(_rh_path "${BEN10_P3P3DS_ROOT}/recomp/PSPRecomp/include/psprecomp/runtime.hpp")
  set(_rc_path "${BEN10_P3P3DS_ROOT}/recomp/PSPRecomp/src/runtime.cpp")
  file(READ "${_rh_path}" _rh)
  file(READ "${_rc_path}" _rc)
  if(NOT _rh MATCHES "function_presence_")
    set(_has_old [=[[nodiscard]] bool has_function(std::uint32_t address) const;]=])
    set(_has_new [=[[nodiscard]] bool has_function(std::uint32_t address) const {
        const auto slot = (address >> 2u) & 16383u;
        return (function_presence_[slot >> 5u] & (1u << (slot & 31u))) != 0u
            && lookup_function(address) != nullptr;
    }]=])
    string(FIND "${_rh}" "${_has_old}" _has_offset)
    if(_has_offset EQUAL -1)
      message(FATAL_ERROR "Pinned runtime header no longer matches presence-filter patch.")
    endif()
    string(REPLACE "${_has_old}" "${_has_new}" _rh "${_rh}")
    string(REPLACE "std::unordered_map<std::uint32_t, FunctionEntry> functions_;" "std::unordered_map<std::uint32_t, FunctionEntry> functions_;\n    std::array<std::uint32_t, 512> function_presence_{};" _rh "${_rh}")
    string(REPLACE "bool stopped() const noexcept;" "bool stopped() const noexcept { return stopped_; }" _rh "${_rh}")
    file(WRITE "${_rh_path}" "${_rh}")
  endif()
  if(NOT _rc MATCHES "function_presence_")
    set(_reg_old [=[    functions_[address] = FunctionEntry{function, std::move(name)};]=])
    set(_reg_new [=[    functions_[address] = FunctionEntry{function, std::move(name)};
    const auto presence_slot = (address >> 2u) & 16383u;
    function_presence_[presence_slot >> 5u] |= 1u << (presence_slot & 31u);]=])
    string(FIND "${_rc}" "${_reg_old}" _reg_offset)
    if(_reg_offset EQUAL -1)
      message(FATAL_ERROR "Pinned runtime registration no longer matches presence-filter patch.")
    endif()
    string(REPLACE "${_reg_old}" "${_reg_new}" _rc "${_rc}")
    string(REPLACE "bool Runtime::has_function(std::uint32_t address) const { return lookup_function(address) != nullptr; }" "" _rc "${_rc}")
    string(REPLACE "bool Runtime::stopped() const noexcept { return stopped_; }" "" _rc "${_rc}")
    file(WRITE "${_rc_path}" "${_rc}")
  endif()
  # Interrupt-context GE callbacks must run the guest handler even when no
  # AOT function is linked. Keep the existing isolated context, stack and
  # instruction budget; dispatch HLE imports through registered trampolines.
  set(_ge_src "${BEN10_P3P3DS_ROOT}/core/src/hle/ge.cpp")
  file(READ "${_ge_src}" _ge_code)
  if(NOT _ge_code MATCHES "Interpreter isolated_callback_interpreter")
    set(_ge_anchor [=[    while (callback_ctx.pc!=0x20 && !rt.stopped() && budget--) {
        const auto pc=callback_ctx.pc;
        if (!rt.invoke_isolated_aot(pc,callback_ctx)) {]=])
    set(_ge_replacement [=[    p3p3ds::Interpreter isolated_callback_interpreter;
    while (callback_ctx.pc!=0x20 && !rt.stopped() && budget--) {
        const auto pc=callback_ctx.pc;
        if (!rt.invoke_isolated_aot(pc,callback_ctx)) {
            // Step one guest instruction (including a MIPS delay slot)
            // and let the outer loop dispatch any HLE import or return.
            if ((pc & 3u) == 0u && rt.memory().contains(pc,4u)) {
                isolated_callback_interpreter.step(rt, callback_ctx);
                continue;
            }]=])
    string(FIND "${_ge_code}" "${_ge_anchor}" _ge_anchor_offset)
    if(_ge_anchor_offset EQUAL -1)
      message(FATAL_ERROR "Pinned GE callback source no longer matches interpreter compatibility patch.")
    endif()
    string(REPLACE "${_ge_anchor}" "${_ge_replacement}" _ge_code "${_ge_code}")
    string(PREPEND _ge_code "#include \"p3p3ds/interpreter.hpp\"\n")
    file(WRITE "${_ge_src}" "${_ge_code}")
  endif()
endif()
if(PSP_GE_V39)
  if(NOT PSP_GE_V38)
    message(FATAL_ERROR "V39 requires V38")
  endif()
  add_compile_definitions(PSP_GE_V39=1)
endif()
if(PSP_GE_V38)
  if(NOT PSP_GE_V36)
    message(FATAL_ERROR "V38 requires V36")
  endif()
  add_compile_definitions(PSP_GE_V38=1)
endif()
if(PSP_GE_V36)
  if(NOT PSP_GE_V35)
    message(FATAL_ERROR "V36 requires V35")
  endif()
  add_compile_definitions(PSP_GE_V36=1)
endif()
if(PSP_GE_V35)
  if(NOT PSP_GE_V34)
    message(FATAL_ERROR "V35 requires V34")
  endif()
  add_compile_definitions(PSP_GE_V35=1)
endif()
if(PSP_GE_V34)
  if(NOT PSP_GE_V33)
    message(FATAL_ERROR "V34 requires V33")
  endif()
  add_compile_definitions(PSP_GE_V34=1)
  include("${BEN10_ROOT}/cmake/apply_psp_v34_core_patch.cmake")
endif()
if(PSP_GE_V40)
  if(NOT PSP_GE_V39 OR PSP_NEW3DS_GE_WORKER)
    message(FATAL_ERROR "V40 requires V39 and synchronous GE ownership")
  endif()
  add_compile_definitions(PSP_GE_V40=1)
  if(NOT PSP_V40_NO_EPOCHS AND (NOT PSP_GE_V41 OR PSP_V41_EXPERIMENT_EPOCHS))
    add_compile_definitions(PSP_V40_MEMORY_EPOCH=1)
  endif()
  include("${BEN10_ROOT}/cmake/apply_psp_v40_core_patch.cmake")
endif()
if(PSP_GE_V41)
  if(NOT PSP_GE_V40)
    message(FATAL_ERROR "V41 requires V40")
  endif()
  add_compile_definitions(PSP_GE_V41=1)
  if(PSP_GE_V42)
    add_compile_definitions(PSP_GE_V42=1)
  endif()
  if(PSP_GE_V44)
    add_compile_definitions(PSP_GE_V44=1)
  endif()
  if(PSP_GE_V55)
    add_compile_definitions(PSP_GE_V55=1)
  endif()
  if(PSP_GE_V54)
    add_compile_definitions(PSP_GE_V54=1)
  endif()
  if(PSP_GE_V53)
    add_compile_definitions(PSP_GE_V53=1)
  endif()
  if(PSP_GE_V50)
    add_compile_definitions(PSP_GE_V50=1)
  endif()
  if(PSP_GE_V49)
    add_compile_definitions(PSP_GE_V49=1)
    include("${BEN10_ROOT}/cmake/v49.cmake")
  endif()
  if(PSP_GE_V48)
    add_compile_definitions(PSP_GE_V48=1)
  endif()
  if(PSP_GE_V47)
    add_compile_definitions(PSP_GE_V47=1)
  endif()
  if(PSP_GE_V46)
    add_compile_definitions(PSP_GE_V46=1)
  endif()
  if(PSP_GE_V45)
    add_compile_definitions(PSP_GE_V45=1)
  endif()
  if(PSP_V44_EFFECTS)
    add_compile_definitions(PSP_V44_EFFECTS=1)
  endif()
  if(PSP_GE_V43)
    add_compile_definitions(PSP_GE_V43=1)
  endif()
  if(PSP_V42_FAST)
    add_compile_definitions(PSP_V42_FAST=1)
  endif()
  if(NOT PSP_BUILD_VERSION)
    set(PSP_BUILD_VERSION "V41.2")
  endif()
  if(NOT PSP_BUILD_COMMIT)
    set(PSP_BUILD_COMMIT "unknown")
  endif()
  set_source_files_properties(main.cpp PROPERTIES COMPILE_DEFINITIONS "PSP_BUILD_VERSION=\"${PSP_BUILD_VERSION}\";PSP_BUILD_COMMIT=\"${PSP_BUILD_COMMIT}\"")
  if(PSP_V41_DROP_DEGENERATE)
    add_compile_definitions(PSP_V41_DROP_DEGENERATE=1)
  endif()
  include("${BEN10_ROOT}/cmake/apply_psp_v41_core_patch.cmake")
endif()
include("${BEN10_P3P3DS_ROOT}/cmake/p3p3ds_sources.cmake")
set(BEN10_CORE_SOURCES ${P3P3DS_CORE_SOURCES})
list(REMOVE_ITEM BEN10_CORE_SOURCES
  "core/src/hle/hle_modules.cpp"
)
list(TRANSFORM BEN10_CORE_SOURCES PREPEND "${BEN10_P3P3DS_ROOT}/")
list(TRANSFORM PSPRECOMP_RUNTIME_SOURCES PREPEND "${BEN10_P3P3DS_ROOT}/")

add_compile_definitions(
  PSPRECOMP_AOT_PRODUCTION_FASTPATHS=1
  PSPRECOMP_CHAIN_NOINLINE=1
  PSPRECOMP_AOT_ASSUME_NO_WRITE_WATCH=1
  BEN10_PSP_LOAD_BASE=${BEN10_LOAD_BASE}
)

add_library(psprecomp_runtime STATIC ${PSPRECOMP_RUNTIME_SOURCES})
target_include_directories(psprecomp_runtime PUBLIC "${BEN10_ROOT}/third_party/P3P3DS/recomp/PSPRecomp/include")
target_compile_definitions(psprecomp_runtime PRIVATE PSPRECOMP_DIRECT_WINDOW_MAX=0x400000u)
if(PSP_GE_V34)
  target_include_directories(psprecomp_runtime PRIVATE "${BEN10_ROOT}/runtime/ben10")
endif()

add_library(ben10_psp_core STATIC ${BEN10_CORE_SOURCES})
target_include_directories(ben10_psp_core PUBLIC
  "${BEN10_ROOT}/third_party/P3P3DS/core/include"
  "${BEN10_ROOT}/third_party/P3P3DS/recomp/PSPRecomp/include"
  "${BEN10_ROOT}/runtime/ben10"
)
target_link_libraries(ben10_psp_core PUBLIC psprecomp_runtime)

add_library(ben10_ge_cpu STATIC
  "${BEN10_ROOT}/3ds-test/source/poe_ge_address.c"
  "${BEN10_ROOT}/3ds-test/source/poe_ge_state.c"
  "${BEN10_ROOT}/3ds-test/source/poe_ge_float.c"
  "${BEN10_ROOT}/3ds-test/source/poe_ge_vertex.c"
  "${BEN10_ROOT}/3ds-test/source/poe_ge_matrix.c"
  "${BEN10_ROOT}/3ds-test/source/poe_ge_pipeline.c"
  "${BEN10_ROOT}/3ds-test/source/poe_ge_primitive.c"
  "${BEN10_ROOT}/3ds-test/source/poe_ge_transform.c"
  "${BEN10_ROOT}/3ds-test/source/poe_ge_morph.c"
  "${BEN10_ROOT}/3ds-test/source/poe_ge_texture.c"
  "${BEN10_ROOT}/3ds-test/source/poe_psp_gum.c"
)
target_include_directories(ben10_ge_cpu PUBLIC "${BEN10_ROOT}/3ds-test/source")
target_link_libraries(ben10_ge_cpu PUBLIC m)

add_library(ben10_hle STATIC
  "${BEN10_ROOT}/runtime/ben10/ben10_sha256.cpp"
  "${BEN10_ROOT}/runtime/ben10/ben10_hle_modules.cpp"
  "${BEN10_ROOT}/runtime/ben10/ben10_hle_services.cpp"
  "${BEN10_ROOT}/runtime/ben10/psp_ge_hle_renderer.cpp"
)
target_include_directories(ben10_hle PUBLIC
  "${BEN10_ROOT}/runtime/ben10"
  "${BEN10_ROOT}/3ds-test/source"
  "${BEN10_ROOT}/third_party/P3P3DS/core/include"
  "${BEN10_ROOT}/third_party/P3P3DS/recomp/PSPRecomp/include"
)
target_link_libraries(ben10_hle PUBLIC ben10_psp_core ben10_ge_cpu)
if(PSP_NATIVE_OPT_V10)
  foreach(t ben10_psp_core ben10_ge_cpu ben10_hle psprecomp_runtime)
    target_compile_options(${t} PRIVATE -O3 -fno-fast-math -ffp-contract=off)
  endforeach()
endif()
if(PSP_BUILD_GENERIC_ISO_LAUNCHER)
  target_compile_definitions(ben10_hle PRIVATE PSP_GRAPHICS_LOW_MEMORY=1)
endif()
set(PSP_FFMPEG_PREFIX "" CACHE PATH "Optional local ARM11 static FFmpeg prefix")
if(PSP_FFMPEG_PREFIX)
  foreach(_required include/libavcodec/avcodec.h lib/libavcodec.a lib/libavutil.a)
    if(NOT EXISTS "${PSP_FFMPEG_PREFIX}/${_required}")
      message(FATAL_ERROR "Incomplete FFmpeg prefix: missing ${_required}")
    endif()
  endforeach()
  target_sources(ben10_hle PRIVATE "${BEN10_ROOT}/runtime/ben10/psp_avc_decoder.cpp")
  set_source_files_properties("${BEN10_ROOT}/runtime/ben10/psp_avc_decoder.cpp" "${BEN10_ROOT}/runtime/ben10/ben10_hle_modules.cpp" PROPERTIES COMPILE_OPTIONS "-fno-short-enums")
  target_compile_definitions(ben10_hle PRIVATE PSP_HAVE_AVCODEC=1)
  target_include_directories(ben10_hle PRIVATE "${PSP_FFMPEG_PREFIX}/include")
  target_link_libraries(ben10_hle PUBLIC "${PSP_FFMPEG_PREFIX}/lib/libavcodec.a"
    "${PSP_FFMPEG_PREFIX}/lib/libavutil.a" m)
endif()

ctr_add_shader_library(ben10_ge_shader "${BEN10_ROOT}/3ds-test/source/poe_ge.v.pica"
  OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/poe_ge.shbin")
dkp_add_embedded_binary_library(ben10_ge_shader_bin ben10_ge_shader)

if(PSP_BUILD_GENERIC_ISO_LAUNCHER)
  add_executable(psp_iso_launcher
    main.cpp
    "${BEN10_ROOT}/3ds-test/source/poe_ge_citro3d.c"
    "${BEN10_ROOT}/3ds-test/source/psp_ge_c3d_hle_callback.cpp")
  target_compile_definitions(psp_iso_launcher PRIVATE PSP_GENERIC_ISO_LAUNCHER=1)
  if(PSP_GE_V33 AND NOT PSP_GE_V32)
    message(FATAL_ERROR "V33 requires V32")
  endif()
  if(PSP_GE_V32 AND (NOT PSP_GE_V31 OR NOT PSP_GE_V30))
    message(FATAL_ERROR "V32 requires V30 and V31")
  endif()
  if(PSP_GE_V30)
    # Use the pinned P3P3DS GE backend already present in the submodule.
    # It owns Citro3D and its own shader, render-to-texture targets and arena.
    ctr_add_shader_library(psp_v30_shader "${BEN10_P3P3DS_ROOT}/platform/3ds/shaders/ge.v.pica"
      OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ge.shbin")
    dkp_add_embedded_binary_library(psp_v30_shader_bin psp_v30_shader)
    if(PSP_GE_V31)
      if(PSP_GE_V32)
        if(PSP_GE_V33)
          if(PSP_GE_V41)
            include("${BEN10_ROOT}/cmake/apply_psp_gpu_v41_patch.cmake")
            if(PSP_GE_V53)
              include("${BEN10_ROOT}/cmake/v53.cmake")
              if(PSP_GE_V54)
                include("${BEN10_ROOT}/cmake/v54.cmake")
                if(PSP_GE_V55)
                  include("${BEN10_ROOT}/cmake/v55.cmake")
                endif()
              endif()
            endif()
          elseif(PSP_GE_V40)
            include("${BEN10_ROOT}/cmake/apply_psp_gpu_v40_patch.cmake")
          elseif(PSP_GE_V39)
            include("${BEN10_ROOT}/cmake/apply_psp_gpu_v39_patch.cmake")
          elseif(PSP_GE_V38)
            include("${BEN10_ROOT}/cmake/apply_psp_gpu_v38_patch.cmake")
          elseif(PSP_GE_V36)
            include("${BEN10_ROOT}/cmake/apply_psp_gpu_v36_patch.cmake")
          elseif(PSP_GE_V35)
            include("${BEN10_ROOT}/cmake/apply_psp_gpu_v35_patch.cmake")
          elseif(PSP_GE_V34)
            include("${BEN10_ROOT}/cmake/apply_psp_gpu_v34_patch.cmake")
          else()
            include("${BEN10_ROOT}/cmake/apply_psp_gpu_v33_patch.cmake")
          endif()
          target_compile_definitions(psp_iso_launcher PRIVATE PSP_GE_V33=1)
        else()
          include("${BEN10_ROOT}/cmake/apply_psp_gpu_v32_patch.cmake")
        endif()
        target_compile_definitions(psp_iso_launcher PRIVATE PSP_GE_V32=1)
      else()
        include("${BEN10_ROOT}/cmake/apply_psp_gpu_v31_patch.cmake")
      endif()
      target_sources(psp_iso_launcher PRIVATE "${_v31_dir}/gpu_renderer.cpp")
      target_include_directories(psp_iso_launcher BEFORE PRIVATE "${_v31_dir}")
      target_compile_definitions(psp_iso_launcher PRIVATE PSP_GE_V31=1)
    else()
      target_sources(psp_iso_launcher PRIVATE "${BEN10_P3P3DS_ROOT}/platform/3ds/gpu_renderer.cpp")
    endif()
    target_include_directories(psp_iso_launcher PRIVATE "${BEN10_P3P3DS_ROOT}/platform/3ds")
    target_link_libraries(psp_iso_launcher PRIVATE psp_v30_shader_bin)
  endif()

  if(PSP_NEW3DS_GE_WORKER)
    target_compile_definitions(psp_iso_launcher PRIVATE BEN10_GE_WORKER_MODE=1)
  endif()
  if(PSP_GENERIC_AOT)
    target_sources(psp_iso_launcher PRIVATE ${BEN10_AOT_SOURCES})
    target_include_directories(psp_iso_launcher PRIVATE "${BEN10_AOT_DIR}")
    target_compile_definitions(psp_iso_launcher PRIVATE PSP_GENERIC_AOT=1 BEN10_EXPECTED_BOOT_SHA256=\"${BEN10_EXPECTED_BOOT_SHA256}\")
    if(PSP_GENERIC_AOT_PICA200)
      target_compile_definitions(psp_iso_launcher PRIVATE PSP_GENERIC_AOT_PICA200=1)
    endif()
    separate_arguments(_generic_aot_opt NATIVE_COMMAND "${BEN10_AOT_OPT}")
    if(PSP_NATIVE_V19)
      list(APPEND _generic_aot_opt -fno-lto -fno-fast-math -ffp-contract=off)
    endif()
    set_source_files_properties(${BEN10_AOT_SOURCES} PROPERTIES COMPILE_OPTIONS "${_generic_aot_opt}")
    if(PSP_GE_V24 AND EXISTS "${BEN10_AOT_DIR}/generated_aot_hot.cmake")
      include("${BEN10_AOT_DIR}/generated_aot_hot.cmake")
      set(_hot_rank 0)
      foreach(_unit IN LISTS PSP_HOT_AOT_UNITS)
        math(EXPR _hot_rank "${_hot_rank}+1")
        if(NOT _unit MATCHES "^generated_unit_[0-9]+[.]cpp$")
          message(FATAL_ERROR "Invalid V24 hot unit")
        endif()
        if("${BEN10_AOT_DIR}/${_unit}" IN_LIST BEN10_AOT_SOURCES)
          set_property(SOURCE "${BEN10_AOT_DIR}/${_unit}" APPEND PROPERTY COMPILE_OPTIONS -O3)
          if((PSP_GE_V40 AND _hot_rank LESS_EQUAL 8) OR (PSP_GE_V39 AND _hot_rank LESS_EQUAL 4))
            # Limit scheduling to the hottest ranked units (V40: eight). Retain
            # strict FP, no LTO and the previous GCSE policy.
            set_property(SOURCE "${BEN10_AOT_DIR}/${_unit}" APPEND PROPERTY COMPILE_OPTIONS -fschedule-insns -fschedule-insns2)
            message(STATUS "Scheduled hot AOT unit: ${_unit}")
          endif()
        endif()
      endforeach()
    endif()
  endif()
  if(PSP_NATIVE_V19)
    target_compile_options(psp_iso_launcher PRIVATE -O3 -fno-fast-math -ffp-contract=off)
  endif()
  if(PSP_QUICK_BUILD)
    foreach(t ben10_ge_cpu ben10_psp_core ben10_hle psprecomp_runtime psp_iso_launcher)
      target_compile_options(${t} PRIVATE -O1)
    endforeach()
  endif()
  if(PSP_NATIVE_LTO_V16)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT _ipo_ok OUTPUT _ipo_reason LANGUAGES C CXX)
    if(_ipo_ok)
      set_property(TARGET ben10_ge_cpu ben10_psp_core ben10_hle psprecomp_runtime PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
      # Link the native archives with the LTO plugin; avoid LTO on the huge AOT translation units.
      if(PSP_NATIVE_V19)
        set_property(TARGET psp_iso_launcher PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
      endif()
      target_link_options(psp_iso_launcher PRIVATE -flto=1)
      message(STATUS "V16 native runtime LTO enabled")
    else()
      message(WARNING "V16 native LTO unavailable: ${_ipo_reason}")
    endif()
  endif()
  target_include_directories(psp_iso_launcher PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
  target_link_libraries(psp_iso_launcher PRIVATE
    ben10_hle ben10_psp_core ben10_ge_cpu ben10_ge_shader_bin citro3d ctru m)
  ctr_generate_smdh(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/psp-iso-launcher.smdh"
    NAME "PSP ISO Launcher" DESCRIPTION "PSP runtime for user-supplied ISO" AUTHOR "PSP runtime contributors")
  ctr_create_3dsx(psp_iso_launcher SMDH "${CMAKE_CURRENT_BINARY_DIR}/psp-iso-launcher.smdh" OUTPUT "psp-iso-launcher.3dsx")
else()
add_executable(ben10_native
  main.cpp
  "${BEN10_ROOT}/3ds-test/source/poe_ge_citro3d.c"
  "${BEN10_ROOT}/3ds-test/source/psp_ge_c3d_hle_callback.cpp"
  ${BEN10_AOT_SOURCES}
)
target_compile_definitions(ben10_native PRIVATE
  BEN10_EXPECTED_BOOT_SHA256=\"${BEN10_EXPECTED_BOOT_SHA256}\"
)
target_include_directories(ben10_native PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}"
  "${BEN10_ROOT}/runtime/ben10"
  "${BEN10_ROOT}/3ds-test/source"
  "${BEN10_ROOT}/third_party/P3P3DS/core/include"
  "${BEN10_ROOT}/third_party/P3P3DS/recomp/PSPRecomp/include"
  "${BEN10_AOT_DIR}"
)
target_link_libraries(ben10_native PRIVATE
  ben10_hle ben10_psp_core ben10_ge_cpu ben10_ge_shader_bin citro3d ctru m
)
separate_arguments(_ben10_aot_opt NATIVE_COMMAND "${BEN10_AOT_OPT}")
set_source_files_properties(${BEN10_AOT_SOURCES} PROPERTIES COMPILE_OPTIONS "${_ben10_aot_opt}")
set_target_properties(ben10_native PROPERTIES OUTPUT_NAME "Ben10-Protector-of-Earth")

# The ISO-derived ICON0.PNG is converted to SMDH by the user-ISO workflow.
# Local builds may omit BEN10_SMDH_FILE and receive a generated fallback icon.
set(BEN10_SMDH_FILE "" CACHE FILEPATH "SMDH generated from the selected ISO ICON0.PNG")
if(BEN10_SMDH_FILE)
  if(NOT EXISTS "${BEN10_SMDH_FILE}")
    message(FATAL_ERROR "BEN10_SMDH_FILE does not exist: ${BEN10_SMDH_FILE}")
  endif()
  set(_ben10_smdh "${BEN10_SMDH_FILE}")
else()
  set(_ben10_smdh "${CMAKE_CURRENT_BINARY_DIR}/ben10.smdh")
  ctr_generate_smdh(OUTPUT "${_ben10_smdh}"
    NAME "Ben 10: Protector of Earth"
    DESCRIPTION "Native PSP recompilation for New Nintendo 3DS"
    AUTHOR "Ben10 PSP2CTR")
endif()
ctr_create_3dsx(ben10_native SMDH "${_ben10_smdh}" OUTPUT "Ben10-Protector-of-Earth.3dsx")

# CIA packages the same ARM11 ELF as a native Home Menu application. It does
# not forward to or search for an external 3DSX. The RSF grants only the
# services/filesystem permissions used by this New 3DS XL port.
set(BEN10_MAKEROM "" CACHE FILEPATH "Path to Project_CTR makerom executable")
if(NOT BEN10_MAKEROM)
  find_program(BEN10_MAKEROM_AUTO makerom
    HINTS "$ENV{DEVKITPRO}/tools/bin" "$ENV{DEVKITPRO}/devkitARM/bin")
  if(BEN10_MAKEROM_AUTO)
    set(BEN10_MAKEROM "${BEN10_MAKEROM_AUTO}" CACHE FILEPATH "Path to Project_CTR makerom executable" FORCE)
  endif()
endif()
set(BEN10_RSF_FILE "${CMAKE_CURRENT_SOURCE_DIR}/rsf/Ben10.rsf" CACHE FILEPATH "Reviewed makerom RSF for New Nintendo 3DS XL")
set(BEN10_CIA_OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/Ben10-Protector-of-Earth.cia" CACHE FILEPATH "CIA output path")
set(BEN10_BANNER_FILE "" CACHE FILEPATH "3DS banner.bin generated from the selected ISO ICON0.PNG")
if(BEN10_BANNER_FILE AND NOT EXISTS "${BEN10_BANNER_FILE}")
  message(FATAL_ERROR "BEN10_BANNER_FILE does not exist: ${BEN10_BANNER_FILE}")
endif()
if(BEN10_MAKEROM AND EXISTS "${BEN10_RSF_FILE}")
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  # Build optional CLI arguments as a CMake list. Empty generator-expression
  # arguments are still forwarded by VERBATIM and break argparse in Python.
  set(_ben10_banner_args)
  if(BEN10_BANNER_FILE)
    list(APPEND _ben10_banner_args --banner "${BEN10_BANNER_FILE}")
  endif()
  add_custom_target(ben10_cia
    COMMAND "${Python3_EXECUTABLE}" "${BEN10_ROOT}/tools/package_ben10_cia.py"
      --elf "$<TARGET_FILE:ben10_native>"
      --smdh "${_ben10_smdh}"
      --rsf "${BEN10_RSF_FILE}"
      --makerom "${BEN10_MAKEROM}"
      --output "${BEN10_CIA_OUTPUT}"
      ${_ben10_banner_args}
    DEPENDS ben10_native
    VERBATIM
    COMMENT "Packaging native Ben 10 ARM11 executable as installable CIA"
  )
else()
  message(STATUS "CIA target unavailable: Project_CTR makerom was not found. Install makerom and reconfigure.")
endif()

endif() # PSP_BUILD_GENERIC_ISO_LAUNCHER

# Rebuild trigger: resolve SceModuleInfo from PRX PT_LOAD p_paddr and validate post-relocation GP.

# Standalone synthetic native regression; does not link generated game code.
option(BEN10_BUILD_HLE_LIFECYCLE_SELFTEST "Build ARM11 HLE lifecycle test" OFF)
if(BEN10_BUILD_HLE_LIFECYCLE_SELFTEST)
  add_executable(arm11_hle_lifecycle "${BEN10_ROOT}/tests/arm11_hle_lifecycle.cpp")
  target_link_libraries(arm11_hle_lifecycle PRIVATE ben10_hle ben10_psp_core ben10_ge_cpu ctru m)
  ctr_generate_smdh(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/hle-lifecycle.smdh"
    NAME "HLE lifecycle test" DESCRIPTION "Synthetic ARM11 regression" AUTHOR "Runtime diagnostics")
  ctr_create_3dsx(arm11_hle_lifecycle SMDH "${CMAKE_CURRENT_BINARY_DIR}/hle-lifecycle.smdh" OUTPUT "hle-lifecycle.3dsx")
endif()

# Generic compressed-texture regression, uses no generated game code.
option(BEN10_BUILD_DXT_SELFTEST "Build PSP compressed texture selftest" OFF)
if(BEN10_BUILD_DXT_SELFTEST)
  add_executable(arm11_dxt_hle "${BEN10_ROOT}/tests/arm11_dxt_hle.cpp")
  target_link_libraries(arm11_dxt_hle PRIVATE ben10_hle ben10_psp_core ben10_ge_cpu ctru m)
  ctr_generate_smdh(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/dxt-hle.smdh"
    NAME "PSP DXT HLE test" DESCRIPTION "Synthetic texture regression" AUTHOR "Runtime diagnostics")
  ctr_create_3dsx(arm11_dxt_hle SMDH "${CMAKE_CURRENT_BINARY_DIR}/dxt-hle.smdh" OUTPUT "dxt-hle.3dsx")
endif()

# Generic PSP clear mode regression, no game code.
option(BEN10_BUILD_GE_CLEAR_SELFTEST "Build GE clear mode selftest" OFF)
if(BEN10_BUILD_GE_CLEAR_SELFTEST)
  add_executable(arm11_ge_clear "${BEN10_ROOT}/tests/arm11_clear_mode.c"
    "${BEN10_ROOT}/3ds-test/source/poe_ge_citro3d.c")
  target_link_libraries(arm11_ge_clear PRIVATE ben10_ge_cpu ben10_ge_shader_bin citro3d ctru m)
  ctr_generate_smdh(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ge-clear-mode.smdh"
    NAME "PSP clear mask test" DESCRIPTION "Synthetic GPU regression" AUTHOR "Runtime diagnostics")
  ctr_create_3dsx(arm11_ge_clear SMDH "${CMAKE_CURRENT_BINARY_DIR}/ge-clear-mode.smdh" OUTPUT "ge-clear-mode.3dsx")
endif()

# Generic direct-UV / indexed texture alpha-blend regression.
option(BEN10_BUILD_GE_UV_BLEND_SELFTEST "Build GE UV blend selftest" OFF)
if(BEN10_BUILD_GE_UV_BLEND_SELFTEST)
  add_executable(arm11_ge_uv_blend "${BEN10_ROOT}/tests/arm11_uv_blend.c"
    "${BEN10_ROOT}/3ds-test/source/poe_ge_citro3d.c")
  target_link_libraries(arm11_ge_uv_blend PRIVATE ben10_ge_cpu ben10_ge_shader_bin citro3d ctru m)
  ctr_generate_smdh(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ge-uv-blend.smdh"
    NAME "PSP UV blend test" DESCRIPTION "Synthetic GPU regression" AUTHOR "Runtime diagnostics")
  ctr_create_3dsx(arm11_ge_uv_blend SMDH "${CMAKE_CURRENT_BINARY_DIR}/ge-uv-blend.smdh" OUTPUT "ge-uv-blend.3dsx")
endif()

# Generic PSP scissor rotation regression.
option(BEN10_BUILD_GE_SCISSOR_SELFTEST "Build GE scissor selftest" OFF)
option(BEN10_GE_SCISSOR_LEGACY_CONTROL "Use old scissor mapping in test only" OFF)
if(BEN10_BUILD_GE_SCISSOR_SELFTEST)
  add_executable(arm11_ge_scissor "${BEN10_ROOT}/tests/arm11_scissor_rotation.c"
    "${BEN10_ROOT}/3ds-test/source/poe_ge_citro3d.c")
  target_link_libraries(arm11_ge_scissor PRIVATE ben10_ge_cpu ben10_ge_shader_bin citro3d ctru m)
  if(BEN10_GE_SCISSOR_LEGACY_CONTROL)
    target_compile_definitions(arm11_ge_scissor PRIVATE LEGACY_SCISSOR=1)
  endif()
  ctr_generate_smdh(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ge-scissor.smdh"
    NAME "PSP scissor test" DESCRIPTION "Synthetic GPU regression" AUTHOR "Runtime diagnostics")
  ctr_create_3dsx(arm11_ge_scissor SMDH "${CMAKE_CURRENT_BINARY_DIR}/ge-scissor.smdh" OUTPUT "ge-scissor.3dsx")
endif()

# Generic PSP texture-function regression; no game content.
option(BEN10_BUILD_GE_COMBINER_SELFTEST "Build GE texture combiner selftest" OFF)
if(BEN10_BUILD_GE_COMBINER_SELFTEST)
  add_executable(arm11_ge_combiner "${BEN10_ROOT}/tests/arm11_texture_combiner.c"
    "${BEN10_ROOT}/3ds-test/source/poe_ge_citro3d.c")
  target_link_libraries(arm11_ge_combiner PRIVATE ben10_ge_cpu ben10_ge_shader_bin citro3d ctru m)
  ctr_generate_smdh(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ge-combiner.smdh"
    NAME "PSP texture function test" DESCRIPTION "Synthetic GPU regression" AUTHOR "Runtime diagnostics")
  ctr_create_3dsx(arm11_ge_combiner SMDH "${CMAKE_CURRENT_BINARY_DIR}/ge-combiner.smdh" OUTPUT "ge-combiner.3dsx")
endif()

# Generic GE batch state isolation regression.
option(BEN10_BUILD_GE_BATCH_SELFTEST "Build GE batch state selftest" OFF)
if(BEN10_BUILD_GE_BATCH_SELFTEST)
  add_executable(arm11_ge_batch "${BEN10_ROOT}/tests/arm11_batch_state.cpp"
    "${BEN10_ROOT}/3ds-test/source/poe_ge_citro3d.c"
    "${BEN10_ROOT}/3ds-test/source/psp_ge_c3d_hle_callback.cpp")
  target_link_libraries(arm11_ge_batch PRIVATE ben10_psp_core ben10_ge_cpu ben10_ge_shader_bin citro3d ctru m)
  ctr_generate_smdh(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ge-batch.smdh"
    NAME "PSP batch state test" DESCRIPTION "Synthetic GPU regression" AUTHOR "Runtime diagnostics")
  ctr_create_3dsx(arm11_ge_batch SMDH "${CMAKE_CURRENT_BINARY_DIR}/ge-batch.smdh" OUTPUT "ge-batch.3dsx")
endif()

option(BEN10_BUILD_GE_ENV_SELFTEST "Build GE texture environment register selftest" OFF)
if(BEN10_BUILD_GE_ENV_SELFTEST)
  add_executable(arm11_ge_env "${BEN10_ROOT}/tests/arm11_env_register.cpp"
    "${BEN10_ROOT}/3ds-test/source/poe_ge_citro3d.c")
  target_link_libraries(arm11_ge_env PRIVATE ben10_hle ben10_psp_core ben10_ge_cpu ben10_ge_shader_bin citro3d ctru m)
  ctr_generate_smdh(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ge-env.smdh"
    NAME "PSP environment register test" DESCRIPTION "Synthetic GPU regression" AUTHOR "Runtime diagnostics")
  ctr_create_3dsx(arm11_ge_env SMDH "${CMAKE_CURRENT_BINARY_DIR}/ge-env.smdh" OUTPUT "ge-env.3dsx")
endif()

# Generic PSP volatile RAM HLE regression; no generated game code.
option(BEN10_BUILD_VOLATILE_HLE_SELFTEST "Build volatile-memory HLE selftest" OFF)
if(BEN10_BUILD_VOLATILE_HLE_SELFTEST)
  add_executable(arm11_volatile_hle "${BEN10_ROOT}/tests/arm11_volatile_memory.cpp")
  target_link_libraries(arm11_volatile_hle PRIVATE ben10_hle ben10_psp_core ben10_ge_cpu ctru m)
  ctr_generate_smdh(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/volatile-hle.smdh"
    NAME "PSP volatile RAM HLE test" DESCRIPTION "Synthetic ARM11 regression" AUTHOR "Runtime diagnostics")
  ctr_create_3dsx(arm11_volatile_hle SMDH "${CMAKE_CURRENT_BINARY_DIR}/volatile-hle.smdh" OUTPUT "volatile-hle.3dsx")
endif()

# Synthetic PSP UMD and module lifecycle regression; no generated game code.
option(BEN10_BUILD_UMD_UTILITY_SELFTEST "Build UMD utility lifecycle selftest" OFF)
if(BEN10_BUILD_UMD_UTILITY_SELFTEST)
  add_executable(arm11_umd_utility "${BEN10_ROOT}/tests/arm11_umd_utility.cpp")
  target_link_libraries(arm11_umd_utility PRIVATE ben10_hle ben10_psp_core ben10_ge_cpu ctru m)
  ctr_generate_smdh(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/umd-utility.smdh"
    NAME "PSP UMD utility test" DESCRIPTION "Synthetic ARM11 regression" AUTHOR "Runtime diagnostics")
  ctr_create_3dsx(arm11_umd_utility SMDH "${CMAKE_CURRENT_BINARY_DIR}/umd-utility.smdh" OUTPUT "umd-utility.3dsx")
endif()

# Generic thread scheduler and ABI regression without game code.
option(BEN10_BUILD_THREAD_SELFTEST "Build synthetic thread lifecycle selftest" OFF)
if(BEN10_BUILD_THREAD_SELFTEST)
  add_executable(arm11_thread_lifecycle "${BEN10_ROOT}/tests/arm11_thread_lifecycle.cpp")
  target_link_libraries(arm11_thread_lifecycle PRIVATE ben10_hle ben10_psp_core ben10_ge_cpu ctru m)
  ctr_generate_smdh(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/thread-lifecycle.smdh"
    NAME "PSP thread lifecycle test" DESCRIPTION "Synthetic ARM11 regression" AUTHOR "Runtime diagnostics")
  ctr_create_3dsx(arm11_thread_lifecycle SMDH "${CMAKE_CURRENT_BINARY_DIR}/thread-lifecycle.smdh" OUTPUT "thread-lifecycle.3dsx")
endif()

# Standalone synthetic ISO and asynchronous IO regression.
option(BEN10_BUILD_ASYNC_IO_SELFTEST "Build synthetic async IO selftest" OFF)
if(BEN10_BUILD_ASYNC_IO_SELFTEST)
  add_executable(arm11_async_io "${BEN10_ROOT}/tests/arm11_async_io.cpp")
  target_link_libraries(arm11_async_io PRIVATE ben10_hle ben10_psp_core ben10_ge_cpu ctru m)
  ctr_generate_smdh(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/async-io.smdh"
    NAME "PSP ISO and IO test" DESCRIPTION "Synthetic ARM11 regression" AUTHOR "Runtime diagnostics")
  ctr_create_3dsx(arm11_async_io SMDH "${CMAKE_CURRENT_BINARY_DIR}/async-io.smdh" OUTPUT "async-io.3dsx")
endif()

# Generic display presentation transition regression; no generated game code.
option(BEN10_BUILD_DISPLAY_PRESENTER_SELFTEST "Build generic display presenter test" OFF)
if(BEN10_BUILD_DISPLAY_PRESENTER_SELFTEST)
  # Compile the integration translation unit only; do not link an executable
  # requiring generated PSP game functions.
  add_library(arm11_presenter_integration_check OBJECT main.cpp)
  target_include_directories(arm11_presenter_integration_check PRIVATE
    "$<TARGET_PROPERTY:ben10_native,INCLUDE_DIRECTORIES>")
  target_compile_definitions(arm11_presenter_integration_check PRIVATE
    "$<TARGET_PROPERTY:ben10_native,COMPILE_DEFINITIONS>")
  target_link_libraries(arm11_presenter_integration_check PRIVATE
    ben10_hle ben10_psp_core ben10_ge_cpu ben10_ge_shader_bin citro3d ctru m)
  add_executable(arm11_display_presenter "${BEN10_ROOT}/tests/arm11_display_presenter.cpp"
    "${BEN10_ROOT}/3ds-test/source/poe_ge_citro3d.c"
    "${BEN10_ROOT}/3ds-test/source/psp_ge_c3d_hle_callback.cpp")
  target_link_libraries(arm11_display_presenter PRIVATE ben10_hle ben10_psp_core ben10_ge_cpu ben10_ge_shader_bin citro3d ctru m)
  ctr_generate_smdh(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/display-presenter.smdh"
    NAME "PSP display presenter test" DESCRIPTION "Generic ARM11 display transition regression" AUTHOR "Runtime diagnostics")
  ctr_create_3dsx(arm11_display_presenter SMDH "${CMAKE_CURRENT_BINARY_DIR}/display-presenter.smdh" OUTPUT "display-presenter.3dsx")
endif()


option(PSP_BUILD_GE_V20_SELFTEST "Synthetic V20 GE budget and PICA200 test" OFF)
if(PSP_BUILD_GE_V20_SELFTEST)
  add_executable(arm11_ge_v20 "${BEN10_ROOT}/tests/arm11_ge_v20.cpp"
    "${BEN10_ROOT}/3ds-test/source/poe_ge_citro3d.c"
    "${BEN10_ROOT}/3ds-test/source/psp_ge_c3d_hle_callback.cpp")
  target_compile_definitions(arm11_ge_v20 PRIVATE PSP_GENERIC_ISO_LAUNCHER=1 PSP_GE_V20=1 PSP_GE_V18=1)
  target_link_libraries(arm11_ge_v20 PRIVATE ben10_hle ben10_psp_core ben10_ge_cpu ben10_ge_shader_bin citro3d ctru m)
  ctr_generate_smdh(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ge-v20.smdh"
    NAME "GE V20 regression" DESCRIPTION "Synthetic GPU budget regression" AUTHOR "Runtime diagnostics")
  ctr_create_3dsx(arm11_ge_v20 SMDH "${CMAKE_CURRENT_BINARY_DIR}/ge-v20.smdh" OUTPUT "ge-v20.3dsx")
endif()
