#pragma once
#include "psp_atrac_cache_v577.hpp"
#include "psp_atrac_cache_stats_v578.hpp"
#include <memory>
extern "C" {
#include <libavutil/mem.h>
#include <libavutil/sha.h>
}
namespace ben10::atrac_detail::v578 {
// Optional owner-local cache. Only a prefix independently compared against
// exact live ARM PCM may be authorized, and every incoming packet is checked.
struct Permit {std::uint64_t key;unsigned frames,prefix;};
class Reader {
 std::FILE* f_{};
 unsigned header_{},frames_{},limit_{},next_{},file_next_{};
 std::array<std::uint8_t,8580> record_{};
 std::array<char,32768> buffer_{};
 AVSHA* history_{};
 bool load(unsigned i) noexcept{
  const std::uint64_t off=header_+std::uint64_t(i)*record_.size();
  if(!f_||i>=frames_||off>LONG_MAX)return false;
  if(file_next_!=i&&std::fseek(f_,static_cast<long>(off),SEEK_SET))return false;
  if(std::fread(record_.data(),1,record_.size(),f_)!=record_.size())return false;
  file_next_=i+1;return true;
 }
public:
 Reader()=default;Reader(const Reader&)=delete;Reader& operator=(const Reader&)=delete;
 ~Reader(){if(f_)std::fclose(f_);av_free(history_);}
 unsigned skipped()const noexcept{return next_;}
 bool open(const std::uint8_t*prefix,unsigned size,unsigned dataoff,unsigned total,unsigned block,unsigned ch,unsigned samples,const Permit* permits,unsigned count) noexcept{
  if(!prefix||f_||block!=376||ch!=2||samples!=2048||total<block||total%block||dataoff>8192-block||size<dataoff+block)return false;
  const auto n=dataoff+block;const auto k=v577::key(prefix,n);unsigned allowed=0;
  for(unsigned i=0;i<count;++i)if(permits[i].key==k&&permits[i].frames==total/block)allowed=permits[i].prefix;
  if(!allowed||allowed>total/block)return false;
  char path[96];std::snprintf(path,sizeof(path),"sdmc:/3ds/psp-iso/atrac-cache/%016llx.apc",(unsigned long long)k);
  f_=std::fopen(path,"rb");if(!f_)return false;
  std::setvbuf(f_,buffer_.data(),_IOFBF,buffer_.size());
  std::uint8_t h[64];const std::uint64_t length=64ull+n+std::uint64_t(total/block)*record_.size();
  if(std::fread(h,1,64,f_)!=64||std::memcmp(h,"ATPCM01",7)||h[7]||v577::rd32(h+8)!=1||v577::rd32(h+12)!=64+n||v577::rd32(h+16)!=dataoff||v577::rd32(h+20)!=total||v577::rd32(h+24)!=block||v577::rd32(h+28)!=ch||v577::rd32(h+32)!=samples||v577::rd32(h+36)!=total/block||v577::rd32(h+40)!=n||v577::rd32(h+44)!=record_.size()||v577::rd64(h+48)!=k||v577::rd64(h+56)!=length||length>LONG_MAX)return false;
  if(std::fread(record_.data(),1,n,f_)!=n||std::memcmp(record_.data(),prefix,n))return false;
  if(std::fseek(f_,0,SEEK_END)||std::ftell(f_)!=static_cast<long>(length)||std::fseek(f_,64+n,SEEK_SET))return false;
  history_=av_sha_alloc();if(!history_||av_sha_init(history_,256))return false;
  header_=64+n;frames_=total/block;limit_=allowed;return true;
 }
 // Miss never mutates output or history. For fallback, call recover() before
 // going through the original decoder; flush/seek may simply drop the reader.
 int hit(unsigned cursor,const std::uint8_t* packet,std::uint8_t* output,std::uint64_t& nz) noexcept{
  if(!history_||!packet||!output||cursor%376||cursor/376!=next_||next_>=limit_||!load(next_))return -1;
  const auto*r=record_.data();if(std::memcmp(r,packet,376))return -1;
  const auto n=v577::rd32(r+376),count=v577::rd32(r+380),crc=v577::rd32(r+384);
  if(n>2048||count>n*2||v577::crc(r+388,n*4)!=crc)return -1;
  // The stored packet and actual original packet are exact; hash the latter.
  av_sha_update(history_,packet,376);std::memcpy(output,r+388,n*4);nz+=count;
  ++next_;++stats.hits;stats.bytes+=n*4;return int(n);
 }
 template<class Decode> bool recover(Decode&& decode) noexcept{
  ++stats.fallbacks;if(!next_)return true;
  if(!history_)return false;
  auto* check=av_sha_alloc();if(!check){++stats.failures;return false;}
  std::uint8_t expected[32],actual[32];av_sha_final(history_,expected);
  bool ok=av_sha_init(check,256)==0;
  // Rebuild exact sequential decoder state from the same encoded packets; do
  // not advance guest cursor, counters, or output. A changed cache is refused.
  for(unsigned i=0;ok&&i<next_;++i){ok=load(i);if(ok){av_sha_update(check,record_.data(),376);ok=decode(record_.data());if(ok)++stats.replay_frames;}}
  if(ok){av_sha_final(check,actual);ok=std::memcmp(expected,actual,32)==0;}
  av_free(check);if(!ok)++stats.failures;return ok;
 }
};
}
