#include "psp_script_load_binder_v1196.hpp"
#include "psp_script_binding_v1195.hpp"
#include <cassert>
#include <vector>
struct Id {std::uint32_t descriptor,prefix_size,input_bytes,output_bytes;std::array<std::uint8_t,32>prefix,input_sha,output_sha;};
struct Desc {std::array<std::uint8_t,32>identity;psp::v1193::Archive archive;};
struct Memory {
 std::vector<std::uint8_t> d=std::vector<std::uint8_t>(1u<<20);
 struct Span{const std::uint8_t*p{};explicit operator bool()const{return p!=nullptr;}};
 Span v403_span(std::uint32_t addr,unsigned n)const{auto off=(addr&0x1fffffffu)-0x08000000u;if(off>d.size()||n>d.size()-off)return {};return {d.data()+off};}
 void put(std::uint32_t addr,const std::vector<std::uint8_t>&v,unsigned off,unsigned n){auto dst=(addr&0x1fffffffu)-0x08000000u;std::memcpy(d.data()+dst,v.data()+off,n);}
};
static psp::v1196::Key digest(const std::vector<std::uint8_t>&v){psp::v1196::Sha s;s.update(v);return s.finish();}
int main(){
 using namespace psp::v1196;
 std::vector<B> input(80),output(128);
 for(unsigned i=0;i<input.size();++i)input[i]=B(i+17);
 for(unsigned i=0;i<output.size();++i)output[i]=B(255-i);
 Id ids[1]{};ids[0].descriptor=0;ids[0].prefix_size=32;ids[0].input_bytes=input.size();ids[0].output_bytes=output.size();
 std::copy_n(input.begin(),32,ids[0].prefix.begin());ids[0].input_sha=digest(input);ids[0].output_sha=digest(output);
 const psp::v1193::Block blocks[]={{32,77}};
 Desc ds[1]{{ids[0].output_sha,{128,16,100,blocks,1}}};
 psp::v1193::Registry<256,8> reg;
 Binder<Id,Desc,1,1,decltype(reg)> b(ids,ds,reg);Memory mem;
 constexpr U src=0x08010000,dst=0x08020000,stack=0x08030000,result=0x08040000;
 // Two streaming chunks with the input staging buffer reused.
 mem.put(src,input,0,40);mem.put(dst,output,0,64);
 b.begin(stack,result,src,dst,40);assert(!b.finish(mem,stack,result,src+40,dst+64));assert(!reg.lookup(dst+32).valid);
 mem.put(src,input,40,40);mem.put(dst+64,output,64,64);
 b.begin(stack,result,src,dst+64,40);assert(b.finish(mem,stack,result,src+40,dst+128));assert(reg.lookup(dst+32).id==77);
 // Same destination reused by altered output: no bind and old one invalidated.
 mem.put(src,input,0,80);output[3]^=1;mem.put(dst,output,0,128);
 b.begin(stack,result,src,dst,80);assert(!b.finish(mem,stack,result,src+80,dst+128));assert(!reg.lookup(dst+32).valid);
 assert(b.stats.bound==1&&b.stats.hash_mismatch==1);
}
