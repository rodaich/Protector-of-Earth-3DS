#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
#include "psp_native_tex_v32.hpp"
#include "psp_crc32_slice4_v597.hpp"
namespace ben10::v606 {
enum class Mode:unsigned { Off,Audit,Fast };
struct Stats {std::uint64_t hits{},misses{},source_mismatches{},bad_reads{},audited{},audit_failures{},bytes{};};
struct Entry{ben10::v32::Key key;std::uint32_t offset,raw,palette,native,crc;};
class Store {
 static constexpr unsigned Header=12,EntrySize=92,MaxFile=128u<<20;
 std::FILE* file_{};
 std::vector<Entry> entries_;
 std::array<unsigned char,4096> scratch_{};
 bool initialized_=false,revoked_=false;
 Mode mode_=Mode::Off;
 bool open(const char*path){
  auto*f=std::fopen(path,"rb");if(!f)return false;
  auto fail=[&](){std::fclose(f);entries_.clear();return false;};
  if(std::fseek(f,0,SEEK_END))return fail();
  const auto length=std::ftell(f);
  if(length<Header||length>MaxFile||std::fseek(f,0,SEEK_SET))return fail();
  unsigned char h[Header];
  if(std::fread(h,1,Header,f)!=Header||std::memcmp(h,"P3TXEX01",8))return fail();
  const auto count=ben10::v32::le32(h+8);
  if(!count||count>2048||Header+count*EntrySize>static_cast<unsigned long>(length))return fail();
  entries_.reserve(count);std::uint64_t end=Header+count*EntrySize;
  for(unsigned i=0;i<count;++i){
   unsigned char b[EntrySize];
   if(std::fread(b,1,EntrySize,f)!=EntrySize)return fail();
   Entry e{};for(unsigned j=0;j<9;++j)e.key[j]=ben10::v32::le64(b+j*8);
   e.offset=ben10::v32::le32(b+72);e.raw=ben10::v32::le32(b+76);e.palette=ben10::v32::le32(b+80);
   e.native=ben10::v32::le32(b+84);e.crc=ben10::v32::le32(b+88);
   if(!ben10::v32::valid(e.key)||e.key[1]<4||e.key[1]>5||e.key[2]!=3||
      !e.raw||e.raw>512u*512u||!e.palette||e.palette>1024||e.palette%4||e.native!=ben10::v32::native_bytes(e.key)||
      e.offset!=end||(!entries_.empty()&&!(entries_.back().key<e.key)))return fail();
   end+=std::uint64_t(e.raw)+e.palette+e.native;
   if(end>static_cast<unsigned long>(length))return fail();
   entries_.push_back(e);
  }
  if(end!=static_cast<unsigned long>(length))return fail();
  file_=f;return true;
 }
 bool compare(const void* data,unsigned n) {
  auto*p=static_cast<const unsigned char*>(data);
  while(n){
   auto take=std::min<unsigned>(scratch_.size(),n);
   if(std::fread(scratch_.data(),1,take,file_)!=take){++stats.bad_reads;return false;}
   if(std::memcmp(scratch_.data(),p,take))return false;
   p+=take;n-=take;
  }
  return true;
 }
 template<class Memory,class Regs,class Info>
 const Entry* match(Memory&memory,const Regs&regs,const Info&t,const ben10::v32::Key&k,unsigned native) {
  if(!file_||revoked_||t.format<4||t.format>5||t.clut_format!=3||!t.width||!t.height||t.stride<t.width||regs.clut_words>256)return nullptr;
  auto i=std::lower_bound(entries_.begin(),entries_.end(),k,[](const Entry&e,const auto&needle){return e.key<needle;});
  if(i==entries_.end()||i->key!=k||i->native!=native){++stats.misses;return nullptr;}
  const unsigned bpp=t.format==4?4u:8u,row=t.stride*bpp/8u;
  if(t.swizzled&&(row%16u||t.height%8u)){++stats.source_mismatches;return nullptr;}
  const unsigned xb=(t.width-1u)*bpp/8u,y=t.height-1u;
  const unsigned span=t.swizzled?((y/8u)*(row/16u)+xb/16u)*128u+(y%8u)*16u+xb%16u+1u:y*row+xb+1u;
  const auto* raw=static_cast<const Memory&>(memory).raw_pointer(t.address,span);
  if(!raw||span!=i->raw||regs.clut_words*4u!=i->palette){++stats.source_mismatches;return nullptr;}
  if(std::fseek(file_,i->offset,SEEK_SET)){++stats.bad_reads;return nullptr;}
  // Hash only selects a candidate. Actual source indices AND palette must match byte-for-byte.
  if(!compare(raw,span)||!compare(regs.clut.data(),i->palette)){++stats.source_mismatches;return nullptr;}
  return &*i;
 }
public:
 Stats stats;
 ~Store(){if(file_)std::fclose(file_);}
 Mode mode(){
  if(!initialized_){
   initialized_=true;
   if(auto*f=std::fopen("sdmc:/3ds/psp-iso/v606-exact-textures.flag","rb")){
    int c=std::fgetc(f);std::fclose(f);
    if((c=='A'||c=='P')&&open("sdmc:/3ds/psp-iso/native-textures-exact.bin"))mode_=c=='A'?Mode::Audit:Mode::Fast;
   }
  }
  return mode_;
 }
 template<class Memory,class Regs,class Info>
 bool read(Memory&memory,const Regs&regs,const Info&t,const ben10::v32::Key&k,void*dst,unsigned bytes){
  if(mode()!=Mode::Fast)return false;
  const auto*e=match(memory,regs,t,k,bytes);if(!e)return false;
  if(std::fread(dst,1,bytes,file_)!=bytes||ben10::atrac_detail::v597::crc32(static_cast<const std::uint8_t*>(dst),bytes)!=e->crc){++stats.bad_reads;return false;}
  ++stats.hits;stats.bytes+=bytes;return true;
 }
 template<class Memory,class Regs,class Info>
 void audit(Memory&memory,const Regs&regs,const Info&t,const ben10::v32::Key&k,const void*dst,unsigned bytes){
  if(mode()!=Mode::Audit)return;
  const auto*e=match(memory,regs,t,k,bytes);if(!e)return;
  ++stats.audited;if(!compare(dst,bytes)){++stats.audit_failures;revoked_=true;}
 }
 bool revoked()const{return revoked_;}
};
inline Store store;
}
