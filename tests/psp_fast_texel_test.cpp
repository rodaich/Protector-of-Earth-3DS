#include "../runtime/ben10/psp_fast_texel.hpp"
#include <cassert>
#include <vector>
#include <array>
#include <iostream>
using View=ben10::FastTexelView;
struct Mem { std::vector<std::uint8_t> b=std::vector<std::uint8_t>(65536); const uint8_t* raw_pointer(uint32_t a,size_t n){return a<=b.size()&&n<=b.size()-a?b.data()+a:nullptr;} };
struct Tex {uint32_t address=0,stride=64,width=32,height=32,format=0,clut_format=0;bool swizzled=false;};
struct Reg {std::array<uint32_t,256> reg{},clut{};};
static View::Rgba ref(const Mem&m,const Tex&t,const Reg&g,uint32_t x,uint32_t y){
 const uint32_t bits[]={16,16,16,32,4,8};auto b=bits[t.format],rb=t.stride*b/8,xb=x*b/8;
 auto at=t.address+(t.swizzled?((y/8)*(rb/16)+xb/16)*128+(y%8)*16+xb%16:y*rb+xb);
 auto p=m.b.data()+at;
 if(t.format==3)return {p[0],p[1],p[2],p[3]};
 if(t.format<3)return View::unpack16(unsigned(p[0])|unsigned(p[1])<<8,t.format);
 auto raw=t.format==4?(p[0]>>((x&1)*4))&15:p[0];
 auto cf=g.reg[0xc5],i=(((raw>>((cf>>2)&31))&((cf>>8)&255))|(((cf>>16)&31)<<4))&511;
 auto w=g.clut[(i>>1)&255],e=(cf&3)==3?g.clut[i&255]:(i&1)?w>>16:w&65535;
 return t.clut_format==3?View::unpack32(e):View::unpack16(e,t.clut_format);
}
int main(){
 Mem m; Reg g;Tex t;View v;
 for(size_t i=0;i<m.b.size();++i)m.b[i]=uint8_t(i*17+i/13);
 for(size_t i=0;i<256;++i)g.clut[i]=uint32_t(i*0x1234567u);
 for(unsigned f=0;f<6;++f)for(bool s:{false,true})for(unsigned p=0;p<4;++p){
  t.format=f;t.swizzled=s;t.clut_format=p;g.reg[0xc5]=(31u<<16)|(127u<<8)|(1u<<2)|p;
  v.init(m,t,g);assert(v.base);
  for(unsigned y=0;y<32;++y)for(unsigned x=0;x<32;++x)assert(v.sample(x,y)==ref(m,t,g,x,y));
  m.b[0]^=0xff;assert(v.sample(0,0)==ref(m,t,g,0,0));
 }
 t.address=65530;v.init(m,t,g);assert(!v.base);
 t.address=0;t.format=8;v.init(m,t,g);assert(!v.base);
 t.format=4;t.stride=33;t.swizzled=true;v.init(m,t,g);assert(!v.base);
 std::cout<<"live texture view: all format, CLUT and swizzle comparisons passed\n";
}
