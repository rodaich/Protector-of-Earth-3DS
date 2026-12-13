#pragma once
#include <cstdint>
namespace ben10::v25 {
// A frame's native batches describe only one PSP color target. EDRAM is always
// authoritative, including CPU reads, transfers, RTT, depth and stencil.
struct Target {
    std::uint32_t address{}, stride{}, format{};
    static constexpr std::uint32_t canonical(std::uint32_t a) noexcept {
        a &= 0x1fffffffu;
        // PSP's 2 MiB EDRAM is mirrored through the 8 MiB aperture.
        return a>=0x04000000u && a<0x04800000u ? 0x04000000u|(a&0x1fffffu) : a;
    }
    bool valid() const noexcept { return address && stride>=480u && stride<=2048u && format<=3u; }
    bool matches(Target b) const noexcept {
        return valid() && b.valid() && canonical(address)==canonical(b.address) && stride==b.stride && format==b.format;
    }
};
struct SelectiveSync {
    bool enabled{}, seen{}, mixed{};
    Target target{};
    unsigned cooldown{};
#ifdef PSP_GE_V27
    bool adaptive{};
    unsigned consecutive_failures{},peak_cooldown{};
    std::uint64_t adaptive_probes{};
#endif
    std::uint64_t mismatches{}, mixed_targets{}, suppressed_draws{}, cooldown_frames{}, native_matches{};
#ifdef PSP_GE_V29
    struct Mismatch {Target draw{}, display{};std::uint64_t count{};};
    Mismatch pairs[16]{};
    std::uint64_t other_pairs{};
    void record_mismatch(Target d) noexcept {
        for(auto &p:pairs) {
            if(p.count && p.draw.address==target.address && p.draw.stride==target.stride &&
                p.draw.format==target.format && p.display.address==d.address &&
                p.display.stride==d.stride && p.display.format==d.format){++p.count;return;}
            if(!p.count){p={target,d,1};return;}
        }
        ++other_pairs;
    }
#endif
    bool would_mix(Target t) const noexcept { return enabled && seen && !target.matches(t); }
    bool observe(Target t) noexcept {
        if(!enabled) return true;
        if(!seen){target=t;seen=true;return true;}
        if(!target.matches(t)){mixed=true;++mixed_targets;return false;}
        return true;
    }
    bool admit_native() noexcept {
        if(!enabled || !cooldown)return true;
        ++suppressed_draws;return false;
    }
    bool reject(Target display) noexcept {
        // Only decline native output if a valid authoritative display exists.
        if(!enabled || !seen || !display.valid())return false;
        if(mixed || !target.matches(display)){
#ifdef PSP_GE_V29
            record_mismatch(display);
#endif
            ++mismatches;return true;
        }
        ++native_matches;return false;
    }
    void interval_done(bool valid_scanout,bool resource_fallback) noexcept {
        seen=mixed=false;target={};
        if(!enabled || !valid_scanout){
            cooldown=0;
#ifdef PSP_GE_V27
            consecutive_failures=0;
#endif
            return;
        }
        if(cooldown){--cooldown;++cooldown_frames;return;}
        // Re-probe after two intervals; never permanently disable PICA200.
        if(resource_fallback) {
            cooldown=2;
#ifdef PSP_GE_V27
            if(adaptive) {
                if(consecutive_failures<5)++consecutive_failures;
                cooldown=1u<<consecutive_failures;
                if(cooldown>peak_cooldown)peak_cooldown=cooldown;
                ++adaptive_probes;
            }
#endif
        }
        // No native attempt (e.g. a video/duplicate interval) is not
        // evidence of recovery. Successful native presentation and invalid
        // scanout call interval_done(false,false), resetting the streak.
    }
};
}
