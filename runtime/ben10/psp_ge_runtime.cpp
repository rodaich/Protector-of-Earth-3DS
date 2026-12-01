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
    clut_cache_.clear();
    clut_cache_address_ = 0;
    clut_cache_valid_ = false;
}
int PspGeRuntime::read_display_word(void *user, std::uint32_t address,
                                    std::uint32_t *word) {
    auto *memory = static_cast<PspMemory *>(user);
    return memory && word && memory->read32(address, *word) ? 1 : 0;
}

void PspGeRuntime::load_clut_snapshot(std::uint32_t load_command) {
    const auto &s = state_;
    if (!s.has_clut_base || !s.has_clut_format || !s.has_clut_buffer_width) {
        clut_cache_valid_ = false; clut_cache_.clear(); return;
    }
    const std::uint32_t address = (s.clut_base & 0x0FFFFFFFu) |
        ((s.clut_buffer_width & 0x000F0000u) << 8u);
    const std::uint32_t bytes = std::min<std::uint32_t>((load_command & 0x3Fu) * 32u, 1024u);
    if (!bytes || !machine_.memory().contains(address, bytes)) {
        clut_cache_valid_ = false; clut_cache_.clear(); return;
    }
    clut_cache_.resize(bytes);
    for (std::uint32_t i=0; i<bytes; ++i) {
        if (!machine_.memory().read8(address+i, clut_cache_[i])) {
            clut_cache_.clear(); clut_cache_valid_ = false; return;
        }
    }
    clut_cache_address_ = address; clut_cache_valid_ = true;
}
void PspGeRuntime::on_ge_command(void *user, std::uint8_t opcode,
                                 std::uint32_t payload, std::uint32_t) {
    auto *self = static_cast<PspGeRuntime *>(user);
    if (self && opcode == 0xC4u) self->load_clut_snapshot(payload);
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
    if (fmt > 10u || bw < w) return POE_GE_TEX_UNSUPPORTED;
    const std::size_t bpp = fmt <= 2u ? 2u : (fmt == 3u || fmt == 7u ? 4u :
        (fmt == 4u ? 0u : (fmt == 5u ? 1u : (fmt == 6u ? 2u : 0u))));
    const std::size_t row = fmt == 4u ? (bw + 1u) / 2u :
        (fmt >= 8u ? static_cast<std::size_t>((bw+3u)/4u)*(fmt==8u?8u:16u) :
        static_cast<std::size_t>(bw)*bpp);
    const std::size_t source_size = fmt >= 8u ?
        (swizzled ? ((row+15u)/16u)*((((h+3u)/4u)+7u)/8u)*128u : row*((h+3u)/4u)) :
        (swizzled ? ((row+15u)/16u)*((h+7u)/8u)*128u : row*h);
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
        const std::uint32_t max_entries = (fmt == 4u ? 16u : (fmt == 5u ? 256u : 65536u)) + static_cast<std::uint32_t>(s.clut_start) * 16u;
        const std::size_t cbpp = cf <= 2u ? 2u : 4u;
        if (clut_cache_valid_) clut = clut_cache_;
        else {
            const std::uint32_t address = (s.clut_base & 0x0FFFFFFFu) |
                ((s.clut_buffer_width & 0x000F0000u) << 8u);
            const std::uint32_t bytes = std::min<std::uint32_t>((s.clut_load & 0x3Fu)*32u,1024u);
            if (!bytes || !machine_.memory().contains(address,bytes)) return POE_GE_TEX_BOUNDS;
            clut.resize(bytes);
            for (std::size_t i=0;i<bytes;++i)
                if (!machine_.memory().read8(address+static_cast<std::uint32_t>(i),clut[i])) return POE_GE_TEX_BOUNDS;
        }
        entries = std::min<std::uint32_t>(max_entries, static_cast<std::uint32_t>(clut.size()/cbpp));
        if (!entries) return POE_GE_TEX_INVALID;
    }
    const auto result = poe_ge_texture_decode_ex(source.data(),source.size(),w,h,bw,fmt,
        swizzled?1:0,clut.empty()?nullptr:clut.data(),clut.size(),cf,entries,
        s.clut_shift,s.clut_mask,s.clut_start,rgba,rgba_capacity);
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
    config.on_command = &PspGeRuntime::on_ge_command;
    config.command_user = this;
    config.memory_user = &machine_.memory();
    config.triangle_user = sink_user;
    config.user = &machine_.memory();
    config.start_address = address;
    config.max_commands = max_commands;
    config.max_call_depth = 2;
    return poe_ge_execute_display_list(&config, report);
}
} // namespace ben10::allegrex
