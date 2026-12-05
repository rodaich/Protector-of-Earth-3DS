#pragma once

#include "psp_memory.hpp"

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace ben10::allegrex {

// Minimal execution container joining the portable CPU core and PSP memory.
// ELF/PRX parsing and relocation stay in the host-side loader; callers pass
// already-relocated PT_LOAD bytes and their runtime addresses here.
class PspMachine {
public:
    PspMachine();
    PspMemory &memory() { return memory_; }
    const PspMemory &memory() const { return memory_; }
    Cpu &cpu() { return cpu_; }
    const Cpu &cpu() const { return cpu_; }
    Bus &bus() { return bus_; }

    using SyscallHandler = bool (*)(void *user, Cpu *cpu, std::uint32_t code);
    void set_syscall_handler(SyscallHandler handler, void *user = nullptr);
    // Register an exact Allegrex SYSCALL code. Duplicate codes and values
    // outside the 20-bit instruction field are rejected.
    bool register_syscall(std::uint32_t code, SyscallHandler handler,
                          void *user = nullptr);
    bool unregister_syscall(std::uint32_t code);

    static constexpr std::uint32_t kSegmentExecutable = 1u;

    struct SegmentImage {
        std::uint32_t address = 0;
        const std::uint8_t *file_data = nullptr;
        std::size_t file_size = 0;
        std::size_t memory_size = 0;
        std::uint32_t flags = 0;
    };

    // Loads a complete already-relocated module as one validated operation.
    // The caller supplies the PT_LOAD images, entry, relocated GP and stack.
    bool load_module(const SegmentImage *segments, std::size_t segment_count,
                     std::uint32_t entry_address, std::uint32_t global_pointer,
                     std::uint32_t stack_pointer);
    // Loads a bounded B10P v1 package emitted by tools/pack_psp_runtime.py.
    // stack_pointer is supplied by the runtime; no stack is embedded in the package.
    bool load_module_package(const std::uint8_t *data, std::size_t size,
                             std::uint32_t stack_pointer);

    // flags uses the ELF PT_LOAD p_flags bit layout (PF_X == bit 0).
    // Overlapping PT_LOAD ranges are rejected rather than silently overwritten.
    bool load_segment(std::uint32_t address, const std::uint8_t *file_data,
                      std::size_t file_size, std::size_t memory_size,
                      std::uint32_t flags = kSegmentExecutable);
    bool start(std::uint32_t entry_address);
    // Starts with the PSP ABI global pointer and a caller-supplied stack top.
    // SP must be 8-byte aligned with at least 16 mapped bytes below it.
    bool start(std::uint32_t entry_address, std::uint32_t global_pointer,
               std::uint32_t stack_pointer);
    Fault step();
    // Executes at most max_instructions. Returns None on a trap-free budget
    // exhaustion; inspect cpu().instructions to distinguish it from exit.
    Fault run(std::size_t max_instructions);

private:
    static bool dispatch_syscall(void *user, Cpu *cpu, std::uint32_t code);
    struct RegisteredSyscall { SyscallHandler handler; void *user; };
    std::unordered_map<std::uint32_t, RegisteredSyscall> syscalls_;
    SyscallHandler syscall_handler_ = nullptr;
    void *syscall_user_ = nullptr;
    struct LoadedSegment { std::uint32_t address; std::size_t size; std::uint32_t flags; };
    PspMemory memory_;
    std::vector<LoadedSegment> loaded_segments_;
    Cpu cpu_{};
    Bus bus_{};
};

} // namespace ben10::allegrex
