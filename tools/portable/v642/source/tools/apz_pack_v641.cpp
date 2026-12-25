// Portable self-contained lossless APC1 -> APZ1 cache packer.
// Inputs are owner-local, previously certified original PCM caches.
#include "psp_apz_v639.hpp"
#include <array>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <fstream>
#include <vector>
#include <filesystem>
#include <limits>
using U8=std::uint8_t;using U32=std::uint32_t;using U64=std::uint64_t;
static U32 rd32(const U8*p){return p[0]|U32(p[1])<<8|U32(p[2])<<16|U32(p[3])<<24;}
static U64 rd64(const U8*p){return U64(rd32(p))|(U64(rd32(p+4))<<32);}
static void wr32(U8*p,U32 x){for(unsigned i=0;i<4;++i)p[i]=U8(x>>(8*i));}
static void wr64(U8*p,U64 x){wr32(p,U32(x));wr32(p+4,U32(x>>32));}
static U32 crc(const U8*p,unsigned n){
 static const auto table=[](){std::array<U32,256>t{};for(U32 i=0;i<256;++i){U32 a=i;for(int k=0;k<8;++k)a=(a&1)?(a>>1)^0xedb88320u:a>>1;t[i]=a;}return t;}();
 U32 x=0xffffffffu;for(unsigned i=0;i<n;++i)x=(x>>8)^table[(x^p[i])&255u];return x^0xffffffffu;
}
static bool read(std::istream&f,void*p,std::size_t n){return bool(f.read(static_cast<char*>(p),static_cast<std::streamsize>(n)));}
static bool write(std::ostream&f,const void*p,std::size_t n){return bool(f.write(static_cast<const char*>(p),static_cast<std::streamsize>(n)));}
static unsigned lz4(const U8*in,unsigned n,U8*out,unsigned capacity)noexcept{
 std::array<unsigned short,16384> table;table.fill(0xffffu);
 unsigned i=0,anchor=0,o=0;
 auto byte=[&](unsigned x){if(o>=capacity)return false;out[o++]=U8(x);return true;};
 auto length=[&](unsigned x){while(x>=255){if(!byte(255))return false;x-=255;}return byte(x);};
 auto literals=[&](unsigned p,unsigned count){if(count>capacity-o)return false;std::memcpy(out+o,in+p,count);o+=count;return true;};
 auto hash=[&](unsigned p){return (rd32(in+p)*2654435761u)>>18;};
 while(i+12<=n){
  const auto h=hash(i);unsigned prev=table[h];table[h]=static_cast<unsigned short>(i);
  if(prev==0xffffu||prev>=i||i-prev>65535||rd32(in+prev)!=rd32(in+i)){++i;continue;}
  unsigned match=4;while(i+match<n-5&&in[prev+match]==in[i+match])++match;
  const unsigned lit=i-anchor,code=match-4;
  if(!byte((lit<15?lit:15)*16+(code<15?code:15)))return 0;
  if(lit>=15&&!length(lit-15))return 0;
  if(!literals(anchor,lit))return 0;
  const unsigned off=i-prev;if(!byte(off&255)||!byte(off>>8))return 0;
  if(code>=15&&!length(code-15))return 0;
  i+=match;anchor=i;
  // A small number of recent positions improves subsequent matches while
  // keeping the encoder linear-time.
  if(i>=2&&i+2<n)table[hash(i-2)]=static_cast<unsigned short>(i-2);
 }
 const unsigned lit=n-anchor;if(!byte((lit<15?lit:15)*16))return 0;
 if(lit>=15&&!length(lit-15))return 0;
 if(!literals(anchor,lit))return 0;
 return o;
}
int main(int argc,char**argv){
 if(argc!=3){std::fprintf(stderr,"usage: apz_pack input.apc output.apz\n");return 2;}
 const std::filesystem::path inpath(argv[1]),outpath(argv[2]),tmp=outpath.string()+".tmp";
 std::ifstream in(inpath,std::ios::binary);if(!in)return 3;
 std::array<U8,64>h{};if(!read(in,h.data(),h.size())||std::memcmp(h.data(),"ATPCM01",7)||h[7]||rd32(h.data()+8)!=1)return 4;
 const unsigned n=rd32(h.data()+40),frames=rd32(h.data()+36);
 if(!frames||frames>65535||n>8192||rd32(h.data()+12)!=64+n||rd32(h.data()+24)!=376||
    rd32(h.data()+28)!=2||rd32(h.data()+32)!=2048||rd32(h.data()+44)!=8580||
    rd64(h.data()+56)!=64ull+n+U64(frames)*8580)return 4;
 std::vector<U8>prefix(n);if(!read(in,prefix.data(),n))return 4;
 const U64 start=64ull+n+4ull*(frames+1u);if(start>0xffffffffu)return 4;
 std::fstream out(tmp,std::ios::binary|std::ios::in|std::ios::out|std::ios::trunc);if(!out)return 5;
 std::vector<U32>index(frames+1);out.seekp(static_cast<std::streamoff>(start));if(!out)return 5;
 U64 raw=0,packed=0;
 for(unsigned i=0;i<frames;++i){
  std::array<U8,8580>r{};std::array<U8,8192>sh{},dec{},check{};std::array<U8,8256>enc{};
  if(!read(in,r.data(),r.size()))return 6;
  const unsigned samples=rd32(r.data()+376),nz=rd32(r.data()+380);
  if(samples>2048||nz>samples*2||crc(r.data()+388,samples*4)!=rd32(r.data()+384))return 6;
  for(unsigned j=0;j<4096;++j){sh[j]=r[388+j*2];sh[4096+j]=r[389+j*2];}
  const unsigned len=lz4(sh.data(),sh.size(),enc.data(),enc.size());
  const auto pos=out.tellp();if(pos<0||U64(pos)>0xffffffffu)return 7;index[i]=U32(pos);
  if(!write(out,r.data(),388))return 7;
  if(len&&len<8192){
   if(!ben10::atrac_detail::v639::decompress(enc.data(),len,dec.data(),dec.size()))return 8;
   ben10::atrac_detail::v639::unshuffle(dec.data(),check.data());
   if(std::memcmp(check.data(),r.data()+388,8192))return 8;
   const U8 tag=1;if(!write(out,&tag,1)||!write(out,enc.data(),len))return 7;++packed;
  }else{const U8 tag=0;if(!write(out,&tag,1)||!write(out,r.data()+388,8192))return 7;++raw;}
 }
 char extra;if(in.get(extra))return 6;
 const auto length=out.tellp();if(length<0||U64(length)>0xffffffffu)return 7;index[frames]=U32(length);
 std::memcpy(h.data(),"ATPCMZ1",8);wr32(h.data()+8,2);wr32(h.data()+12,U32(start));wr64(h.data()+56,U64(length));
 out.seekp(0);if(!write(out,h.data(),h.size())||!write(out,prefix.data(),n))return 7;
 for(U32 off:index){U8 b[4];wr32(b,off);if(!write(out,b,4))return 7;}
 out.close();if(!out)return 7;
 std::error_code err;std::filesystem::rename(tmp,outpath,err);
 if(err){std::fprintf(stderr,"rename failed: %s\n",err.message().c_str());return 9;}
 std::printf("APZ_EXACT_PASS frames=%u raw=%llu compressed=%llu bytes=%llu\n",frames,(unsigned long long)raw,(unsigned long long)packed,(unsigned long long)length);
 return 0;
}
