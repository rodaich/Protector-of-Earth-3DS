#include "../runtime/ben10/psp_native_geometry_v39.hpp"
#include "../runtime/ben10/psp_ge_v39.hpp"
#include "../runtime/ben10/psp_read_ahead_v39.hpp"
#include <cassert>
#include <chrono>
#include <filesystem>
#include <random>
#include <thread>
#include <vector>
#include <fstream>
using namespace psp::v39;
static std::array<std::uint32_t,20> observe(std::array<std::uint32_t,20> k){
    // Model all operands actually consumed by existing apply_fragment_state.
    std::array<std::uint32_t,20> v{};
    if(k[15]&1u){v[15]=k[15]&0x701;return v;}
    v[16]=k[16];if(k[16]){v[0]=k[0]&0x10107u;if((v[0]&7u)==2u)v[1]=k[1];}
    v[2]=k[2];if(k[2])v[3]=k[3]&0xff07u;
    v[4]=k[4];if(k[4]){v[5]=k[5];v[6]=k[6];v[7]=k[7];}
    v[8]=k[8];v[9]=k[9];if(k[9]){v[10]=k[10]&7u;v[11]=k[11]&1u;}
    if(k[12]&&!k[17]){v[12]=1;v[13]=((k[13]&1u)!=0u)==(k[14]!=0u);}
    return v;
}
int main(int argc,char** argv){
    assert(argc==4);
    const std::string capture=argv[1], pack=argv[2], io=argv[3];
    constexpr std::string_view digest="0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
    std::array<std::uint8_t,72> out{}, loaded{};
    std::array<std::uint8_t,16> raw{};
    for(unsigned i=0;i<raw.size();++i)raw[i]=i;
    for(unsigned i=0;i<out.size();++i)out[i]=i+3;
    const GeometryKey k{{0x08810000,1,2,0,16},36};
    if(std::string_view(argv[1])!="-"){
        NativeGeometry bank;
        assert(bank.capture(capture.c_str(),digest));
        bank.remember(k,raw.data(),out.data());bank.remember(k,raw.data(),out.data());
        assert(bank.stats().captured==1);
        raw[0]=8;out[0]=9;bank.remember(k,raw.data(),out.data());
        assert(bank.stats().captured==2);bank.finish();
        assert(!bank.capture(capture.c_str(),digest));
        std::puts("V39 synthetic capture: 2 exact source variants");
        return 0;
    }
    NativeGeometry bank;
    assert(!bank.load(pack.c_str(),"wrong"));
    assert(!bank.load(pack.c_str(),digest,80));
    assert(bank.load(pack.c_str(),digest));
    assert(bank.stats().entries==2);
    assert(bank.lookup(k,raw.data(),loaded.data())&&out==loaded);
    raw[0]=8;out[0]=9;assert(bank.lookup(k,raw.data(),loaded.data())&&out==loaded);
    raw[0]=7;assert(!bank.lookup(k,raw.data(),loaded.data()));
    for(unsigned i=0;i<32;++i)assert(env_index(env_func(i))==i);
    std::mt19937 rng(39);IndexRanges ranges;
    for(unsigned trial=0;trial<100000;++trial){
        std::array<std::uint32_t,20> k1{};
        for(auto& v:k1)v=rng()&0xffffffu;
        for(auto j:{2,4,9,12,14,16,17})k1[j]&=1u;
        // Canonicalization must not change any translated operand.
        assert(observe(k1)==observe(material_key(k1)));
        auto a=material_key(k1);
        assert(a==material_key(a));
        std::array<std::uint8_t,64> bytes{};
        for(auto& b:bytes)b=static_cast<std::uint8_t>(rng());
        auto reader=[&](unsigned index){return std::uint32_t(bytes[2*index]|(bytes[2*index+1]<<8));};
        std::uint32_t lo=~0u,hi=0;
        for(unsigned i=0;i<32;++i){lo=std::min(lo,reader(i));hi=std::max(hi,reader(i));}
        std::uint32_t a_lo,a_hi;
        ranges.range(0x1000,32,2,bytes.data(),reader,a_lo,a_hi);assert(lo==a_lo&&hi==a_hi);
        ranges.range(0x1000,32,2,bytes.data(),reader,a_lo,a_hi);assert(lo==a_lo&&hi==a_hi);
        bytes[63]^=255;
        ranges.range(0x1000,32,2,bytes.data(),reader,a_lo,a_hi);
        lo=~0u;hi=0;for(unsigned i=0;i<32;++i){lo=std::min(lo,reader(i));hi=std::max(hi,reader(i));}
        assert(lo==a_lo&&hi==a_hi);
    }
    assert(ranges.hits==100000);
    std::vector<std::uint8_t> fixture(3*ReadAhead::block+17);
    for(unsigned i=0;i<fixture.size();++i)fixture[i]=static_cast<std::uint8_t>((i*17u)^(i>>9));
    {std::ofstream f(io,std::ios::binary);f.write(reinterpret_cast<const char*>(fixture.data()),fixture.size());}
    auto file=std::make_shared<const ReadAhead::File>(ReadAhead::File{io,fixture.size()});
    auto worker=std::make_unique<ReadAhead>();
    assert(worker->start());
    std::array<std::uint8_t,128> result{};
    assert(!worker->get(file,ReadAhead::block,result.data(),result.size()));
    auto wait=[&](std::uint64_t requested){for(int i=0;i<2000&&worker->stats().completed<requested;++i)std::this_thread::sleep_for(std::chrono::milliseconds(1));assert(worker->stats().completed>=requested);};
    worker->next(file,ReadAhead::block);wait(1);
    assert(worker->get(file,ReadAhead::block+123,result.data(),result.size()));
    assert(!std::memcmp(result.data(),fixture.data()+ReadAhead::block+123,result.size()));
    worker->next(file,ReadAhead::block+123);wait(2);
    assert(worker->get(file,2*ReadAhead::block+1,result.data(),result.size()));
    assert(!std::memcmp(result.data(),fixture.data()+2*ReadAhead::block+1,result.size()));
    worker->next(file,3*ReadAhead::block);wait(3);
    assert(!worker->get(file,3*ReadAhead::block,result.data(),result.size()));
    assert(worker->get(file,3*ReadAhead::block,result.data(),17));
    assert(!std::memcmp(result.data(),fixture.data()+3*ReadAhead::block,17));
    worker->stop();
    assert(!worker->get(file,ReadAhead::block,result.data(),result.size()));
    std::filesystem::remove(io);
    std::printf("V39 native bank/100k material states/300k index lookups/read-ahead: PASS (index hits=%llu io hits=%llu bytes=%llu)\n",(unsigned long long)ranges.hits,(unsigned long long)worker->stats().hits,(unsigned long long)worker->stats().bytes);
}
