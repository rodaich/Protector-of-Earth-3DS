#include "psp_ge_runtime.hpp"
#include "psp_ge_memory_bridge.hpp"
#include <cstring>
#include <vector>
#include <algorithm>
namespace ben10::allegrex {
PspGeRuntime::PspGeRuntime(PspMachine &machine) : machine_(machine) { reset(); }
void PspGeRuntime::reset() {
    poe_ge_address_reset(&address_state_);
    poe_ge_state_reset(&state_);
}
int PspGeRuntime::read_display_word(void *user, std::uint32_t address,
                                    std::uint32_t *word) {
    auto *memory = static_cast<PspMemory *>(user);
    return memory && word && memory->read32(address, *word) ? 1 : 0;
}

PoeGeTextureResult PspGeRuntime::decode_texture_level(std::uint32_t level, bool swizzled,
    std::uint8_t *rgba, std::size_t rgba_capacity, std::uint16_t *out_width,
    std::uint16_t *out_height) const {
    if (level >= 8 || !rgba || !out_width || !out_height) return POE_GE_TEX_INVALID;
    const auto &s = state_;
    const std::uint8_t bit = static_cast<std::uint8_t>(1u << level);
    if (!(s.texture_base_valid & bit) || !(s.texture_width_valid & bit) ||
        !(s.texture_size_valid & bit) || !s.has_texture_pixel_format) return POE_GE_TEX_INVALID;
    const std::uint32_t sz = s.texture_size[level];
    const unsigned we = sz & 15u, he = (sz >> 8u) & 15u;
    if (we > 10u || he > 10u) return POE_GE_TEX_UNSUPPORTED;
    const std::uint32_t w = 1u << we, h = 1u << he;
    const std::uint32_t bw = (s.texture_buffer_width[level] & 0x3FFu) ?
        (s.texture_buffer_width[level] & 0x3FFu) : w;
    const std::uint8_t fmt = static_cast<std::uint8_t>(s.texture_pixel_format & 15u);
    if (fmt > 7u || bw < w) return POE_GE_TEX_UNSUPPORTED;
    const std::size_t bpp = fmt <= 2u ? 2u : (fmt == 3u ? 4u :
        (fmt == 4u ? 0u : (fmt == 5u ? 1u : (fmt == 6u ? 2u : 4u))));
    const std::size_t row = fmt == 4u ? (bw + 1u) / 2u : static_cast<std::size_t>(bw) * bpp;
    const std::size_t source_size = swizzled ?
        ((row + 15u) / 16u) * ((h + 7u) / 8u) * 128u : row * h;
    if (!source_size || !machine_.memory().contains(s.texture_base[level], source_size))
        return POE_GE_TEX_BOUNDS;
    std::vector<std::uint8_t> source(source_size);
    for (std::size_t i=0; i<source_size; ++i)
        if (!machine_.memory().read8(s.texture_base[level] + static_cast<std::uint32_t>(i), source[i]))
            return POE_GE_TEX_BOUNDS;
    std::vector<std::uint8_t> clut;
    std::uint8_t cf = 0;
    std::uint32_t entries = 0;
    if (fmt >= 4u) {
        if (!s.has_clut_base || !s.has_clut_format || !s.has_clut_load) return POE_GE_TEX_INVALID;
        cf = static_cast<std::uint8_t>(s.clut_format & 3u);
        const std::uint32_t max_entries = fmt == 4u ? 16u : (fmt == 5u ? 256u : 65536u);
        entries = std::min(max_entries, (s.clut_load & 0x3Fu) * 32u);
        if (!entries) return POE_GE_TEX_INVALID;
        const std::size_t cbpp = cf <= 2u ? 2u : 4u;
        const std::size_t n = static_cast<std::size_t>(entries) * cbpp;
        if (!machine_.memory().contains(s.clut_base, n)) return POE_GE_TEX_BOUNDS;
        clut.resize(n);
        for (std::size_t i=0; i<n; ++i)
            if (!machine_.memory().read8(s.clut_base + static_cast<std::uint32_t>(i), clut[i]))
                return POE_GE_TEX_BOUNDS;
    }
    const auto result = poe_ge_texture_decode(source.data(), source.size(), w, h, bw, fmt,
        swizzled ? 1 : 0, clut.empty() ? nullptr : clut.data(), clut.size(), cf,
        entries, rgba, rgba_capacity);
    if (result == POE_GE_TEX_OK) {
        *out_width = static_cast<std::uint16_t>(w);
        *out_height = static_cast<std::uint16_t>(h);
    }
    return result;
}

PoeGeExecResult PspGeRuntime::execute_display_list(std::uint32_t address,
    std::size_t max_commands, PoeGePipelineTriangleFn sink, void *sink_user,
    PoeGeExecReport *report) {
    if (!report || max_commands == 0 || !sink) return POE_GE_EXEC_INVALID_ARGUMENT;
    PoeGeExecConfig config{};
    config.read_word = &PspGeRuntime::read_display_word;
    config.address_state = &address_state_;
    config.ge_state = &state_;
    config.read_memory = &psp_ge_read_memory;
    config.on_triangle = sink;
    config.memory_user = &machine_.memory();
    config.triangle_user = sink_user;
    config.user = &machine_.memory();
    config.start_address = address;
    config.max_commands = max_commands;
    config.max_call_depth = 2;
    return poe_ge_execute_display_list(&config, report);
}
} // namespace ben10::allegrex
