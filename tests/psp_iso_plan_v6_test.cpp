#include "../runtime/ben10/psp_iso_read_cache.hpp"
#include <cassert>
#include <vector>
#include <cstdio>
using Cache=p3p3ds::vfs::IsoReadCache;
int main(){
    constexpr auto B=Cache::block_size;
    std::vector<std::uint8_t> image(8*B+123), out(4*B);
    for(std::size_t i=0;i<image.size();++i) image[i]=static_cast<std::uint8_t>((i*13+i/256)%251);
    auto reader=[&](std::uint64_t pos,void *dest,std::size_t n){
        assert(pos+n<=image.size()); std::memcpy(dest,image.data()+pos,n); return n;
    };
    Cache c;
    const std::uint64_t plan[]={0,1,2,8};
    c.configure_plan(plan,4);
    auto verify=[&](std::size_t pos,std::size_t n){
        const auto got=c.read(image.size(),pos,out.data(),n,reader);
        assert(got==n);assert(std::memcmp(out.data(),image.data()+pos,n)==0);
    };
    verify(0,4*B);
    auto cold=c.stats();assert(cold.disk_reads==1 && cold.planned_seed_blocks==3);
    verify(0,4*B);
    auto warm=c.stats();assert(warm.disk_reads-cold.disk_reads==1 && warm.disk_bytes-cold.disk_bytes==B);
    assert(warm.planned_bytes==3*B && warm.planned_requests==3);
    verify(B-7,2*B+20);verify(6*B,2*B+123);
    verify(6*B,2*B+123); // tail block uses actual valid byte count
    assert(c.trace()[0].count>=2);
    Cache empty;empty.configure_plan(nullptr,0);
    assert(empty.read(image.size(),0,out.data(),out.size(),reader)==out.size());
    assert(empty.stats().disk_reads==1 && empty.stats().allocated_bytes==0);
    Cache partial;partial.configure_plan(plan,4);
    auto short_reader=[&](std::uint64_t pos,void *dest,std::size_t n){return reader(pos,dest,n/2);};
    assert(partial.read(image.size(),0,out.data(),out.size(),short_reader)==out.size()/2);
    assert(std::memcmp(out.data(),image.data(),out.size()/2)==0);
    assert(partial.stats().planned_seed_blocks==2);
    std::printf("V6 plan regression: cold 1 SD operation, repeated read 75%% fewer SD bytes; exact payload verified\n");
}
