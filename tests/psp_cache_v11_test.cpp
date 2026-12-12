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
}
