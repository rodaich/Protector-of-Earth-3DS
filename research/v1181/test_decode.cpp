#include <array>
#include <cassert>
#include <cstdint>
#include <random>
struct State {std::array<std::uint32_t,32> g{};std::uint32_t r4{},r16{},local_pc{},entry_id{},ctx_pc{},transfers{};};
bool original(State&s,std::uint32_t target){
    auto word=s.r4;
    s.g[17]=((word>>16u)&255u)<<2u;s.g[18]=((word>>8u)&255u)<<2u;
    s.r4=word&255u;s.g[5]=word>>24u;s.r4<<=2u;s.r16+=4u;
    s.g[17]+=s.g[23];s.g[18]+=s.g[21];s.g[6]=s.g[5]<256u?1u:0u;s.r4+=s.g[22];
    s.g[5]<<=2u;s.g[1]=(2191u<<16u)+s.g[5];s.g[1]=target;s.local_pc=target;
    if(++s.transfers<2048u){s.entry_id=0;return true;}s.ctx_pc=target;return false;
}
bool specialized(State&s,std::uint32_t target,std::uint32_t w){
    auto op=w>>24,aa=(w>>16)&255,bb=(w>>8)&255,cc=w&255;
    s.g[17]=aa*4+s.g[23];s.g[18]=bb*4+s.g[21];s.r4=cc*4+s.g[22];s.r16+=4u;
    s.g[6]=1u;s.g[5]=op*4u;s.g[1]=(2191u<<16u)+s.g[5];s.g[1]=target;s.local_pc=target;
    if(++s.transfers>=2048u){s.ctx_pc=target;return false;}s.entry_id=0;return true;
}
int main(){
  std::mt19937 gen(1181);
  for(unsigned i=0;i<100000;++i){State a;for(auto&g:a.g)g=gen();a.r4=gen();a.r16=gen();a.entry_id=gen();a.ctx_pc=gen();a.transfers=gen()%2048;auto b=a;auto word=a.r4;auto target=gen();
    bool x=original(a,target),y=specialized(b,target,word);
    assert(x==y&&a.g==b.g&&a.r4==b.r4&&a.r16==b.r16&&a.local_pc==b.local_pc&&a.entry_id==b.entry_id&&a.ctx_pc==b.ctx_pc&&a.transfers==b.transfers);
  }
}
