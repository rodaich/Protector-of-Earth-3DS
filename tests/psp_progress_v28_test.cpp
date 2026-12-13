#include "../runtime/ben10/psp_progress_v28.hpp"
#include "../runtime/ben10/psp_ge_v25.hpp"
#include <cassert>
#include <cstdio>
int main() {
    ben10::v28::Progress p;
    assert(!p.note(0,0,0,0));
    p.enabled=true;
    for(unsigned i=0;i<=1800;++i) {
        bool expected=i==300||i==900||i==1500;
        assert(p.note(i,1,2,3)==expected);
    }
    assert(!p.note(1801,1,2,4));
    assert(p.unchanged==0);
    assert(!p.note(2100,1,3,4));
    assert(!p.note(2400,2,3,4));
    assert(p.note(2700,2,3,4));
    ben10::v25::SelectiveSync sync;
    using ben10::v25::Target;
    Target a{0x04000000,512,3},same{0x04200000,512,3},other{0x04001000,512,3};
    sync.enabled=true;
    assert(!sync.would_mix(a));assert(sync.observe(a));
    assert(!sync.would_mix(same));assert(sync.observe(same));
    assert(sync.would_mix(other));assert(!sync.observe(other));
    assert(sync.mixed&&sync.mixed_targets==1);
    sync.interval_done(true,false);assert(!sync.would_mix(other));
    std::puts("V28 bounded no-progress telemetry PASS");
}
