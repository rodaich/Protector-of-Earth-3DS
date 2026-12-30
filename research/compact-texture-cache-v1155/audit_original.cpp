#include "psp_texture_block_codec_v1155.hpp"
#include <fstream>
#include <vector>
#include <cassert>
#include <iostream>
static uint32_t u32(const uint8_t*p){return uint32_t(p[0])|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;}
int main(int argc,char**argv){assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<uint8_t>d((std::istreambuf_iterator<char>(f)),{});unsigned n=u32(d.data()+8),accepted=0;size_t total=0,stored=0;for(unsigned i=0;i<n;++i){auto*p=d.data()+12+92*i;auto at=u32(p+72),len=u32(p+76);assert(std::uint64_t(at)+len<=d.size());auto*raw=d.data()+at;auto sz=psp::v1155::measure(raw,len);total+=len;if(len>=4096&&sz<=len-len/5){std::vector<uint8_t>b(sz);assert(psp::v1155::encode(raw,len,b.data(),sz)&&psp::v1155::equal(b.data(),sz,raw,len));++accepted;stored+=sz;}else stored+=len;}
std::cout<<n<<" original textures, "<<accepted<<" compressed, raw="<<total<<" stored="<<stored<<" saved="<<total-stored<<"\n";}
