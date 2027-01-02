#pragma once
// Exact Citro3D 1.7.1 C3Di_EffectBind command packet, adapted to CitroGX
// upstream direct Words writer. Both upstream license notices in vendor/.
#include "vendor/words.hpp"
namespace cgx03 {
using namespace citrogx;
constexpr unsigned packet_words=34;
struct State {
 u32 depth_enable,cull,z_scale,z_offset,alpha,stencil_mode,stencil_op,depth,blend_color,blend,logic,color_op,shadow,early_enabled,early_func,early_data;
};
inline bool packet(Words& w,const State& s) {
 if(!w.room(packet_words))return false;
 w.one(reg::DepthMapEnable,s.depth_enable);w.one(reg::FaceCulling,s.cull&3u);
 const u32 z[2]{s.z_scale,s.z_offset};w.run(reg::DepthMapScale,z,2);
 const u32 tests[4]{s.alpha,s.stencil_mode,s.stencil_op,s.depth};w.run(reg::AlphaTest,tests,4);
 const u32 gas=(0xAF02u>>(((s.depth>>4)&7u)*2u))&3u;
 w.one(reg::GasDepthFunction,gas<<24,8);w.one(reg::BlendColor,s.blend_color);
 w.one(reg::BlendFunction,s.blend);w.one(reg::LogicOperation,s.logic);
 w.one(reg::ColorOperation,s.color_op,7);w.one(reg::FragmentShadow,s.shadow);
 w.one(reg::EarlyDepthTest1,s.early_enabled,1);w.one(reg::EarlyDepthTest2,s.early_enabled);
 w.one(reg::EarlyDepthFunction,s.early_func,1);w.one(reg::EarlyDepthData,s.early_data,7);
 return true;
}
}
