#include "../runtime/ben10/psp_ge_v25.hpp"
#include "../runtime/ben10/psp_save_v25.hpp"
#include <cassert>
int main() {
    using namespace ben10::v25;
    SelectiveSync p;
    Target a{0x04000000,512,3}, alias{0x44200000,512,3}, b{0x04088000,512,3};
    assert(a.matches(alias));assert(!a.matches(b));
    assert(p.observe(a)&&p.observe(b)&&!p.reject(b));
    p.enabled=true;
    assert(p.observe(a));assert(!p.reject(alias));assert(p.reject(b));assert(!p.observe(b));
    p.interval_done(true,true);assert(p.cooldown==2&&!p.admit_native());
    p.interval_done(true,true);assert(p.cooldown==1&&!p.admit_native());
    p.interval_done(true,false);assert(p.cooldown==0&&p.admit_native());
    p.interval_done(true,true);p.interval_done(false,false);assert(p.admit_native());
    assert(p.mixed_targets==1&&p.mismatches==1&&p.suppressed_draws==2&&p.cooldown_frames==2);
    {Timer t{.sum=saves.update_us,.maximum=&saves.max_update_us};}
    assert(saves.update_us>=saves.max_update_us);
}
