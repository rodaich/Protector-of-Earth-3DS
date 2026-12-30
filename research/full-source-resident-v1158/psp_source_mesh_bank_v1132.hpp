#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string_view>
#include <tuple>
#include <vector>
namespace psp::v1132 {
inline constexpr std::size_t Limit=2u*1024*1024,Header=80u,RecordSize=64u,AttrSize=20u;
inline std::uint32_t u32(const std::uint8_t*p)noexcept{return std::uint32_t(p[0])|std::uint32_t(p[1])<<8|std::uint32_t(p[2])<<16|std::uint32_t(p[3])<<24;}
inline std::uint64_t u64(const std::uint8_t*p)noexcept{return std::uint64_t(u32(p))|(std::uint64_t(u32(p+4))<<32);}
inline std::uint16_t u16(const std::uint8_t*p)noexcept{return std::uint16_t(p[0]|(unsigned(p[1])<<8));}
inline std::uint64_t fnv(std::uint64_t h,const std::uint8_t*p,std::size_t n)noexcept{for(std::size_t i=0;i<n;++i){h^=p[i];h*=1099511628211ull;}return h;}
struct Key{std::uint32_t vt{},stride{},n{},count{},prim{},lo{},isize{},weights{};auto tuple()const noexcept{return std::tie(vt,stride,n,count,prim,lo,isize,weights);}bool operator<(const Key&b)const noexcept{return tuple()<b.tuple();}bool operator==(const Key&b)const noexcept{return tuple()==b.tuple();}};
struct Record{Key key;std::uint32_t raw_n{},idx_n{},tri_n{},attrs_n{};std::size_t attrs_at{},raw_at{},idx_at{},tri_at{};std::uint32_t resident_offset{~0u};std::uint64_t expected_uses{};};
struct Stats{std::uint64_t queries{},hits{},misses{},audits{},mismatch{},prepared_draws{},prepared_triangles{},atlas_direct_hits{},resident_draws{},resident_bytes_avoided{},heavy_resident_draws{},heavy_resident_bytes{};std::size_t entries{},bytes{},resident_records{},resident_bytes{};};
class Bank{
 std::vector<std::uint8_t> data_;std::vector<Record> records_;Stats stats_{};bool revoked_{};
 const std::uint8_t* at(std::size_t i)const noexcept{return data_.data()+i;}
 static bool verify_list(const std::uint8_t*idx,const std::uint8_t*tri,const Record&r)noexcept{
  const auto&k=r.key;std::uint32_t low=~0u,high=0,at=0;bool ok=true;
  auto v=[&](unsigned i){return !k.isize?i:k.isize==1?unsigned(idx[i]):unsigned(u16(idx+2u*i));};
  for(unsigned i=0;i<k.count;++i){const std::uint32_t x=v(i);low=std::min(low,x);high=std::max(high,x);}if(low!=k.lo||std::uint64_t(high)-low+1!=k.n)return false;
  auto emit=[&](unsigned a,unsigned b,unsigned c){for(auto x:{a,b,c}){if(at>=r.tri_n||x<k.lo||x-k.lo>=k.n||u16(tri+2u*at)!=x-k.lo){ok=false;return;}++at;}};
  if(k.prim==3){for(unsigned i=0;i+2<k.count;i+=3)emit(v(i),v(i+1),v(i+2));}
  else if(k.prim==4){for(unsigned i=0;i+2<k.count;++i)if(i&1u)emit(v(i+1),v(i),v(i+2));else emit(v(i),v(i+1),v(i+2));}
  else if(k.prim==5){for(unsigned i=1;i+1<k.count;++i)emit(v(0),v(i),v(i+1));}else return false;
  return ok&&at==r.tri_n;
 }
 public:
 unsigned mode{}; // 1 A audit,2 P indexed,3 R resident audit,4 O loaded baseline,5 S fast resident
 bool audit_mode()const noexcept{return mode==1u||mode==3u||mode==7u;}
 const Stats&stats()const noexcept{return stats_;}bool revoked()const noexcept{return revoked_;}
 bool load(const char*path,std::string_view boot,std::size_t budget=Limit){
  if(boot.size()!=64u||budget<Header||budget>Limit)return false;FILE*f=std::fopen(path,"rb");if(!f)return false;
  if(std::fseek(f,0,SEEK_END)!=0){std::fclose(f);return false;}const long sz=std::ftell(f);if(sz<static_cast<long>(Header)||static_cast<std::size_t>(sz)>budget||std::fseek(f,0,SEEK_SET)!=0){std::fclose(f);return false;}
  std::vector<std::uint8_t>d;try{d.resize(sz);}catch(...){std::fclose(f);return false;}const bool read=std::fread(d.data(),1,d.size(),f)==d.size();std::fclose(f);if(!read||std::memcmp(d.data(),"P3MESH32",8)||std::memcmp(d.data()+8,boot.data(),64)||u32(d.data()+76)!=d.size())return false;
  const auto count=u32(d.data()+72);if(!count||count>768||d.size()+std::uint64_t(count)*sizeof(Record)>budget)return false;std::vector<Record>rs;try{rs.reserve(count);}catch(...){return false;}
  std::size_t pos=Header;for(unsigned j=0;j<count;++j){if(d.size()-pos<RecordSize)return false;const auto*p=d.data()+pos;Record r;r.key={u32(p),u32(p+4),u32(p+8),u32(p+12),u32(p+16),u32(p+20),u32(p+24),u32(p+28)};r.raw_n=u32(p+32);r.idx_n=u32(p+36);r.tri_n=u32(p+40);r.attrs_n=u32(p+44);r.expected_uses=u64(p+56);const auto&k=r.key;
   if(k.stride==0||k.stride>255||k.n<3||k.n>65535||k.count<3||k.count>65535||k.isize>2||!r.attrs_n||r.attrs_n>6||!r.tri_n||r.tri_n%3||std::uint64_t(k.n)*k.stride!=r.raw_n||std::uint64_t(k.count)*k.isize!=r.idx_n)return false;
   std::uint64_t need=RecordSize+std::uint64_t(r.attrs_n)*AttrSize+r.raw_n+r.idx_n+std::uint64_t(r.tri_n)*2;if(need>d.size()-pos)return false;r.attrs_at=pos+RecordSize;r.raw_at=r.attrs_at+r.attrs_n*AttrSize;r.idx_at=r.raw_at+r.raw_n;r.tri_at=r.idx_at+r.idx_n;
   if(fnv(fnv(1469598103934665603ull,d.data()+r.raw_at,r.raw_n),d.data()+r.idx_at,r.idx_n)!=u64(p+48)||!verify_list(d.data()+r.idx_at,d.data()+r.tri_at,r))return false;
   rs.push_back(r);pos+=static_cast<std::size_t>(need);
  }
  if(pos!=d.size())return false;std::sort(rs.begin(),rs.end(),[](const Record&a,const Record&b){return a.key<b.key;});data_=std::move(d);records_=std::move(rs);stats_.entries=records_.size();stats_.bytes=data_.size()+records_.capacity()*sizeof(Record);revoked_=false;return true;
 }
 template<class Reserve,class Copy>bool prepare_resident(unsigned base,unsigned limit,unsigned cap,Reserve&&reserve,Copy&&copy,bool all=false)noexcept{
  if(records_.empty()||base>=limit||cap<1u)return false;
  std::uint64_t top=base;unsigned placed=0,eligible=0;
  std::array<unsigned,768> order{};
  for(unsigned i=0;i<records_.size();++i){auto&r=records_[i];r.resident_offset=~0u;if(!r.key.isize&&(all||r.key.n>1024u||r.raw_n>32768u))order[eligible++]=i;}
  auto priority=[&](unsigned i){const auto&r=records_[i];return std::uint64_t(r.raw_n)*std::min<std::uint64_t>(r.expected_uses,1000000000ull);};
  std::sort(order.begin(),order.begin()+eligible,[&](unsigned x,unsigned y){return priority(x)>priority(y);});
  for(unsigned i=0;i<eligible;++i){auto&r=records_[order[i]];const auto&k=r.key;
   if(k.isize||k.stride<12u||k.stride>68u||(k.stride&3u)||(!all&&!(k.n>1024u||r.raw_n>32768u)))continue;
   const auto at=(top+k.stride-1u)/k.stride*k.stride;const auto end=at+r.raw_n;
   if(end>std::uint64_t(base)+cap||end>limit||end>std::uint64_t(k.stride)*65536u)continue;
   r.resident_offset=static_cast<unsigned>(at);top=end;++placed;
  }
  if(!placed||!reserve(static_cast<unsigned>(top))){for(auto&r:records_)r.resident_offset=~0u;return false;}
  for(const auto&r:records_)if(r.resident_offset!=~0u)copy(r.resident_offset,at(r.raw_at),r.raw_n);
  stats_.resident_records=placed;stats_.resident_bytes=top-base;return true;
 }
 unsigned resident(const Record&r,bool heavy)noexcept{
  if((mode!=3u&&mode!=5u&&mode!=6u&&mode!=7u)||revoked_||r.resident_offset==~0u)return ~0u;
  ++stats_.resident_draws;stats_.resident_bytes_avoided+=r.raw_n;if(heavy){++stats_.heavy_resident_draws;stats_.heavy_resident_bytes+=r.raw_n;}return r.resident_offset;
 }
 const Record* note_exact_atlas(const Record*r)noexcept{if(!mode||mode==4u||revoked_||!r)return nullptr;++stats_.queries;++stats_.hits;++stats_.atlas_direct_hits;return r;}
 unsigned source_index(const Record&r)const noexcept{return static_cast<unsigned>(&r-records_.data());}
 unsigned source_count()const noexcept{return static_cast<unsigned>(records_.size());}
 const Record*source_record(unsigned i)const noexcept{return i<records_.size()?&records_[i]:nullptr;}
 const std::uint8_t*source_raw(const Record&r)const noexcept{return at(r.raw_at);}
 const Record*lookup(const Key&k,const std::uint8_t*raw,std::size_t rn,const std::uint8_t*idx,std::size_t in)noexcept{
  if(!mode||mode==4u||revoked_||records_.empty()||!raw||(!idx&&in))return nullptr;++stats_.queries;
  auto it=std::lower_bound(records_.begin(),records_.end(),k,[](const Record&r,const Key&x){return r.key<x;});for(;it!=records_.end()&&it->key==k;++it)if(rn==it->raw_n&&in==it->idx_n&&!std::memcmp(raw,at(it->raw_at),rn)&&(!in||!std::memcmp(idx,at(it->idx_at),in))){++stats_.hits;return &*it;}++stats_.misses;return nullptr;
 }
 template<class Plan>bool plan_equal(const Record&r,const Plan&p)noexcept{if(!p.valid||p.count!=r.attrs_n||p.stride!=r.key.stride)return false;for(unsigned i=0;i<p.count;++i){auto*q=at(r.attrs_at+i*AttrSize);const auto&a=p.attrs[i];if(u32(q)!=a.shader_reg||u32(q+4)!=a.offset||u32(q+8)!=a.count||u32(q+12)!=static_cast<unsigned>(a.fmt)||u32(q+16)!=std::bit_cast<std::uint32_t>(a.scale))return false;}return true;}
 std::uint16_t triangle(const Record&r,unsigned i)const noexcept{return u16(at(r.tri_at+2u*i));}
 void audit(bool ok)noexcept{++stats_.audits;if(!ok){++stats_.mismatch;revoked_=true;}}
 template<class Emit>bool emit(const Record&r,unsigned first,Emit&&tri){if(mode!=2||revoked_||r.key.isize==0||std::uint64_t(first)+r.key.n>65536u)return false;for(unsigned j=0;j<r.tri_n;j+=3)tri(static_cast<std::uint16_t>(first+triangle(r,j)),static_cast<std::uint16_t>(first+triangle(r,j+1)),static_cast<std::uint16_t>(first+triangle(r,j+2)));++stats_.prepared_draws;stats_.prepared_triangles+=r.tri_n/3u;return true;}
 void report(FILE*f)const noexcept{if(f)std::fprintf(f,"V1132 mode=%u entries=%zu bytes=%zu queries=%llu hits=%llu misses=%llu audits=%llu mismatch=%llu revoked=%u prepared_draws=%llu prepared_triangles=%llu resident_records=%zu resident_bytes=%zu atlas_direct_hits=%llu resident_draws=%llu resident_bytes_avoided=%llu heavy_resident_draws=%llu heavy_resident_bytes=%llu\n",mode,stats_.entries,stats_.bytes,(unsigned long long)stats_.queries,(unsigned long long)stats_.hits,(unsigned long long)stats_.misses,(unsigned long long)stats_.audits,(unsigned long long)stats_.mismatch,revoked_?1u:0u,(unsigned long long)stats_.prepared_draws,(unsigned long long)stats_.prepared_triangles,stats_.resident_records,stats_.resident_bytes,(unsigned long long)stats_.atlas_direct_hits,(unsigned long long)stats_.resident_draws,(unsigned long long)stats_.resident_bytes_avoided,(unsigned long long)stats_.heavy_resident_draws,(unsigned long long)stats_.heavy_resident_bytes);}
};
inline Bank bank;
}
