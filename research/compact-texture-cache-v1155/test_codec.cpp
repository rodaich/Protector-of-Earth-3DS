#include "psp_texture_block_codec_v1155.hpp"
#include <vector>
#include <random>
#include <cassert>
#include <iostream>
int main(){
 std::mt19937 rng(7);unsigned tests=0;
 for(unsigned j=0;j<800;++j){
  size_t n=64+rng()%32768;std::vector<uint8_t>a(n);
  for(size_t i=0;i<n;i+=64){bool u=rng()%3!=0;auto b=rng()&255;for(size_t k=i;k<std::min(n,i+64);++k)a[k]=u?b:rng()&255;}
  auto size=psp::v1155::measure(a.data(),n);std::vector<uint8_t>packed(size);assert(psp::v1155::encode(a.data(),n,packed.data(),size));assert(psp::v1155::equal(packed.data(),size,a.data(),n));
  for(unsigned k=0;k<32;++k){auto i=rng()%n;a[i]^=1;assert(!psp::v1155::equal(packed.data(),size,a.data(),n));a[i]^=1;++tests;}
  assert(!psp::v1155::equal(packed.data(),size-1,a.data(),n));
 }
 std::cout<<tests<<" randomized changed-byte refusals, 800 exact block-codec round trips PASS\n";
}
