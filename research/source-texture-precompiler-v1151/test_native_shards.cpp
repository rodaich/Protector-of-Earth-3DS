#include "psp_exact_texture_bank_v606.hpp"
#include <cassert>
#include <fstream>
#include <filesystem>
#include <iostream>
struct Memory{
 const std::uint8_t*data{};std::size_t bytes{};
 const std::uint8_t*raw_pointer(std::uint32_t a,std::size_t n)const{return a==0x08800000u&&n==bytes?data:nullptr;}
};
struct Regs{std::uint32_t clut_words{};std::array<std::uint32_t,256>clut{};};
struct Info{std::uint32_t address{},width{},height{},stride{},format{},clut_format{};bool swizzled{};};
int main(int argc,char**argv){
 assert(argc==2);unsigned total=0;
 for(unsigned shard=0;shard<4;++shard){
  auto path=std::filesystem::path(argv[1])/("native-textures-exact-v1072-"+std::to_string(shard)+".bin");
  ben10::v606::Store store;assert(store.open_explicit(path.c_str(),ben10::v606::Mode::Fast));
  std::ifstream in(path,std::ios::binary);std::vector<std::uint8_t>d((std::istreambuf_iterator<char>(in)),{});
  unsigned n=ben10::v32::le32(d.data()+8);
  for(unsigned i=0;i<n;++i){const auto*p=d.data()+12+i*92;ben10::v32::Key k;for(unsigned j=0;j<9;++j)k[j]=ben10::v32::le64(p+j*8);assert((k[0]>>62)==shard);
   const unsigned at=ben10::v32::le32(p+72),r=ben10::v32::le32(p+76),pal=ben10::v32::le32(p+80),native=ben10::v32::le32(p+84);
   assert(std::uint64_t(at)+r+pal+native<=d.size());Memory mem{d.data()+at,r};Regs regs;regs.clut_words=pal/4;std::memcpy(regs.clut.data(),d.data()+at+r,pal);
   Info info{0x08800000u,(unsigned)k[4],(unsigned)k[5],(unsigned)k[6],(unsigned)k[1],(unsigned)k[2],bool(k[3])};
   std::vector<std::uint8_t>out(native);assert(store.read(mem,regs,info,k,out.data(),native));assert(!std::memcmp(out.data(),d.data()+at+r+pal,native));
  }
  assert(store.stats.hits==n&&store.stats.bad_reads==0&&store.stats.source_mismatches==0);total+=n;
 }
 std::cout<<total<<" exact native texture reads with original raw/palette guards PASS\n";
}
