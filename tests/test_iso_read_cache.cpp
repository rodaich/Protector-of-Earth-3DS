#include "../runtime/ben10/psp_iso_read_cache.hpp"
#include <cassert>
#include <random>
#include <vector>
#include <iostream>
using p3p3ds::vfs::IsoReadCache;
int main() {
    std::vector<std::uint8_t> data(7*1024*1024+123);
    for (std::size_t i=0;i<data.size();++i) data[i]=static_cast<std::uint8_t>((i*31)^(i>>17));
    IsoReadCache cache;
    auto reader=[&](std::uint64_t pos,void *out,std::size_t len) {
        assert(pos<=data.size() && len<=data.size()-pos);
        std::memcpy(out,data.data()+pos,len);
        return len;
    };
    auto check=[&](std::uint64_t pos,std::size_t n) {
        std::vector<std::uint8_t> out(n);
        auto got=cache.read(data.size(),pos,out.data(),n,reader);
        auto expected=pos>=data.size()?0:std::min<std::uint64_t>(n,data.size()-pos);
        assert(got==expected);
        if(got) assert(std::memcmp(out.data(),data.data()+pos,got)==0);
    };
    check(32760,40); check(32760,40);
    assert(cache.stats().hits==2 && cache.stats().disk_reads==2);
    check(data.size()-8,40); check(data.size(),40); check(0,0);
    check(123,65536);
    assert(cache.stats().bypass_reads==1);
    std::mt19937 rng(42);
    for(int i=0;i<5000;++i) check(rng()%data.size(),rng()%70000);
    assert(cache.stats().allocated_bytes<=IsoReadCache::max_bytes);
    IsoReadCache short_cache;
    auto failing=[&](std::uint64_t pos,void *out,std::size_t len){
        if(len > 100) return std::size_t(0);
        return reader(pos,out,len);
    };
    std::uint8_t small[10]{};
    assert(short_cache.read(data.size(),99,small,10,failing)==10);
    assert(std::memcmp(small,data.data()+99,10)==0);
    assert(short_cache.stats().hits==0);
    IsoReadCache repeated;
    for(int i=0;i<1000;++i) repeated.read(data.size(),8192,small,10,reader);
    assert(repeated.stats().disk_reads==1 && repeated.stats().hits==999);
    std::cout<<"ISO cache: boundary, EOF, random, short-read, LRU, repeat PASS; "
        <<repeated.stats().disk_reads<<"/1000 physical read calls in repeated-small-read test\n";
}
