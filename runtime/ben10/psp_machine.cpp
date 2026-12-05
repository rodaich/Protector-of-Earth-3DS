#include "psp_machine.hpp"

#include <limits>
#include <utility>
#include <vector>

namespace ben10::allegrex {

PspMachine::PspMachine() : bus_(PspMemory::make_bus(memory_)) {
    bus_.syscall = &PspMachine::dispatch_syscall;
    bus_.syscall_user = this;
}

bool PspMachine::register_syscall(std::uint32_t code, SyscallHandler handler,
                                  void *user) {
    if (code > 0xFFFFFu || !handler || syscalls_.find(code) != syscalls_.end())
        return false;
    syscalls_.emplace(code, RegisteredSyscall{handler, user});
    return true;
}

bool PspMachine::unregister_syscall(std::uint32_t code) {
    return syscalls_.erase(code) != 0;
}

void PspMachine::set_syscall_handler(SyscallHandler handler, void *user) {
    syscall_handler_ = handler;
    syscall_user_ = user;
}

bool PspMachine::dispatch_syscall(void *user, Cpu *cpu, std::uint32_t code) {
    auto *machine = static_cast<PspMachine *>(user);
    if (!machine || !cpu)
        return false;
    const auto found = machine->syscalls_.find(code);
    if (found != machine->syscalls_.end())
        return found->second.handler(found->second.user, cpu, code);
    // Retain the generic callback as an explicit host fallback for callers
    // that have not yet built a verified per-code import table.
    return machine->syscall_handler_ &&
           machine->syscall_handler_(machine->syscall_user_, cpu, code);
}

bool PspMachine::load_segment(std::uint32_t address,
                              const std::uint8_t *file_data,
                              std::size_t file_size,
                              std::size_t memory_size,
                              std::uint32_t flags) {
    if (memory_size == 0 || file_size > memory_size ||
        (file_size != 0 && file_data == nullptr))
        return false;
    if (!memory_.contains(address, memory_size))
        return false;

    const std::uint64_t begin = PspMemory::normalize_address(address);
    const std::uint64_t end = begin + memory_size;
    if (end > (std::uint64_t{1} << 32))
        return false;
    for (const auto &loaded : loaded_segments_) {
        const std::uint64_t other_begin = loaded.address;
        const std::uint64_t other_end = other_begin + loaded.size;
        if (begin < other_end && other_begin < end)
            return false;
    }

    // Validate the entire range and all overlap conditions before mutating RAM.
    if (file_size && !memory_.write_block(address, file_data, file_size))
        return false;
    const std::uint64_t bss_address = begin + file_size;
    if (memory_size > file_size &&
        !memory_.zero(static_cast<std::uint32_t>(bss_address),
                      memory_size - file_size))
        return false;

    loaded_segments_.push_back({static_cast<std::uint32_t>(begin), memory_size, flags});
    return true;
}

bool PspMachine::load_module(const SegmentImage *segments, std::size_t segment_count,
                             std::uint32_t entry_address,
                             std::uint32_t global_pointer,
                             std::uint32_t stack_pointer) {
    if (!segments || segment_count == 0 || !loaded_segments_.empty())
        return false;
    if ((entry_address & 3u) != 0u)
        return false;
    if (global_pointer != 0u && !memory_.contains_ram(global_pointer, 1u))
        return false;
    if (stack_pointer != 0u &&
        ((stack_pointer & 7u) != 0u || stack_pointer < 16u ||
         !memory_.contains_ram(stack_pointer - 16u, 16u)))
        return false;

    const std::uint64_t entry = PspMemory::normalize_address(entry_address);
    bool executable_entry = false;
    std::vector<std::pair<std::uint64_t, std::uint64_t>> ranges;
    ranges.reserve(segment_count);
    for (std::size_t i = 0; i < segment_count; ++i) {
        const auto &segment = segments[i];
        if (segment.memory_size == 0 || segment.file_size > segment.memory_size ||
            (segment.file_size != 0 && segment.file_data == nullptr) ||
            !memory_.contains(segment.address, segment.memory_size))
            return false;
        const std::uint64_t begin = PspMemory::normalize_address(segment.address);
        const std::uint64_t end = begin + segment.memory_size;
        if (end > (std::uint64_t{1} << 32))
            return false;
        for (const auto &other : ranges) {
            if (begin < other.second && other.first < end)
                return false;
        }
        ranges.emplace_back(begin, end);
        if ((segment.flags & kSegmentExecutable) != 0u &&
            entry >= begin && entry + 4u <= end)
            executable_entry = true;
    }
    if (!executable_entry)
        return false;

    // All guest ranges and startup registers are validated before the first
    // byte is written. load_segment then performs the same checks per segment.
    for (std::size_t i = 0; i < segment_count; ++i) {
        const auto &segment = segments[i];
        if (!load_segment(segment.address, segment.file_data, segment.file_size,
                          segment.memory_size, segment.flags))
            return false;
    }
    return start(entry_address, global_pointer, stack_pointer);
}

bool PspMachine::load_module_package(const std::uint8_t *data, std::size_t size,
                                        std::uint32_t stack_pointer) {
    // B10P v1: magic[4], version:u16, count:u16, entry:u32, gp:u32,
    // descriptor_offset:u32. Each 20-byte descriptor:
    // address, file_size, memory_size, flags, payload_offset (all u32).
    if (!data || size < 20u || data[0] != 'B' || data[1] != '1' ||
        data[2] != '0' || data[3] != 'P')
        return false;
    const auto u16 = [data, size](std::size_t off, std::uint16_t &out) {
        if (off > size || size - off < 2u) return false;
        out = static_cast<std::uint16_t>(data[off]) |
              static_cast<std::uint16_t>(data[off + 1u] << 8u);
        return true;
    };
    const auto u32 = [data, size](std::size_t off, std::uint32_t &out) {
        if (off > size || size - off < 4u) return false;
        out = static_cast<std::uint32_t>(data[off]) |
              (static_cast<std::uint32_t>(data[off + 1u]) << 8u) |
              (static_cast<std::uint32_t>(data[off + 2u]) << 16u) |
              (static_cast<std::uint32_t>(data[off + 3u]) << 24u);
        return true;
    };
    std::uint16_t version = 0, count = 0;
    std::uint32_t entry = 0, gp = 0, descriptor_offset = 0;
    if (!u16(4, version) || !u16(6, count) || !u32(8, entry) ||
        !u32(12, gp) || !u32(16, descriptor_offset) ||
        version != 1u || count == 0u || count > 32u)
        return false;
    const std::size_t table_bytes = static_cast<std::size_t>(count) * 20u;
    if (descriptor_offset > size || table_bytes > size - descriptor_offset)
        return false;
    const std::size_t table_end = descriptor_offset + table_bytes;
    std::vector<SegmentImage> images;
    images.reserve(count);
    std::vector<std::pair<std::size_t, std::size_t>> payload_ranges;
    payload_ranges.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const std::size_t d = descriptor_offset + i * 20u;
        std::uint32_t address = 0, file_size = 0, memory_size = 0;
        std::uint32_t flags = 0, payload_offset = 0;
        if (!u32(d, address) || !u32(d + 4u, file_size) ||
            !u32(d + 8u, memory_size) || !u32(d + 12u, flags) ||
            !u32(d + 16u, payload_offset) || memory_size == 0u ||
            file_size > memory_size || payload_offset < table_end ||
            payload_offset > size || file_size > size - payload_offset)
            return false;
        const std::size_t payload_end = static_cast<std::size_t>(payload_offset) + file_size;
        for (const auto &range : payload_ranges) {
            if (payload_offset < range.second && range.first < payload_end)
                return false;
        }
        payload_ranges.emplace_back(payload_offset, payload_end);
        images.push_back(SegmentImage{address, file_size ? data + payload_offset : nullptr,
                                      file_size, memory_size, flags});
    }
    return load_module(images.data(), images.size(), entry, gp, stack_pointer);
}

bool PspMachine::start(std::uint32_t entry_address) {
    return start(entry_address, 0u, 0u);
}

bool PspMachine::start(std::uint32_t entry_address,
                       std::uint32_t global_pointer,
                       std::uint32_t stack_pointer) {
    if ((entry_address & 3u) != 0u || !memory_.contains(entry_address, 4))
        return false;

    bool executable_entry = false;
    const std::uint64_t entry = PspMemory::normalize_address(entry_address);
    for (const auto &segment : loaded_segments_) {
        const std::uint64_t begin = segment.address;
        const std::uint64_t end = begin + segment.size;
        if ((segment.flags & kSegmentExecutable) != 0u &&
            entry >= begin && entry + 4u <= end) {
            executable_entry = true;
            break;
        }
    }
    if (!executable_entry)
        return false;

    if (global_pointer != 0u && !memory_.contains_ram(global_pointer, 1u))
        return false;
    if (stack_pointer != 0u &&
        ((stack_pointer & 7u) != 0u || stack_pointer < 16u ||
         !memory_.contains_ram(stack_pointer - 16u, 16u)))
        return false;

    reset(cpu_, entry_address);
    cpu_.gpr[28] = global_pointer; // $gp
    cpu_.gpr[29] = stack_pointer;  // $sp
    cpu_.gpr[0] = 0u;
    return true;
}

Fault PspMachine::step() {
    return allegrex::step(cpu_, bus_);
}

Fault PspMachine::run(std::size_t max_instructions) {
    for (std::size_t i = 0; i < max_instructions; ++i) {
        const Fault result = step();
        if (result != Fault::None)
            return result;
    }
    return Fault::None;
}

} // namespace ben10::allegrex
