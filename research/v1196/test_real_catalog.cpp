#include "psp_script_load_binder_v1196.hpp"
#include "v1195-generated-hash-map-private.hpp"
#include "v1196-load-identities-private.hpp"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
struct Memory {
 std::vector<std::uint8_t> d=std::vector<std::uint8_t>(32u<<20);
 struct Span{const std::uint8_t*p{};explicit operator bool()const{return p!=nullptr;}};
 Span v403_span(std::uint32_t a,unsigned n)const{auto off=(a&0x1fffffffu)-0x08000000u;if(off>d.size()||n>d.size()-off)return {};return {d.data()+off};}
 void put(std::uint32_t a,const std::vector<std::uint8_t>&v,unsigned off,unsigned n){auto dst=(a&0x1fffffffu)-0x08000000u;assert(dst+n<=d.size());std::memcpy(d.data()+dst,v.data()+off,n);}
};
static std::vector<std::uint8_t> read(const char*p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char**argv){
 assert(argc==3);auto input=read(argv[1]),fi=read(argv[2]);assert(input.size()>128&&fi.size()>128);
 psp::v1196::Sha si,so;si.update(input);so.update(fi);auto ih=si.finish(),oh=so.finish();
 const psp::v1196::LoadIdentity*id=nullptr;
 for(const auto&v:psp::v1196::identities)if(v.input_sha==ih&&v.output_sha==oh){id=&v;break;}
 assert(id&&id->input_bytes==input.size()&&id->output_bytes==fi.size());
 psp::v1193::Registry<8192,64> registry;Memory mem;
 using Registry=decltype(registry);
 psp::v1196::Binder<psp::v1196::LoadIdentity,psp::v1195::Descriptor,psp::v1196::identity_count,psp::v1195::descriptor_count,Registry> binder(psp::v1196::identities,psp::v1195::descriptors,registry);
 constexpr std::uint32_t src=0x08010000,dst=0x09000000,stack=0x08001000,result=0x08002000;
 auto in0=unsigned(input.size()/2),out0=unsigned(fi.size()/2);
 mem.put(src,input,0,in0);mem.put(dst,fi,0,out0);
 binder.begin(stack,result,src,dst,in0);assert(!binder.finish(mem,stack,result,src+in0,dst+out0));
 mem.put(src,input,in0,input.size()-in0);mem.put(dst+out0,fi,out0,fi.size()-out0);
 binder.begin(stack,result,src,dst+out0,input.size()-in0);
 assert(binder.finish(mem,stack,result,src+input.size()-in0,dst+fi.size()));
 const auto&archive=psp::v1195::descriptors[id->descriptor].archive;assert(archive.count);
 for(unsigned i=0;i<archive.count;++i){auto e=archive.blocks[i];auto l=registry.lookup(dst+e.offset);assert(l.valid&&l.id==e.id);}
}
