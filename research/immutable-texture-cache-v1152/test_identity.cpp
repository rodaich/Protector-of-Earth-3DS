#include "psp_texture_identity_v36.hpp"
#include <cassert>
#include <vector>
#include <iostream>
int main(){
 psp::v36::TextureIdentity cache;cache.set_budget(100000);
 psp::v36::TextureKey k{};k[0]=1;std::vector<uint8_t>source(65536,11),mutable_bytes(source),other(65536,22);
 std::array<uint32_t,256> palette{};unsigned computed=0;
 auto h=[&](){return ++computed;};
 auto token=[&](const uint8_t*p){return 0x8000000000000000ull|static_cast<uint64_t>(reinterpret_cast<uintptr_t>(p));};
 auto a=cache.get(k,mutable_bytes.data(),mutable_bytes.size(),palette.data(),256,h);
 assert(a==1&&cache.stats().resident_bytes==66560);
 auto b=cache.get(k,source.data(),source.size(),palette.data(),256,h,0,token(source.data()),false,true);
 assert(a==b&&cache.stats().resident_bytes==1024&&cache.stats().immutable_promotions==1);
 assert(cache.get(k,source.data(),source.size(),palette.data(),256,h,0,token(source.data()),true,true)==a);
 assert(cache.stats().snapshot_failures==0);
 std::uint64_t exact=0;assert(cache.peek_exact1086(k,source.data(),source.size(),palette.data(),256,exact)&&exact==a);
 assert(cache.get(k,other.data(),other.size(),palette.data(),256,h)==2);
 assert(cache.stats().resident_bytes==66560&&!cache.peek_exact1086(k,source.data(),source.size(),palette.data(),256,exact));
 k[0]=2;assert(cache.get(k,source.data(),source.size(),palette.data(),256,h,0,token(source.data()),false,true)==3);
 assert(cache.stats().immutable_inserts==1&&cache.stats().resident_bytes==67584);
 for(unsigned i=3;i<25;++i){k[0]=i;cache.get(k,source.data(),source.size(),palette.data(),256,h,0,token(source.data()),false,true);}
 assert(cache.stats().resident_bytes<=cache.stats().budget&&cache.stats().immutable_inserts>10);
 // A token with matching bit-pattern but no lifetime authorization may not
 // be retained as an external pointer.
 cache.set_budget(100000);k[0]=100;cache.get(k,mutable_bytes.data(),mutable_bytes.size(),palette.data(),256,h,0,token(mutable_bytes.data()),false,false);
 assert(cache.stats().resident_bytes==66560);mutable_bytes[0]^=1;
 auto before=computed;assert(cache.get(k,mutable_bytes.data(),mutable_bytes.size(),palette.data(),256,h)!=before);
 std::cout<<"immutable insert/promotion, exact audit, changed bytes replacement, eviction accounting, no unauthorized borrowing PASS\n";
}
