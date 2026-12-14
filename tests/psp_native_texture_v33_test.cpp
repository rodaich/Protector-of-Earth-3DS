// Synthetic, non-game textures: reproduce the V32 repeated-read workload.
#include "../runtime/ben10/psp_native_tex_v32.hpp"
#include <cassert>
#include <iostream>
using namespace ben10::v32;
static Key key(unsigned n){return {n+100,0,0,0,256,256,256,0,0};}
static constexpr unsigned Count=79, Size=256*256*2, Repeats=5264;
static void fixture(const char* path,bool corrupt=false){
    FILE* f=std::fopen(path,"wb");assert(f);
    unsigned char h[12];std::memcpy(h,"P3NTEX01",8);put32(h+8,Count);
    assert(std::fwrite(h,1,sizeof(h),f)==sizeof(h));
    std::vector<unsigned char> data(Size);
    unsigned offset=HeaderBytes+Count*EntryBytes;
    for(unsigned n=0;n<Count;++n){
        const auto k=key(n);std::fill(data.begin(),data.end(),static_cast<unsigned char>(n));
        unsigned char b[EntryBytes];for(unsigned j=0;j<9;++j)put64(b+j*8,k[j]);
        put32(b+72,offset);put32(b+76,Size);put32(b+80,checksum(data.data(),data.size()));
        assert(std::fwrite(b,1,sizeof(b),f)==sizeof(b));offset+=Size;
    }
    for(unsigned n=0;n<Count;++n){
        std::fill(data.begin(),data.end(),static_cast<unsigned char>(n));
        if(corrupt&&n==2)data[0]^=1;
        assert(std::fwrite(data.data(),1,data.size(),f)==data.size());
    }
    assert(std::fclose(f)==0);
}
int main(int argc,char** argv){
    assert(argc==2);fixture(argv[1]);std::vector<unsigned char> out(Size);
    {
        Store s;s.set_resident_budget(12u<<20);assert(s.open(argv[1]));
        assert(s.entries()==Count&&s.stats.disk_reads==1&&s.stats.resident_entries==Count);
        const auto boot_bytes=s.stats.disk_bytes;
        for(unsigned n=0;n<Repeats;++n){
            const auto idx=n%Count;assert(s.read(key(idx),out.data(),out.size()));
            assert(out.front()==idx&&out.back()==idx);
        }
        assert(s.stats.resident_hits==Repeats&&s.stats.disk_reads==1);
        assert(s.stats.disk_bytes==boot_bytes&&s.stats.bytes==std::uint64_t(Repeats)*Size);
        std::cout<<"full: served="<<s.stats.bytes<<" disk="<<s.stats.disk_bytes<<" reads="<<s.stats.disk_reads<<"\n";
    }
    {
        Store s;s.set_resident_budget(2*Size);assert(s.open(argv[1]));
        for(unsigned n=0;n<1000;++n){
            const auto idx=n%Count;const bool ok=s.read(key(idx),out.data(),out.size());
            assert(ok==(idx<2));if(ok)assert(out.front()==idx);
        }
        assert(s.stats.disk_reads==2&&s.stats.disk_bytes==2*Size&&s.stats.bypassed>0);
        assert(s.stats.resident_entries==2);
        std::cout<<"partial: reads="<<s.stats.disk_reads<<" bypassed="<<s.stats.bypassed<<"\n";
    }
    {
        Store s;s.set_resident_budget(0);assert(s.open(argv[1]));
        assert(!s.read(key(0),out.data(),out.size())&&s.stats.disk_reads==0);
    }
    fixture(argv[1],true);
    {
        Store s;s.set_resident_budget(12u<<20);assert(s.open(argv[1]));
        assert(s.stats.bad_reads==1&&s.stats.resident_entries==Count-1);
        for(unsigned n=0;n<100;++n)assert(!s.read(key(2),out.data(),out.size()));
        assert(s.stats.bad_reads==1&&s.stats.disk_reads==1);
        assert(s.read(key(3),out.data(),out.size())&&out.front()==3);
    }
    std::cout<<"V33 resident memory and corruption: PASS\n";
}
