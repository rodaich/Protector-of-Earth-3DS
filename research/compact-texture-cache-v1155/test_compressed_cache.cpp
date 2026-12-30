#include "psp_texture_identity_v36.hpp"
#include <cassert>
#include <iostream>
#include <vector>
int main(){
 psp::v36::compress1155=true;psp::v36::TextureIdentity c;c.set_budget(100000);
 std::vector<std::vector<uint8_t>> textures(20,std::vector<uint8_t>(65536));
 std::array<uint32_t,256> pal{};unsigned hashes=0;
 auto compute=[&](){return ++hashes;};
 for(unsigned j=0;j<20;++j){auto&a=textures[j];for(unsigned i=0;i<a.size();++i)a[i]=uint8_t(i/64+j);
  psp::v36::TextureKey k{};k[0]=j+1;assert(c.get(k,a.data(),a.size(),pal.data(),256,compute)==j+1);}
 // Uniform textures all fit within budget barring hash bucket conflicts.
 assert(c.stats().compressed_inserts==20&&c.stats().resident_bytes<50000);
 unsigned hits=0;
 for(unsigned j=0;j<20;++j){auto&a=textures[j];psp::v36::TextureKey k{};k[0]=j+1;uint64_t exact=0;if(c.peek_exact1086(k,a.data(),a.size(),pal.data(),256,exact)){assert(exact==j+1);assert(c.get(k,a.data(),a.size(),pal.data(),256,compute)==j+1);++hits;}}
 assert(hits>=16&&c.stats().compressed_equal==hits);
 psp::v36::TextureKey k{};k[0]=20;auto&a=textures.back();a[123]^=1;auto before=hashes;assert(c.get(k,a.data(),a.size(),pal.data(),256,compute)==before+1);
 // Promotion from compressed owned bytes to persistent original source.
 const auto n=c.stats().resident_bytes;const auto token=0x8000000000000000ull|reinterpret_cast<std::uintptr_t>(a.data());
 c.get(k,a.data(),a.size(),pal.data(),256,compute,0,token,false,true);assert(c.stats().immutable_promotions==1&&c.stats().resident_bytes<n);
 c.set_budget(100000);assert(c.stats().resident_bytes==0);std::cout<<"compressed cache includes original palette, exact compare, changed source and borrow promotion; PASS\n";
}
