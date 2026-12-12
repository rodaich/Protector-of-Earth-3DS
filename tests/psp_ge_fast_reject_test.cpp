#include "../runtime/ben10/psp_ge_fast_reject.hpp"
#include <cassert>
#include <cstdint>
#include <cstdio>
static bool compare(unsigned f,unsigned a,unsigned b) {
    switch(f) {
    case 0:return false; case 1:return true; case 2:return a==b; case 3:return a!=b;
    case 4:return a<b; case 5:return a<=b; case 6:return a>b; default:return a>=b;
    }
}
int main() {
    unsigned skipped=0;
    for(unsigned m=0;m<256;++m) for(unsigned r=0;r<256;++r) for(unsigned f=0;f<8;++f) {
        auto cmd=m<<16|r<<8|f;
        auto reject=ben10::ge_draw_has_no_effect(0,0,1,cmd);
        if(reject) { ++skipped; for(unsigned a=0;a<256;++a) assert(!compare(f,a&m,r&m)); }
        assert(!ben10::ge_draw_has_no_effect(1,0,1,cmd));
        assert(!ben10::ge_draw_has_no_effect(0,1,1,cmd));
        assert(!ben10::ge_draw_has_no_effect(0,0,0,cmd));
    }
    assert(skipped>0);
    std::printf("Verified %u statically rejected configurations against all alpha values\n",skipped);
}
