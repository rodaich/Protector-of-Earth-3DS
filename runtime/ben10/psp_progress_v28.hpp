#pragma once
#include <cstdint>
namespace ben10::v28 {
// Read-only run diagnostics: no guest timer, memory, thread or input mutation.
struct Progress {
    bool enabled{};
    bool initialized{};
    std::uint64_t presentations{}, draws{}, reads{}, unchanged{}, last_change{};
    bool note(std::uint64_t vblank,std::uint64_t p,std::uint64_t d,std::uint64_t r) noexcept {
        if(!enabled)return false;
        if(!initialized||p!=presentations||d!=draws||r!=reads||vblank<last_change) {
            initialized=true;presentations=p;draws=d;reads=r;last_change=vblank;unchanged=0;
            return false;
        }
        unchanged=vblank-last_change;
        return unchanged>=300u && (unchanged-300u)%600u==0u;
    }
};
}
