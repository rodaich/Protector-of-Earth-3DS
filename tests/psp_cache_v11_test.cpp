#include "../runtime/ben10/psp_iso_read_cache.hpp"
#include <cassert>
#include <vector>
int main(){
    using C=p3p3ds::vfs::IsoReadCache;
    constexpr auto B=C::block_size;
    C c; c.configure_plan(nullptr,0);
    std::vector<unsigned char> data(4*B,42), out(4*B);
    auto read=[&](std::uint64_t p,void* o,std::size_t n){std::memcpy(o,data.data()+p,n);return n;};
    assert(c.read(data.size(),0,out.data(),out.size(),read)==out.size());
    assert(c.stats().disk_reads==1 && c.stats().allocated_bytes==4*B);
    assert(c.read(data.size(),B,out.data(),B,read)==B);
    assert(c.stats().disk_reads==1 && c.stats().hits==1);
    assert(out[0]==42);
#ifdef PSP_GE_V26
    std::fill(out.begin(),out.end(),0);
    assert(c.read(data.size(),0,out.data(),out.size(),read)==out.size());
    assert(out==data && c.stats().disk_reads==1 && c.stats().v26_large_hits==1);
    assert(c.stats().v26_large_bytes==out.size());
    C cold; cold.configure_plan(nullptr,0);
    assert(cold.read(data.size(),0,out.data(),out.size(),read)==out.size());
    assert(cold.stats().disk_reads==1 && cold.stats().v26_large_hits==0);
#endif
}
