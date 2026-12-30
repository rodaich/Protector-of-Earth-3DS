#include "psp_material_span_v1117.hpp"
#include <array>
#include <cassert>
#include <cstring>
using namespace psp::v1117;
struct Mem{
 std::array<std::uint8_t,520> a{};bool refuse{};struct Span{const std::uint8_t*p{};explicit operator bool()const{return p!=nullptr;}template<unsigned W,unsigned D> U scalar_load()const{U x=0;std::memcpy(&x,p+D,W);return x;}};
 Span v403_span(U ptr,U len)const{if(refuse||ptr<0x8000000u||ptr-0x8000000u+len>a.size())return{};return{a.data()+ptr-0x8000000u};}
 U read(U ptr,U w)const{U x=0;if(ptr>=0x8000000u&&ptr-0x8000000u+w<=a.size())std::memcpy(&x,a.data()+ptr-0x8000000u,w);return x;}
};
int main(){
 Mem m;Cache<Mem>c;mode=1;
 for(U i=0;i<10000;++i){c.root(0x8000000u,0x8000000u+520);for(U j=0;j<10;++j){U p=0x8000000u+52*j;m.a[52*j+12]=i+j;auto orig=[&]{return m.read(p+12,4);};assert((c.load<4,12>(m,p,orig)==orig()));}c.finish();}
 assert(stats.hits==100000&&!stats.mismatch);
 mode=2;c.root(0x8000000u,0x8000000u+520);
 for(U i=0;i<10000;++i){U p=0x8000000u+52*(i%10);m.a[p-0x8000000u+12]=i;auto orig=[&]{return m.read(p+12,4);};assert((c.load<4,12>(m,p,orig)==orig()));}
 auto fallback=[](){return U(42);};assert((c.load<4,12>(m,0x9000000u,fallback)==42));
 c.root(0x8000000u,0x8000000u+520);m.refuse=true;assert((c.load<4,12>(m,0x8000000u,fallback)==42));m.refuse=false;
 mode=1;c.root(0x8000000u,0x8000000u+520);auto wrong=[](){return U(0xdeadbeef);};assert((c.load<4,12>(m,0x8000000u,wrong)==0xdeadbeef&&revoked&&stats.mismatch==1));
 printf("100000 full audited, 10000 dynamic live reads, exact fallback and revocation\n");
}
