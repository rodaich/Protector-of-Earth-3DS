#include <3ds.h>
#include <citro3d.h>
#include <cstddef>
#include <cstring>
extern "C" {
#include "vendor/citro3d_internal.h"
}
#include "cgx_state_cache.hpp"
#include "cgx_state_runtime.hpp"
static_assert(offsetof(C3D_Context,flags)==0x20);
static_assert(offsetof(C3D_Effect,depthTest)==offsetof(C3D_Effect,alphaTest)+12);
namespace cgx04 {
static unsigned selected;
static Stats report{};
static Shadow shadow;
void configure(unsigned mode){selected=mode;shadow.reset();}
Stats stats(){return report;}
static State derive(const C3D_Effect& e){return {e.zBuffer?1u:0u,u32(e.cullMode),e.zScale,e.zOffset,e.alphaTest,e.stencilMode,e.stencilOp,e.depthTest,e.blendClr,e.alphaBlend,u32(e.clrLogicOp),e.fragOpMode,e.fragOpShadow,e.earlyDepth?1u:0u,u32(e.earlyDepthFunc),e.earlyDepthRef};}
}
extern "C" void __real_C3Di_EffectBind(C3D_Effect*);
extern "C" bool __real_C3D_FrameBegin(u8);
extern "C" void __real_C3D_FrameEnd(u8);
extern "C" bool __real_C3D_FrameDrawOn(C3D_RenderTarget*);
extern "C" bool __real_C3Di_SplitFrame(u32**,u32*);
extern "C" bool __wrap_C3D_FrameBegin(u8 f){cgx04::shadow.reset();return __real_C3D_FrameBegin(f);}
extern "C" void __wrap_C3D_FrameEnd(u8 f){cgx04::shadow.reset();__real_C3D_FrameEnd(f);cgx04::shadow.reset();}
extern "C" bool __wrap_C3D_FrameDrawOn(C3D_RenderTarget* t){cgx04::shadow.reset();return __real_C3D_FrameDrawOn(t);}
extern "C" bool __wrap_C3Di_SplitFrame(u32** p,u32* n){cgx04::shadow.reset();return __real_C3Di_SplitFrame(p,n);}
extern "C" void __wrap_C3Di_EffectBind(C3D_Effect* e){
 using namespace cgx04;
 if(!selected||!e){shadow.reset();__real_C3Di_EffectBind(e);return;}
 auto s=derive(*e);u32* base=gpuCmdBuf;const u32 start=gpuCmdBufOffset,cap=gpuCmdBufSize;
 const State* prior=shadow.reuse(base,start,cap);
 if(selected==1){
  u32 full[cgx03::packet_words],compact[cgx03::packet_words];Words w(full,full+cgx03::packet_words),d(compact,compact+cgx03::packet_words);cgx03::packet(w,s);delta(d,s,prior);
  ++report.calls;if(prior){++report.eligible;report.omitted_words+=cgx03::packet_words-d.size();}
  __real_C3Di_EffectBind(e);
  if(!base||gpuCmdBuf!=base||start>gpuCmdBufSize||gpuCmdBufOffset!=start+cgx03::packet_words||gpuCmdBufOffset>gpuCmdBufSize||std::memcmp(base+start,full,sizeof(full))){++report.failed;shadow.reset();}
  else shadow.commit(base,gpuCmdBufOffset,s);
  return;
 }
 if(base&&start<=cap&&cgx03::packet_words<=cap-start){Words w(base+start,base+cap);delta(w,s,prior);gpuCmdBufOffset=start+static_cast<u32>(w.size());shadow.commit(base,gpuCmdBufOffset,s);return;}
 shadow.reset();__real_C3Di_EffectBind(e);
}
