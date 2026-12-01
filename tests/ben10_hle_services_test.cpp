#include "ben10_hle_services.hpp"
#include "p3p3ds/kernel_state.hpp"
#include "psprecomp/runtime.hpp"

#include <cassert>
#include <cstdint>

int main() {
    psprecomp::Runtime runtime;
    p3p3ds::KernelState kernel;
    ben10::register_extra_psp_hle_services(runtime, kernel);

    constexpr std::uint32_t sema_info = 0x08000100u;
    constexpr std::uint32_t event_info = 0x08000200u;

    const auto sema = kernel.threads().create_sema("ben10_test_sema", 0x100u, 2, 7);
    assert(sema > 0);
    runtime.memory().store32(sema_info, 56u);
    psprecomp::AllegrexContext ctx{};
    ctx.gpr[4] = static_cast<std::uint32_t>(sema);
    ctx.gpr[5] = sema_info;
    runtime.invoke_import("ThreadManForUser", 0xBC6FEBC5u, ctx);
    assert(ctx.gpr[2] == 0u);
    assert(runtime.memory().load32(sema_info) == 56u);
    assert(runtime.memory().load32(sema_info + 36u) == 0x100u);
    assert(runtime.memory().load32(sema_info + 40u) == 2u);
    assert(runtime.memory().load32(sema_info + 44u) == 2u);
    assert(runtime.memory().load32(sema_info + 48u) == 7u);
    assert(runtime.memory().load32(sema_info + 52u) == 0u);
    assert(runtime.memory().load8(sema_info + 4u) == 'b');

    const auto event = kernel.threads().create_event_flag("ben10_test_event", 0x200u, 0xA5u);
    assert(event > 0);
    runtime.memory().store32(event_info, 52u);
    ctx = {};
    ctx.gpr[4] = static_cast<std::uint32_t>(event);
    ctx.gpr[5] = event_info;
    runtime.invoke_import("ThreadManForUser", 0xA66B0120u, ctx);
    assert(ctx.gpr[2] == 0u);
    assert(runtime.memory().load32(event_info) == 52u);
    assert(runtime.memory().load32(event_info + 36u) == 0x200u);
    assert(runtime.memory().load32(event_info + 40u) == 0xA5u);
    assert(runtime.memory().load32(event_info + 44u) == 0xA5u);
    assert(runtime.memory().load32(event_info + 48u) == 0u);
    assert(runtime.memory().load8(event_info + 4u) == 'b');

    // Invalid IDs return the documented PSP kernel object errors.
    ctx = {};
    ctx.gpr[4] = 0x7FFFFFFFu;
    ctx.gpr[5] = sema_info;
    runtime.invoke_import("ThreadManForUser", 0xBC6FEBC5u, ctx);
    assert(ctx.gpr[2] == 0x80020199u);
    ctx = {};
    ctx.gpr[4] = 0x7FFFFFFFu;
    ctx.gpr[5] = event_info;
    runtime.invoke_import("ThreadManForUser", 0xA66B0120u, ctx);
    assert(ctx.gpr[2] == 0x8002019Au);

    // Too-small guest structures are rejected without writing past the header.
    runtime.memory().store32(sema_info, 4u);
    ctx = {};
    ctx.gpr[4] = static_cast<std::uint32_t>(sema);
    ctx.gpr[5] = sema_info;
    runtime.invoke_import("ThreadManForUser", 0xBC6FEBC5u, ctx);
    assert(ctx.gpr[2] == 0x80000103u);
    return 0;
}
