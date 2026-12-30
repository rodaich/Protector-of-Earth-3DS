#include <array>
#include <cassert>
#include <cstdint>
#include <random>
struct State{std::array<std::uint32_t,32> g{};std::uint32_t r4{},r16{};};
unsigned original66(State&s,const std::array<std::uint8_t,4>&p){
 s.g[6]=static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(std::uint16_t(p[0])|(std::uint16_t(p[1])<<8))));
 s.r4=p[1];s.r4=static_cast<std::uint32_t>(static_cast<std::int32_t>(s.r4)>>4u);
 s.g[5]=s.r4+static_cast<std::uint32_t>(-1);s.g[5]=s.g[5]<15u?1u:0u;
 bool branch=s.g[5]==0u;s.g[6]&=4095u;return branch;
}
unsigned direct66(State&s,std::uint32_t w){
 s.g[6]=static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(w&65535u)));
 s.r4=(w>>8)&255u;s.r4=static_cast<std::uint32_t>(static_cast<std::int32_t>(s.r4)>>4u);
 s.g[5]=s.r4+static_cast<std::uint32_t>(-1);s.g[5]=s.g[5]<15u?1u:0u;
 bool branch=s.g[5]==0u;s.g[6]&=4095u;return branch;
}
void original130(State&s,const std::array<std::uint8_t,4>&p,std::uint32_t base){
 s.r4=p[2];s.g[22]=base;s.r4<<=10u;s.g[5]=p[1];s.g[23]=s.r4;s.r4=s.g[5]<<10u;
 s.g[5]=p[0];s.g[21]=s.r4;s.r4=s.g[5]<<10u;s.g[23]=s.g[22]+s.g[23];s.g[21]=s.g[22]+s.g[21];s.g[22]+=s.r4;
}
void direct130(State&s,std::uint32_t w,std::uint32_t base){
 auto aa=(w>>16)&255u,bb=(w>>8)&255u,cc=w&255u;
 s.r4=aa;s.g[22]=base;s.r4<<=10u;s.g[5]=bb;s.g[23]=s.r4;s.r4=s.g[5]<<10u;
 s.g[5]=cc;s.g[21]=s.r4;s.r4=s.g[5]<<10u;s.g[23]+=s.g[22];s.g[21]+=s.g[22];s.g[22]+=s.r4;
}
int main(){std::mt19937 gen(1182);for(unsigned i=0;i<100000;++i){
 State s;for(auto&g:s.g)g=gen();s.r4=gen();s.r16=gen();auto a=s,b=s,c=s,d=s;
 auto w=std::uint32_t(gen());std::array<std::uint8_t,4> p{};for(unsigned j=0;j<4;++j)p[j]=std::uint8_t(w>>(j*8));
 auto base=std::uint32_t(gen());assert(original66(a,p)==direct66(b,w));original130(c,p,base);direct130(d,w,base);
 assert(a.g==b.g&&a.r4==b.r4&&a.r16==b.r16);
 assert(c.g==d.g&&c.r4==d.r4&&c.r16==d.r16);
}}
