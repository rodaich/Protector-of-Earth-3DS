#pragma once
#include <cstdint>
#include <algorithm>
namespace psp::v1021 {
using U=std::uint32_t;
constexpr U MiB=1024u*1024u;
constexpr U page(U n) noexcept { return n&~0xfffu; }
struct Plan { U app_cap, linear; };
/* Installed applications need an ordinary-heap floor for PSP RAM, HLE
 * objects and native registration. Keep the existing 3DSX split unchanged.
 * Do not request additional permissions / developer memory modes. */
constexpr Plan plan(U budget,U original_app_cap,U original_linear,bool installed_direct) noexcept {
    if(!installed_direct) return {original_app_cap,original_linear};
    constexpr U max_app=88u*MiB;
    constexpr U min_linear=12u*MiB;
    constexpr U preferred_app=76u*MiB;
    // On tight budgets preserve enough linear memory for GPU/DSP, then give
    // the remaining ordinary heap to the runtime rather than texture caches.
    U lin=std::min(original_linear, std::max(std::min(min_linear,budget/6u),
                      budget>preferred_app?budget-preferred_app:0u));
    return {max_app,page(lin)};
}
constexpr U select_available(U old_fallback,U resource,bool resource_ok,U physical,bool physical_ok,bool installed) noexcept {
    if(!installed) return resource_ok?resource:old_fallback;
    if(resource_ok&&physical_ok) return std::min(resource,physical);
    if(resource_ok) return resource;
    // If commit query fails, use only a successful actual APPLICATION
    // region measurement. Kernel allocation still enforces process limits.
    if(physical_ok) return physical;
    return old_fallback;
}
static_assert(plan(90050560u,72u*MiB,20u*MiB,true).linear==12u*MiB);
static_assert(plan(90050560u,72u*MiB,20u*MiB,false).linear==20u*MiB);
}
