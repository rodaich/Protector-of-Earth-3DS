#include "../runtime/ben10/psp_raster_v27.hpp"
#include "../runtime/ben10/psp_ge_v25.hpp"
#include <cassert>
#include <iostream>
int main(){
    using namespace ben10::v27;
    for(unsigned clear=0;clear<2048;++clear)
        for(bool depth:{false,true})for(bool alpha:{false,true}){
            assert(depth_required(clear,depth)==((clear&1)?bool(clear&0x400):depth));
            assert(alpha_required(clear,alpha)==(!(clear&1)&&alpha));
        }
    ben10::v25::SelectiveSync p;
    p.enabled=p.adaptive=true;
    for(unsigned expected:{2,4,8,16,32,32}){
        assert(p.admit_native());
        p.interval_done(true,true);
        assert(p.cooldown==expected);
        for(unsigned i=0;i<expected;++i){assert(!p.admit_native());p.interval_done(true,false);}
    }
    assert(p.peak_cooldown==32&&p.adaptive_probes==6);
    p.interval_done(true,false);p.interval_done(true,true);assert(p.cooldown==32);
    p.interval_done(false,false);p.interval_done(true,true);assert(p.cooldown==2);
    p.interval_done(false,false);assert(p.admit_native()&&p.consecutive_failures==0);
    p.adaptive=false;p.interval_done(true,true);assert(p.cooldown==2);
    std::cout<<"V27 policy PASS\n";
}
