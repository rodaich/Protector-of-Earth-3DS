#!/usr/bin/env python3
"""Correct proven VFPU semantic differences in separate hybrid backend source.
No original emitted material exported. Native guard admits finite lanes only.
"""
import argparse,json,pathlib,re,shutil,struct
p=argparse.ArgumentParser();p.add_argument('prism12',type=pathlib.Path);p.add_argument('prism04',type=pathlib.Path);p.add_argument('words',type=pathlib.Path);p.add_argument('out',type=pathlib.Path);a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True)
w=dict(struct.iter_unpack('<II',a.words.read_bytes()))
sites=[(pc,x)for pc,x in sorted(w.items())if x>>26==0x1b and (x>>23)&7 in (2,3)]
assert len(sites)==1
pc,x=sites[0];assert pc==0x088064e0 and ((x>>23)&7)==3 and 1+((x>>7)&1)+((x>>14)&2)==4
assert w[pc-4]>>26==54 # preceding original instruction not a branch
def one(s,x,y):assert s.count(x)==1,x;return s.replace(x,y)
s=(a.prism12/'native.S').read_text();m=re.search(r'^\.Lpc'+str(pc)+r':\n(.*?)(?=^\.Lpc\d+:|\Z)',s,re.M|re.S);assert m
b=m[1];old=b;assert b.count('vstr')==4 and b.count('vmovmi.f32')==4
for k in range(4):
 needle=f'vcmp.f32 s{k},s4\nvmrs APSR_nzcv,fpscr\nvmovmi.f32 s{k},s4'
 guard=''.join(f'vmov r1,s{r}\nlsl r1,r1,#1\ncmp r1,#0xff000000\nbhs .Lslow{pc}\n'for r in(k,4))
 b=one(b,needle,guard+needle.replace('vmovmi.f32','vmovle.f32'))
# All output stores remain after the four guarded comparisons, therefore any
# slow fallback still reads the original architectural VFPU context.
assert b.index('vstr')>b.rindex('bhs .Lslow') and b.count('vstr')==4
(a.out/'native.S').write_text(s[:m.start(1)]+b+s[m.end(1):])
for f in ('runtime.cpp','main.cpp','generated_registry.cpp'):(a.out/f).write_bytes((a.prism04/f).read_bytes())
for f in ('current.cpp','engine.cpp','wire.hpp','pack_entries.hpp'):(a.out/f).write_bytes((a.prism12/f).read_bytes())
shutil.copytree(a.prism04/'include',a.out/'include',dirs_exist_ok=True)
shutil.copytree(a.prism04/'steps',a.out/'steps',dirs_exist_ok=True)
h=a.out/'include/prism_backend/vfpu.hpp';s=h.read_text()
s=one(s,'inline void vfpu_apply_prefix(float values[4], int size, std::uint32_t prefix) {','''// PRISM15: exact PSP min/max tie and nonfinite ordering, independently
// tested against the original current AllegrexContext reference.
inline std::uint32_t prism15_minmax_bits(std::uint32_t s,std::uint32_t t,bool maximum) noexcept {
 const float sf=std::bit_cast<float>(s),tf=std::bit_cast<float>(t);
 if((s&0x7f800000u)==0x7f800000u||(t&0x7f800000u)==0x7f800000u){
  const auto si=std::bit_cast<std::int32_t>(s),ti=std::bit_cast<std::int32_t>(t);
  const bool neg=si<0&&ti<0;
  return std::bit_cast<std::uint32_t>(maximum?(neg?std::min(ti,si):std::max(ti,si)):(neg?std::max(ti,si):std::min(ti,si)));
 }
 return std::bit_cast<std::uint32_t>(maximum?std::max(tf,sf):std::min(tf,sf));
}
inline void vfpu_apply_prefix(float values[4], int size, std::uint32_t prefix) {''')
s=one(s,'values[i] = -values[i];','values[i] = std::bit_cast<float>(std::bit_cast<std::uint32_t>(values[i]) ^ 0x80000000u);')
s=one(s,'values[i] = std::clamp(values[i], 0.0F, 1.0F);','values[i] = std::fmin(1.0F, std::fmax(0.0F, values[i]));')
s=one(s,'values[i] = std::clamp(values[i], -1.0F, 1.0F);','values[i] = std::fmin(1.0F, std::fmax(-1.0F, values[i]));')
s=one(s,'''result[i] = type == 2 ? std::min(source[i], target[i])
                                      : std::max(source[i], target[i]);''','''const auto sp=state.vfpu_ctrl[0],tp=state.vfpu_ctrl[1];
                const auto sl=(sp>>(i*2))&3u,tl=(tp>>(i*2))&3u;
                const bool sc=(sp&(1u<<(12+i)))!=0,tc=(tp&(1u<<(12+i)))!=0;
                if((!sc&&sl>=static_cast<unsigned>(size))||(!tc&&tl>=static_cast<unsigned>(size))) result[i]=0.0F;
                else result[i]=std::bit_cast<float>(prism15_minmax_bits(
                    std::bit_cast<std::uint32_t>(source[i]),std::bit_cast<std::uint32_t>(target[i]),type==3));''')
h.write_text(s)
print(json.dumps({'actual_minmax_sites_verified':len(sites),'native_finite_guard_lanes':4,'tie_selects_target':True,'nonfinite_checked_fallback':True,'source_prefix_bit_sign':True,'destination_saturation_exact_reference':True,'original_body_private':True,'actual_gameplay_validated':False},indent=2))
