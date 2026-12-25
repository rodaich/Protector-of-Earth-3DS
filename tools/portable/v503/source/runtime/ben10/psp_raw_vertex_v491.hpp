#pragma once
#include "psp_packed_vertices_v44.hpp"
#include <array>
#include <cstdint>
#include <cstring>
// Conservative raw PSP -> PICA attribute mapping. Actual integer loader,
// shader scaling, fixed attributes, and original frame parity are required
// before use. The CPU prototype only proves input representation.
namespace psp::v491 {
enum class Format:unsigned{S8,U8,S16,F32,U16};
struct Attribute{unsigned shader_reg,offset,count;Format fmt;float scale;};
struct Plan{std::array<Attribute,6> attrs{};unsigned count{},stride{};bool valid{};};
inline unsigned width(Format f){return (f==Format::S16||f==Format::U16)?2u:f==Format::F32?4u:1u;}
inline unsigned align(unsigned n,unsigned a){return (n+a-1u)&~(a-1u);}
template<class L>
Plan plan(const L& l)noexcept{
 Plan p;
 if(l.through||l.morphs!=1||!l.pos_format||l.pos_format>3||l.normal_format>3||
    (l.uv_format>3)||
    (l.color_format>=4&&l.color_format!=7)||
    (l.weights!=0&&l.weights!=4&&l.weights!=8)||
    (l.weights&&(l.weight_format<1||l.weight_format>3))||
    !l.size||l.size>255)return p;
 unsigned at=0;bool ok=true;
 auto add=[&](unsigned reg,unsigned offset,unsigned n,Format fmt,float scale){
   unsigned w=width(fmt);at=align(at,w);
   if(at!=offset||p.count>=p.attrs.size()||offset>l.size||n*w>l.size-offset){ok=false;return;}
   p.attrs[p.count++]={reg,offset,n,fmt,scale};at+=n*w;
 };
 if(l.weights){
  auto f=l.weight_format==1?Format::U8:l.weight_format==2?Format::U16:Format::F32;auto scale=l.weight_format==1?1.f/128.f:l.weight_format==2?1.f/32768.f:1.f;
  add(4,l.weight_offset,4,f,scale);
  if(l.weights==8)add(5,l.weight_offset+4*width(f),4,f,scale);
 }
 if(l.uv_format)add(2,l.uv_offset,2,l.uv_format==1?Format::U8:l.uv_format==2?Format::U16:Format::F32,l.uv_format==1?1.f/128.f:l.uv_format==2?1.f/32768.f:1.f);
 if(l.color_format==7)add(3,l.color_offset,4,Format::U8,1.f);
 auto sign=[&](unsigned reg,unsigned offset,unsigned fmt){
    if(fmt)add(reg,offset,3,fmt==1?Format::S8:fmt==2?Format::S16:Format::F32,fmt==1?1.f/128.f:fmt==2?1.f/32768.f:1.f);
 };
 sign(1,l.normal_offset,l.normal_format);sign(0,l.pos_offset,l.pos_format);
 p.stride=l.size;p.valid=ok&&at<=l.size;return p;
}
template<class L>
bool decode_oracle(const L& l,const Plan& p,const std::uint8_t* raw,std::uint8_t* out,const float* def,const std::uint8_t* rgba,const float* wd)noexcept{
 if(!p.valid||!raw||!out)return false;
 std::memcpy(out,def,32);std::memcpy(out+32,rgba,4);if(l.weights)std::memcpy(out+36,wd,32);
 const unsigned offsets[]={0,12,24,32,36,52};
 for(unsigned i=0;i<p.count;++i){
  const auto a=p.attrs[i];auto* dst=out+offsets[a.shader_reg];const auto* src=raw+a.offset;
  if(a.shader_reg==3){std::memcpy(dst,src,4);continue;}
  if(a.fmt==Format::F32){std::memcpy(dst,src,4*a.count);continue;}
  for(unsigned j=0;j<a.count;++j){
   float v;
   if(a.fmt==Format::S8)v=float(static_cast<std::int8_t>(src[j]));
   else if(a.fmt==Format::U8)v=float(src[j]);
   else{std::uint16_t x=src[j*2]|(unsigned(src[j*2+1])<<8);v=a.fmt==Format::U16?float(x):float(static_cast<std::int16_t>(x));}
   v*=a.scale;std::memcpy(dst+j*4,&v,4u);
  }
 }
 return true;
}
}
