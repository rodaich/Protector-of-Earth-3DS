#pragma once
#include "psp_sha256_index.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
namespace psp::v1191 {
using U=std::uint32_t;using Q=std::uint64_t;using B=std::uint8_t;
inline U le32(const B*p){return U(p[0])|(U(p[1])<<8u)|(U(p[2])<<16u)|(U(p[3])<<24u);}
using Key=std::array<B,32>;
struct Archive{Key fi_sha{};U fi_bytes{},primary_start{},primary_bytes{},first{},count{};};
struct Record{U offset{},words{},header0{};Key raw_sha{};};
class Reader{
 static constexpr U header_size=56,archive_size=52,record_size=44;
 FILE*f_{};
 U na_{},nr_{},payload_{};
 bool read(Q off,B*p,std::size_t n){
  if(!f_||off+n>Q(header_size)+payload_||off>static_cast<Q>(std::numeric_limits<long>::max()))return false;
  return std::fseek(f_,static_cast<long>(off),SEEK_SET)==0&&std::fread(p,1,n,f_)==n;
 }
 bool auth(const Key&expected){
  std::array<U,8> h{0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u};
  if(std::fseek(f_,header_size,SEEK_SET)!=0)return false;
  std::array<B,1024> buf{};U left=payload_;
  while(left>=buf.size()){
   if(std::fread(buf.data(),1,buf.size(),f_)!=buf.size())return false;
   for(unsigned i=0;i<buf.size();i+=64)psp::v1014::transform(h,buf.data()+i);
   left-=buf.size();
  }
  if(left&&std::fread(buf.data(),1,left,f_)!=left)return false;
  U full=left/64u;for(U i=0;i<full;++i)psp::v1014::transform(h,buf.data()+i*64u);
  std::array<B,128> tail{};auto rem=left%64u;if(rem)std::memcpy(tail.data(),buf.data()+full*64u,rem);tail[rem]=0x80u;
  U n=rem<56u?64u:128u;Q bits=Q(payload_)*8u;for(unsigned i=0;i<8;++i)tail[n-1u-i]=static_cast<B>(bits>>(i*8u));
  psp::v1014::transform(h,tail.data());if(n==128u)psp::v1014::transform(h,tail.data()+64u);
  Key actual{};for(unsigned i=0;i<8;++i)for(unsigned j=0;j<4;++j)actual[i*4+j]=static_cast<B>(h[i]>>(24-8*j));
  return actual==expected;
 }
public:
 Reader()=default;Reader(const Reader&)=delete;Reader&operator=(const Reader&)=delete;
 ~Reader(){close();}
 void close(){if(f_)std::fclose(f_);f_=nullptr;na_=nr_=payload_=0;}
 U archives()const{return na_;} U records()const{return nr_;}
 bool open(const char*path){
  close();f_=std::fopen(path,"rb");if(!f_)return false;
  std::array<B,header_size> h{};
  if(std::fread(h.data(),1,h.size(),f_)!=h.size()||std::memcmp(h.data(),"PSPSWAD1",8)||le32(h.data()+8)!=1u){close();return false;}
  na_=le32(h.data()+12);nr_=le32(h.data()+16);payload_=le32(h.data()+20);
  if(!na_||na_>4096u||nr_>1000000u||Q(na_)*archive_size+Q(nr_)*record_size!=payload_){close();return false;}
  if(std::fseek(f_,0,SEEK_END)!=0||std::ftell(f_)!=long(Q(header_size)+payload_)){close();return false;}
  Key expected{};std::memcpy(expected.data(),h.data()+24,32);
  if(!auth(expected)){close();return false;}return true;
 }
 bool archive_at(U at,Archive&out){
  if(at>=na_)return false;std::array<B,archive_size> b{};if(!read(Q(header_size)+Q(at)*archive_size,b.data(),b.size()))return false;
  std::memcpy(out.fi_sha.data(),b.data(),32);out.fi_bytes=le32(b.data()+32);out.primary_start=le32(b.data()+36);
  out.primary_bytes=le32(b.data()+40);out.first=le32(b.data()+44);out.count=le32(b.data()+48);
  return out.fi_bytes&&!(out.primary_start&3u)&&!(out.primary_bytes&3u)&&Q(out.primary_start)+out.primary_bytes<=out.fi_bytes&&Q(out.first)+out.count<=nr_;
 }
 bool find_archive(const Key&key,Archive&out){
  U lo=0,hi=na_;while(lo<hi){auto mid=lo+(hi-lo)/2u;Archive a;if(!archive_at(mid,a))return false;
   int cmp=std::memcmp(key.data(),a.fi_sha.data(),32);if(cmp==0){out=a;return true;}if(cmp<0)hi=mid;else lo=mid+1u;
  }return false;
 }
 bool record_at(const Archive&a,U rel,Record&out){
  if(rel>=a.count||Q(a.first)+rel>=nr_)return false;
  std::array<B,record_size>b{};auto i=Q(a.first)+rel;
  if(!read(Q(header_size)+Q(na_)*archive_size+i*record_size,b.data(),b.size()))return false;
  out.offset=le32(b.data());out.words=le32(b.data()+4);out.header0=le32(b.data()+8);std::memcpy(out.raw_sha.data(),b.data()+12,32);
  return out.words>=4&&out.header0>=1&&out.header0<=512&&!(out.offset&3u)&&out.offset>=a.primary_start&&Q(out.offset)+Q(out.words)*4u<=Q(a.primary_start)+a.primary_bytes;
 }
 bool find_record(const Archive&a,U source_offset,Record&out){
  if(source_offset<a.primary_start||Q(source_offset)>=Q(a.primary_start)+a.primary_bytes)return false;
  U lo=0,hi=a.count;while(lo<hi){auto mid=lo+(hi-lo)/2u;Record r;if(!record_at(a,mid,r))return false;
   if(source_offset<r.offset)hi=mid;else if(Q(source_offset)>=Q(r.offset)+Q(r.words)*4u)lo=mid+1u;else{out=r;return true;}
  }return false;
 }
};
}
