#pragma once
// CitroGX Painter::pixels differential state emission, adapted for exact
// Citro3D effect packets. Only pure state groups may be omitted. In contrast
// to source-native CitroGX, a recompilation can have arbitrary writes in a
// GPU list, so every short intervening span is checked for conflicting writes.
#include "cgx_effect_packet.hpp"
#include <cstdint>
namespace cgx04 {
using namespace citrogx;
using State=cgx03::State;
constexpr unsigned max_gap_words=256;
// Pure state fields touched by the omitted commands. Do NOT omit GAS depth,
// fragment shadow, or early depth control/data (potential side effects).
inline bool watched(unsigned reg,unsigned mask){
 if(!mask)return false;
 switch(reg){case 0x06d:case 0x040:case 0x04d:case 0x04e:case 0x104:case 0x105:
 case 0x106:case 0x107:case 0x103:case 0x101:case 0x102:return true;
 case 0x100:return (mask&7u)!=0; default:return false;}
}
// Validate a complete contiguous command span. Reject malformed limits,
// unknown register range, watched writes, and large spans (bounded CPU work).
inline bool compatible_gap(const u32* p,unsigned words) {
 if(words==0)return true;if(!p||words>max_gap_words||(words&1u))return false;
 unsigned i=0;while(i<words){
  if(words-i<2)return false;const u32 head=p[i+1];const unsigned first=head&0xffffu, mask=(head>>16)&15u;
  const unsigned n=((head>>20)&0x7ffu)+1u;const unsigned span=n+1u+((n&1u)==0u);
  if(first>0x3ffu||span>words-i)return false;
  if(first==reg::Finalize)return false; // never assume state across list boundaries
  if(head&0x80000000u){
    if(n-1u>0x3ffu-first)return false;const unsigned last=first+n-1u;
    auto covers=[&](unsigned r){return first<=r&&r<=last;};
    if(covers(reg::Finalize))return false;
    if(mask&&(covers(0x040)||covers(0x04d)||covers(0x04e)||covers(0x06d)||
             (first<=0x107u&&last>=0x101u)||((mask&7u)&&covers(0x100))))return false;
  }
  else if(watched(first,mask))return false;
  i+=span;
 }
 return i==words;
}
// Emit all stateful/special commands in their original order. Each optional
// pure group is skipped iff the entire value written is unchanged.
inline bool delta(Words& w,const State& s,const State* old) {
 if(!w.room(cgx03::packet_words))return false;
 if(!old||s.depth_enable!=old->depth_enable)w.one(reg::DepthMapEnable,s.depth_enable);
 if(!old||((s.cull^old->cull)&3u))w.one(reg::FaceCulling,s.cull&3u);
 if(!old||s.z_scale!=old->z_scale||s.z_offset!=old->z_offset){const u32 z[2]{s.z_scale,s.z_offset};w.run(reg::DepthMapScale,z,2);}
 if(!old||s.alpha!=old->alpha||s.stencil_mode!=old->stencil_mode||s.stencil_op!=old->stencil_op||s.depth!=old->depth){const u32 t[4]{s.alpha,s.stencil_mode,s.stencil_op,s.depth};w.run(reg::AlphaTest,t,4);}
 const u32 gas=(0xAF02u>>(((s.depth>>4)&7u)*2u))&3u;w.one(reg::GasDepthFunction,gas<<24,8);
 if(!old||s.blend_color!=old->blend_color)w.one(reg::BlendColor,s.blend_color);
 if(!old||s.blend!=old->blend)w.one(reg::BlendFunction,s.blend);
 if(!old||s.logic!=old->logic)w.one(reg::LogicOperation,s.logic);
 if(!old||s.color_op!=old->color_op)w.one(reg::ColorOperation,s.color_op,7);
 w.one(reg::FragmentShadow,s.shadow);w.one(reg::EarlyDepthTest1,s.early_enabled,1);w.one(reg::EarlyDepthTest2,s.early_enabled);
 w.one(reg::EarlyDepthFunction,s.early_func,1);w.one(reg::EarlyDepthData,s.early_data,7);return true;
}
struct Shadow {
 const u32* base{};unsigned end{};State value{};bool valid{};
 void reset(){valid=false;base=nullptr;end=0;}
 const State* reuse(const u32* p,unsigned offset,unsigned size)const{
  return valid&&p&&p==base&&offset>=end&&offset<=size&&end<=size&&compatible_gap(p+end,offset-end)?&value:nullptr;
 }
 void commit(const u32* p,unsigned offset,const State& s){base=p;end=offset;value=s;valid=p!=nullptr;}
};
}
