#pragma once
#include "psp_machine.hpp"
extern "C" {
#include "../../3ds-test/source/poe_ge_exec.h"
}
namespace ben10::allegrex {
/* Entry point for the PSP GE HLE path. It executes a GE display list against
 * the same guest RAM/VRAM/scratchpad that Allegrex loads and stores use.
 * The caller supplies the PICA200 triangle sink; this keeps the CPU runtime
 * portable and avoids pulling Citro3D into host-side tests.
 */
class PspGeRuntime {
public:
    explicit PspGeRuntime(PspMachine &machine);
    void reset();
    PoeGeState &state() { return state_; }
    const PoeGeState &state() const { return state_; }
    PoeGeExecResult execute_display_list(std::uint32_t address,
        std::size_t max_commands, PoeGePipelineTriangleFn triangle_sink,
        void *triangle_user, PoeGeExecReport *report);
private:
    static int read_display_word(void *user, std::uint32_t address,
                                 std::uint32_t *word);
    PspMachine &machine_;
    PoeGeAddressState address_state_{};
    PoeGeState state_{};
};
} // namespace ben10::allegrex
