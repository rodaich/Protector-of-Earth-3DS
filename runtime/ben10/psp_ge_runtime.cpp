#include "psp_ge_runtime.hpp"
#include "psp_ge_memory_bridge.hpp"
#include <cstring>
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
