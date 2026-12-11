#include "../runtime/ben10/psp_iso_read_cache.hpp"
#include <cassert>
#include <vector>
#include <cstring>
#include <iostream>
using p3p3ds::vfs::IsoReadCache;
int main() {
    IsoReadCache cache;
    static_assert(IsoReadCache::max_bytes == PSP_ISO_CACHE_SETS*2*32768ull);
    std::vector<unsigned char> image(1024*1024+17), out(90000);
    for(std::size_t i=0;i<image.size();++i) image[i]=(i*17+i/11)&255;
    auto reader=[&](std::uint64_t pos, void *dst, std::size_t n){
        assert(pos+n<=image.size());
        std::memcpy(dst,image.data()+pos,n);return n;
    };
    auto check=[&](std::size_t pos,std::size_t len){
        auto n=cache.read(image.size(),pos,out.data(),len,reader);
        assert(n==std::min(len,image.size()-pos));
        assert(!std::memcmp(out.data(),image.data()+pos,n));
    };
    check(32750,90);auto before=cache.stats();
    check(32750,90);assert(cache.stats().hits>before.hits);
    check(1000,80000);check(image.size()-17,100);
    assert(cache.stats().allocated_bytes<=IsoReadCache::max_bytes);
    std::cout<<"cache regression OK: "<<IsoReadCache::max_bytes<<" bytes max\n";
}
