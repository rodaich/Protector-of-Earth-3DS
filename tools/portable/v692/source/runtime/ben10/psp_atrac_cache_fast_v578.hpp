#pragma once
#include "psp_atrac_cache_v577.hpp"
#include "psp_atrac_cache_stats_v578.hpp"
#include <memory>
#include <new>
#include <bit>
#include <utility>
#include "psp_apz_v639.hpp"
#include "psp_cache_prefetch_v690.hpp"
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
 bool compressed_{};
 std::unique_ptr<std::uint32_t[]> offsets_;
 std::unique_ptr<std::uint8_t[]> scratch_;
 std::unique_ptr<v690::Pending> ahead690_;
 void prefetch690()noexcept{
  if(!v690::enabled||!f_||next_>=limit_)return;
  if(!ahead690_)ahead690_.reset(new(std::nothrow)v690::Pending);
  if(!ahead690_)return;
  const auto off=compressed_?std::uint64_t(offsets_[next_]):std::uint64_t(header_)+std::uint64_t(next_)*record_.size();
  const auto len=compressed_?offsets_[next_+1]-offsets_[next_]:unsigned(record_.size());
  ahead690_->submit(f_,next_,off,len,file_next_!=next_);
 }
 int take690(unsigned i,unsigned len,int*tag=nullptr) noexcept{
  if(!ahead690_)return 0;
  const int got=ahead690_->take(i,len,record_.data(),tag);
  if(got<0){file_next_=~0u;++v690::stats.fallback;}
  return got;
 }
 bool open_apz(const std::uint8_t*prefix,unsigned n,unsigned dataoff,unsigned total,unsigned block,unsigned ch,unsigned samples,std::uint64_t k,unsigned allowed)noexcept{
  const unsigned count=total/block;
  if(count>65535u)return false;
  char path[96];std::snprintf(path,sizeof(path),"sdmc:/3ds/psp-iso/atrac-cache/%016llx.apz",(unsigned long long)k);
  std::FILE*f=std::fopen(path,"rb");if(!f)return false;
  auto reject=[&]()noexcept{std::fclose(f);++v639::rejected;return false;};
  std::setvbuf(f,buffer_.data(),_IOFBF,buffer_.size());
  std::uint8_t h[64];
  const std::uint64_t start=64ull+n+4ull*(count+1u);
  if(std::fread(h,1,64,f)!=64||std::memcmp(h,"ATPCMZ1",7)||h[7]||v577::rd32(h+8)!=2||
     v577::rd32(h+12)!=start||v577::rd32(h+16)!=dataoff||v577::rd32(h+20)!=total||
     v577::rd32(h+24)!=block||v577::rd32(h+28)!=ch||v577::rd32(h+32)!=samples||
     v577::rd32(h+36)!=count||v577::rd32(h+40)!=n||v577::rd32(h+44)!=record_.size()||v577::rd64(h+48)!=k)return reject();
  const auto length=v577::rd64(h+56);
  if(length>LONG_MAX||length>0xffffffffull||length<start)return reject();
  if(std::fread(record_.data(),1,n,f)!=n||std::memcmp(record_.data(),prefix,n))return reject();
  auto idx=std::unique_ptr<std::uint32_t[]>(new(std::nothrow) std::uint32_t[count+1u]);
  auto scratch=std::unique_ptr<std::uint8_t[]>(new(std::nothrow) std::uint8_t[8192]);
  if(!idx||!scratch||std::fread(idx.get(),4,count+1u,f)!=count+1u)return reject();
  for(unsigned i=0;i<=count;++i)idx[i]=v577::rd32(reinterpret_cast<const std::uint8_t*>(idx.get()+i));
  if(idx[0]!=start||idx[count]!=length)return reject();
  for(unsigned i=0;i<count;++i)if(idx[i+1]<=idx[i]||idx[i+1]-idx[i]<390u||idx[i+1]-idx[i]>8581u)return reject();
  if(std::fseek(f,0,SEEK_END)||std::ftell(f)!=static_cast<long>(length)||std::fseek(f,static_cast<long>(start),SEEK_SET))return reject();
  auto* history=av_sha_alloc();if(!history||av_sha_init(history,256)){av_free(history);return reject();}
  f_=f;history_=history;header_=static_cast<unsigned>(start);frames_=count;limit_=allowed;
  offsets_=std::move(idx);scratch_=std::move(scratch);compressed_=true;++v639::opened;prefetch690();return true;
 }
 bool load_apz(unsigned i)noexcept{
  if(!f_||!offsets_||!scratch_||i>=frames_)return false;
  const auto off=offsets_[i],len=offsets_[i+1]-off;
  int tag=-1;const auto payload=len-389u;
  if(payload>8192u)return false;
  if(take690(i,len,&tag)!=1){
   if(file_next_!=i&&std::fseek(f_,static_cast<long>(off),SEEK_SET))return false;
   if(std::fread(record_.data(),1,388,f_)!=388)return false;
   tag=std::fgetc(f_);
   if(std::fread(record_.data()+388,1,payload,f_)!=payload)return false;
  }
  if(tag==0){if(payload!=8192u)return false;++v639::raw_records;}
  else if(tag==1){
   if(!v639::decompress(record_.data()+388,payload,scratch_.get(),8192)){++v639::decode_failures;return false;}
   v639::unshuffle(scratch_.get(),record_.data()+388);++v639::compressed_records;
  }else return false;
  file_next_=i+1;v639::stored_bytes+=len;return true;
 }
 bool load(unsigned i) noexcept{
  if(compressed_)return load_apz(i);
  const std::uint64_t off=header_+std::uint64_t(i)*record_.size();
  if(!f_||i>=frames_||off>LONG_MAX)return false;
  if(take690(i,unsigned(record_.size()))!=1){
   if(file_next_!=i&&std::fseek(f_,static_cast<long>(off),SEEK_SET))return false;
   if(std::fread(record_.data(),1,record_.size(),f_)!=record_.size())return false;
  }
  file_next_=i+1;return true;
 }
public:
 Reader()=default;Reader(const Reader&)=delete;Reader& operator=(const Reader&)=delete;
 ~Reader(){if(ahead690_)ahead690_->discard();if(f_)std::fclose(f_);av_free(history_);}
 unsigned skipped()const noexcept{return next_;}
 bool open(const std::uint8_t*prefix,unsigned size,unsigned dataoff,unsigned total,unsigned block,unsigned ch,unsigned samples,const Permit* permits,unsigned count) noexcept{
  if(!prefix||f_||block!=376||ch!=2||samples!=2048||total<block||total%block||dataoff>8192-block||size<dataoff+block)return false;
  const auto n=dataoff+block;const auto k=v577::key(prefix,n);unsigned allowed=0;
  for(unsigned i=0;i<count;++i)if(permits[i].key==k&&permits[i].frames==total/block)allowed=permits[i].prefix;
  if(!allowed||allowed>total/block)return false;
  if(v639::enabled&&std::endian::native==std::endian::little&&open_apz(prefix,n,dataoff,total,block,ch,samples,k,allowed))return true;
  char path[96];std::snprintf(path,sizeof(path),"sdmc:/3ds/psp-iso/atrac-cache/%016llx.apc",(unsigned long long)k);
  f_=std::fopen(path,"rb");if(!f_)return false;
  std::setvbuf(f_,buffer_.data(),_IOFBF,buffer_.size());
  std::uint8_t h[64];const std::uint64_t length=64ull+n+std::uint64_t(total/block)*record_.size();
  if(std::fread(h,1,64,f_)!=64||std::memcmp(h,"ATPCM01",7)||h[7]||v577::rd32(h+8)!=1||v577::rd32(h+12)!=64+n||v577::rd32(h+16)!=dataoff||v577::rd32(h+20)!=total||v577::rd32(h+24)!=block||v577::rd32(h+28)!=ch||v577::rd32(h+32)!=samples||v577::rd32(h+36)!=total/block||v577::rd32(h+40)!=n||v577::rd32(h+44)!=record_.size()||v577::rd64(h+48)!=k||v577::rd64(h+56)!=length||length>LONG_MAX)return false;
  if(std::fread(record_.data(),1,n,f_)!=n||std::memcmp(record_.data(),prefix,n))return false;
  if(std::fseek(f_,0,SEEK_END)||std::ftell(f_)!=static_cast<long>(length)||std::fseek(f_,64+n,SEEK_SET))return false;
  history_=av_sha_alloc();if(!history_||av_sha_init(history_,256))return false;
  header_=64+n;frames_=total/block;limit_=allowed;prefetch690();return true;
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
  ++next_;++stats.hits;stats.bytes+=n*4;prefetch690();return int(n);
 }
 template<class Decode> bool recover(Decode&& decode) noexcept{
  ++stats.fallbacks;if(ahead690_&&ahead690_->queued()){ahead690_->discard();file_next_=~0u;}if(!next_)return true;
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
