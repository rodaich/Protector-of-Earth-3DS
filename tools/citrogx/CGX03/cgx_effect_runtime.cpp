#include <3ds.h>
#include <citro3d.h>
#include <cstddef>
#include <cstring>
extern "C" {
#include "vendor/citro3d_internal.h"
}
#include "cgx_effect_packet.hpp"
#include "cgx_effect_runtime.hpp"
// Verified upstream header and archive pinned by CMake, same as CGX02.
static_assert(offsetof(C3D_Context,flags)==0x20);
static_assert(offsetof(C3D_Effect,stencilMode)==offsetof(C3D_Effect,alphaTest)+4);
static_assert(offsetof(C3D_Effect,stencilOp)==offsetof(C3D_Effect,alphaTest)+8);
static_assert(offsetof(C3D_Effect,depthTest)==offsetof(C3D_Effect,alphaTest)+12);
namespace cgx03 {
static unsigned selected;
static Stats report{};
void configure(unsigned mode){selected=mode;}
Stats stats(){return report;}
static State derive(const C3D_Effect& e){return {e.zBuffer?1u:0u,u32(e.cullMode),e.zScale,e.zOffset,e.alphaTest,e.stencilMode,e.stencilOp,e.depthTest,e.blendClr,e.alphaBlend,u32(e.clrLogicOp),e.fragOpMode,e.fragOpShadow,e.earlyDepth?1u:0u,u32(e.earlyDepthFunc),e.earlyDepthRef};}
}
extern "C" void __real_C3Di_EffectBind(C3D_Effect*);
extern "C" void __wrap_C3Di_EffectBind(C3D_Effect* effect){
 if(!cgx03::selected||!effect){__real_C3Di_EffectBind(effect);return;}
 if(cgx03::selected==1){
  u32 expected[cgx03::packet_words];citrogx::Words w(expected,expected+cgx03::packet_words);
  cgx03::packet(w,cgx03::derive(*effect));auto*base=gpuCmdBuf;const auto start=gpuCmdBufOffset;
  __real_C3Di_EffectBind(effect);++cgx03::report.admitted;
  if(base!=gpuCmdBuf||!base||gpuCmdBufOffset!=start+cgx03::packet_words||std::memcmp(base+start,expected,sizeof(expected)))++cgx03::report.failed;
  return;
 }
 if(gpuCmdBuf&&gpuCmdBufOffset<=gpuCmdBufSize&&cgx03::packet_words<=gpuCmdBufSize-gpuCmdBufOffset){
  citrogx::Words w(gpuCmdBuf+gpuCmdBufOffset,gpuCmdBuf+gpuCmdBufSize);cgx03::packet(w,cgx03::derive(*effect));gpuCmdBufOffset+=cgx03::packet_words;return;
 }
 __real_C3Di_EffectBind(effect);
}
