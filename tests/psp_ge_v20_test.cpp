#include "../runtime/ben10/psp_ge_texture_v20.hpp"
#include <cassert>
#include <array>
#include <cstdint>
#include <cstdio>
int main() {
    using namespace ben10::ge_v20;
    std::array<std::uint32_t,12> a{}, b{};
    a[0]=0x04000000; b[0]=0x08800000;
    assert(same_texture_meta(a,b));
    for(unsigned i=1;i<12;i++) { b[i]=1; assert(!same_texture_meta(a,b)); b[i]=0; }
    for(unsigned alpha=0;alpha<256;alpha++) for(unsigned t=0;t<256;t++) {
        std::array<std::uint8_t,4> c{255,255,255,static_cast<std::uint8_t>(alpha)};
        std::array<std::uint8_t,4> tex{7,99,241,static_cast<std::uint8_t>(t)},out{};
        for(unsigned flag: {0u,0x100u}) {
            assert(shade_common(flag,c,tex,out));
            assert(out[0]==7 && out[1]==99 && out[2]==241 && out[3]==(flag?alpha*t/255:alpha));
            assert(shade_common(flag|3,c,tex,out));
            assert(out[3]==(flag?t:alpha));
        }
        assert(!shade_common(0x10000u,c,tex,out));
        c[0]=254;
        assert(!shade_common(0,c,tex,out));
    }
    std::puts("V20 metadata and exact shader combine regression passed");
}
