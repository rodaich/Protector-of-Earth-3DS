#!/usr/bin/env python3
"""GPL-3.0-or-later. Shared live register state between direct ARM11 backend
and original AllegrexContext. No reinterpret-cast of floats, no change to
existing runtime/HLE context size. Owner-local generated helpers only.
"""
import argparse,json,re,shutil
from pathlib import Path
def once(s,a,b):assert s.count(a)==1,a;return s.replace(a,b,1)
def ci(i):return ((i%32)//4)*16+(i%4)*4+i//32
def offset(x):
    if x<136:return x
    if x<264:return x+4
    if x==264:return 268
    if x<780:return 272+4*ci((x-268)//4)
    if x<844:return x+4
    if x==844:return 136
    raise ValueError(x)
def patch_runtime(s):
    a='''struct State {
    std::uint32_t gpr[32]{};
    std::uint32_t hi{};
    std::uint32_t lo{};
    std::uint32_t fpr[32]{};
    std::uint32_t fcr31{};
    std::uint32_t vfpu[128]{};
    std::uint32_t vfpu_ctrl[16]{0x000000e4U, 0x000000e4U};
    std::uint32_t pc{};'''
    b='''// Bit-preserving view over the original float register banks. No type-pun
// aliasing; proxy assignment copies the represented bits, not its pointer.
struct LiveBits {
 float* p;
 operator std::uint32_t() const noexcept {return std::bit_cast<std::uint32_t>(*p);}
 LiveBits& operator=(std::uint32_t v) noexcept {*p=std::bit_cast<float>(v);return *this;}
 LiveBits& operator=(const LiveBits& v) noexcept {return *this=static_cast<std::uint32_t>(v);}
};
template<bool Vector>struct LiveBank {
 float* p;
 static constexpr unsigned map(unsigned i){if constexpr(Vector)return ((i%32u)/4u)*16u+(i%4u)*4u+i/32u;else return i;}
 LiveBits operator[](unsigned i) noexcept {return {p+map(i)};}
 std::uint32_t operator[](unsigned i)const noexcept{return std::bit_cast<std::uint32_t>(p[map(i)]);}
};
struct State {
    std::uint32_t* const gpr;
    std::uint32_t& hi;
    std::uint32_t& lo;
    LiveBank<false> fpr;
    std::uint32_t& fcr31;
    LiveBank<true> vfpu;
    std::uint32_t* const vfpu_ctrl;
    std::uint32_t& pc;
    void* const native_context;
    State(std::uint32_t*g,std::uint32_t&h,std::uint32_t&l,float*f,std::uint32_t&fc,float*v,std::uint32_t*c,std::uint32_t&ip,void*n) noexcept
     :gpr(g),hi(h),lo(l),fpr{f},fcr31(fc),vfpu{v},vfpu_ctrl(c),pc(ip),native_context(n){}'''
    s=once(s,a,b)
    a='''    float result{};
    std::memcpy(&result, &state.fpr[index & 31U], sizeof(result));
    return result;'''
    s=once(s,a,'    return std::bit_cast<float>(state.fpr[index & 31U]);')
    s=once(s,'    std::memcpy(&state.fpr[index & 31U], &value, sizeof(value));','    state.fpr[index & 31U]=std::bit_cast<std::uint32_t>(value);')
    if '#include <bit>' not in s:s='#include <bit>\n'+s
    return s
def patch_native(s):
    start=s.index('.Lscratch_store:\n');end=s.index('.Lpc',start)
    scratch=s[start:end];assert scratch.count('[r0,#860]')==1 and scratch.count('[r0,#864]')==1
    # Existing bridge never maps direct scratchpad: all those accesses use
    # original checked GameMemory callback. Preserve both slow entry labels.
    s=s[:start]+'.Lscratch_store:\n.Lscratch_read:\nldr r1,[lr]\nb .Lexit\n'+s[end:]
    s,n=re.subn(r'\[r0,#(\d+)\]',lambda m:f'[r0,#{offset(int(m[1]))}]',s)
    assert n>100000
    return s,n
def patch_engine(s):
    s=once(s,'extern "C" std::uint32_t psprism_arm11_enter(std::uint32_t*,const void*,const FastRam*,std::uint32_t*);','extern "C" std::uint32_t psprism_arm11_enter(void*,const void*,const FastRam*,std::uint32_t*);')
    s=re.sub(r'(?m)^static_assert\(offsetof\(State,fpr\).*?;\n','',s,count=1)
    assert 'offsetof(State' not in s
    s=once(s,'psprism_arm11_enter(cpu.gpr,entry,&ram,&budget)','psprism_arm11_enter(cpu.native_context,entry,&ram,&budget)')
    return s
def patch_current(s):
    s=once(s,'#include "fused_context.hpp"\n','')
    s=once(s,'prism_backend::State cpu{};prism09::copy_to(cpu,ctx);','''static_assert(offsetof(psprecomp::AllegrexContext,gpr)==0&&offsetof(psprecomp::AllegrexContext,hi)==128&&offsetof(psprecomp::AllegrexContext,lo)==132&&offsetof(psprecomp::AllegrexContext,pc)==136&&offsetof(psprecomp::AllegrexContext,fpr)==140&&offsetof(psprecomp::AllegrexContext,fcr31)==268&&offsetof(psprecomp::AllegrexContext,vfpu)==272&&offsetof(psprecomp::AllegrexContext,vfpu_ctrl)==784);
 prism_backend::State cpu(ctx.gpr.data(),ctx.hi,ctx.lo,ctx.fpr.data(),ctx.fcr31,ctx.vfpu.data(),ctx.vfpu_ctrl.data(),ctx.pc,&ctx);''')
    s=once(s,' struct Back{psprecomp::AllegrexContext&c;prism_backend::State&s;~Back(){prism09::copy_back(c,s);}}back{ctx,cpu};\n','')
    assert 'prism09::' not in s
    return s
def main():
    p=argparse.ArgumentParser();p.add_argument('full',type=Path);p.add_argument('hybrid',type=Path);p.add_argument('fused',type=Path);p.add_argument('native_root',type=Path);p.add_argument('out',type=Path);a=p.parse_args();r=a.out;r.mkdir(parents=True,exist_ok=True)
    shutil.copytree(a.full/'include',r/'include',dirs_exist_ok=True);shutil.copytree(a.full/'steps',r/'steps',dirs_exist_ok=True)
    f=r/'include/prism_backend/runtime.hpp';f.write_text(patch_runtime(f.read_text()))
    # Const bank read in vfpu_float already returns uint32_t; all other
    # indexed writes and bit-value reads remain original generated code.
    for name in ('bulk_ram.hpp','bulk_vram.hpp','pack_entries.hpp','wire.hpp'):shutil.copy2(a.fused/name,r/name)
    (r/'current.cpp').write_text(patch_current((a.fused/'current.cpp').read_text()))
    (r/'engine.cpp').write_text(patch_engine((a.fused/'engine.cpp').read_text()))
    native,n=patch_native((a.native_root/'native.S').read_text());(r/'native.S').write_text(native)
    print(json.dumps({'remapped_native_register_accesses':n,'layout_unchanged_original_context':True,'copies_removed':True,'scratchpad_original_callback_preserved':True,'actual_gameplay_validated':False},indent=2))
if __name__=='__main__':main()
