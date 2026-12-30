#include "psp_stratwad_load_bind_v1190.hpp"
#include <cassert>
#include <vector>
int main(){
 for(unsigned size: {1u,16u,55u,56u,63u,64u,65u,1024u,8193u}){
  std::vector<std::uint8_t> d(size);for(unsigned i=0;i<size;++i)d[i]=std::uint8_t(i*17u+19u);
  auto expected=psp::v1014::digest(d);
  for(unsigned n:{1u,7u,64u,127u,1024u}){
   psp::v1190::ShaStream sha;
   for(unsigned i=0;i<size;i+=n)sha.update(std::span<const std::uint8_t>(d.data()+i,std::min(n,size-i)));
   assert(sha.finish()==expected);
  }
 }
}
