#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <climits>
namespace ben10::atrac_detail::v577 {
// Audit-only reader for PCM built locally from the owner's original resource.
// The live FFmpeg path remains authoritative; cache bytes never reach guest RAM.
struct Stats{
 std::uint64_t opened{},misses{},audited{},packet_mismatch{},pcm_mismatch{},count_mismatch{},read_failure{},crc_failure{},pcm_bytes{};
 std::uint64_t different_samples{};std::uint32_t max_sample_diff{};
 bool enabled=false;
};
inline Stats stats;
struct EntryStats{
 std::uint64_t key{},audited{},failures{};
 unsigned frames{},verified_prefix{};
};
inline std::array<EntryStats,128> entries;
inline EntryStats* entry(std::uint64_t key,unsigned frames)noexcept{
 for(auto& v:entries)if(v.key==key&&v.frames==frames)return &v;
 for(auto& v:entries)if(!v.frames){v.key=key;v.frames=frames;return &v;}
 return nullptr;
}
inline std::uint32_t rd32(const std::uint8_t*p)noexcept{return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);}
inline std::uint64_t rd64(const std::uint8_t*p)noexcept{return std::uint64_t(rd32(p))|(std::uint64_t(rd32(p+4))<<32);}
inline std::uint64_t key(const std::uint8_t*p,unsigned n)noexcept{
 std::uint64_t x=14695981039346656037ull;for(unsigned i=0;i<n;++i)x=(x^p[i])*1099511628211ull;return x;
}
inline std::uint32_t crc(const std::uint8_t*p,unsigned n)noexcept{
 static constexpr auto table=[](){std::array<std::uint32_t,256>t{};for(unsigned i=0;i<t.size();++i){auto x=std::uint32_t(i);for(unsigned j=0;j<8;++j)x=(x>>1)^((x&1)?0xedb88320u:0u);t[i]=x;}return t;}();
 std::uint32_t x=~0u;for(unsigned i=0;i<n;++i)x=(x>>8)^table[(x^p[i])&255u];return ~x;
}
class Reader{
 std::FILE*f_{};
 std::uint32_t header_{},frames_{},prefix_verified_{};EntryStats* entry_{};
 std::array<std::uint8_t,8580> record_{};
public:
 Reader()=default;Reader(const Reader&)=delete;~Reader(){if(f_)std::fclose(f_);}
 bool open(const std::uint8_t*prefix,unsigned size,unsigned dataoff,unsigned total,unsigned block,unsigned ch,unsigned samples)noexcept{
  if(!prefix||f_||block!=376||ch!=2||samples!=2048||total<block||total%block||
     dataoff>8192-block||size<dataoff+block)return false;
  const auto n=dataoff+block;const auto k=key(prefix,n);char name[96];
  std::snprintf(name,sizeof(name),"sdmc:/3ds/psp-iso/atrac-cache/%016llx.apc",(unsigned long long)k);
  auto*f=std::fopen(name,"rb");if(!f){++stats.misses;return false;}
  std::uint8_t h[64];bool ok=std::fread(h,1,64,f)==64;
  const std::uint64_t length=64ull+n+std::uint64_t(total/block)*record_.size();
  if(ok)ok=!std::memcmp(h,"ATPCM01",7)&&!h[7]&&rd32(h+8)==1&&rd32(h+12)==64+n&&
     rd32(h+16)==dataoff&&rd32(h+20)==total&&rd32(h+24)==block&&rd32(h+28)==ch&&rd32(h+32)==samples&&
     rd32(h+36)==total/block&&rd32(h+40)==n&&rd32(h+44)==record_.size()&&rd64(h+48)==k&&rd64(h+56)==length&&length<=LONG_MAX;
  if(ok)ok=std::fread(record_.data(),1,n,f)==n&&!std::memcmp(record_.data(),prefix,n);
  if(ok)ok=std::fseek(f,0,SEEK_END)==0&&std::ftell(f)==static_cast<long>(length);
  if(!ok){std::fclose(f);++stats.read_failure;return false;}
  f_=f;header_=64+n;frames_=total/block;entry_=entry(k,frames_);++stats.opened;return true;
 }
 void audit(unsigned cursor,const std::uint8_t*packet,const std::uint8_t*pcm,unsigned samples,std::uint64_t nonzero)noexcept{
  if(!f_||!packet||!pcm||cursor%376||cursor/376>=frames_||samples>2048){++stats.read_failure;if(entry_)++entry_->failures;return;}
  const unsigned index=cursor/376;const std::uint64_t off=header_+std::uint64_t(index)*record_.size();
  if(off>LONG_MAX||std::fseek(f_,static_cast<long>(off),SEEK_SET)||std::fread(record_.data(),1,record_.size(),f_)!=record_.size()){++stats.read_failure;if(entry_)++entry_->failures;return;}
  ++stats.audited;if(entry_)++entry_->audited;const auto* r=record_.data();
  if(std::memcmp(r,packet,376)){++stats.packet_mismatch;if(entry_)++entry_->failures;return;}
  const auto n=rd32(r+376),nz=rd32(r+380),check=rd32(r+384);const auto* decoded=r+388;
  if(n!=samples){++stats.count_mismatch;if(entry_)++entry_->failures;return;}
  const bool count_ok=nz==nonzero;if(!count_ok){++stats.count_mismatch;if(entry_)++entry_->failures;}
  const auto bytes=n*4u;
  if(crc(decoded,bytes)!=check){++stats.crc_failure;if(entry_)++entry_->failures;return;}
  stats.pcm_bytes+=bytes;if(std::memcmp(decoded,pcm,bytes)){
   ++stats.pcm_mismatch;if(entry_)++entry_->failures;
   for(unsigned i=0;i<bytes;i+=2){
    const auto a=std::int32_t(std::int16_t(std::uint16_t(decoded[i])|(std::uint16_t(decoded[i+1])<<8)));
    const auto b=std::int32_t(std::int16_t(std::uint16_t(pcm[i])|(std::uint16_t(pcm[i+1])<<8)));
    if(a!=b){++stats.different_samples;const auto delta=std::uint32_t(a>b?a-b:b-a);if(delta>stats.max_sample_diff)stats.max_sample_diff=delta;}
   }
  }else if(count_ok&&index==prefix_verified_){
   ++prefix_verified_;if(entry_&&prefix_verified_>entry_->verified_prefix)entry_->verified_prefix=prefix_verified_;
  }
 }
};
}
