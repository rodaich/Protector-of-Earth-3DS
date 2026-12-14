from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
backend=root/'third_party/P3P3DS'
def apply(src,patch,pattern):
    matches=re.findall(pattern,patch.read_text(),re.S)
    for v,old,new in matches:
        if v not in src: continue
        assert old in src[v],(patch.name,v,old[:120])
        src[v]=src[v].replace(old,new)
    return src
gpu={v:(backend/('platform/3ds/gpu_renderer.'+ext)).read_text() for v,ext in [('_cpp','cpp'),('_hpp','hpp')]}
for rev in (31,32,33,34,35,36,38,39,40,41):
    apply(gpu,root/f'cmake/apply_psp_gpu_v{rev}_patch.cmake',rf'v{rev}_replace\((_cpp|_hpp) \[=\[(.*?)\]=\] \[=\[(.*?)\]=\]\)')
assert 'psp::v41::degenerate(a,b,c)' in gpu['_cpp']
assert 'PSP_V41_DROP_DEGENERATE' in gpu['_cpp']
ge=(backend/'core/src/hle/ge.cpp').read_text()
runtime=(backend/'recomp/PSPRecomp/src/runtime.cpp').read_text()
old={'_g':ge,'_c':runtime}
apply(old,root/'cmake/apply_psp_v34_core_patch.cmake',r'v34_core_replace\((_g|_c) \[=\[(.*?)\]=\] \[=\[(.*?)\]=\]\)')
src={'_g':old['_g'],'_rc':old['_c'],'_geo_src':(backend/'core/src/ge/geometry.cpp').read_text()}
apply(src,root/'cmake/apply_psp_v40_core_patch.cmake',r'v40_core_replace\((_g|_rc) \[=\[(.*?)\]=\] \[=\[(.*?)\]=\]\)')
src['_r']=src.pop('_rc')
apply(src,root/'cmake/apply_psp_v41_core_patch.cmake',r'v41_core_replace\((_g|_r|_geo_src) \[=\[(.*?)\]=\] \[=\[(.*?)\]=\]\)')
assert src['_geo_src'].count('static_cast<const psprecomp::GuestMemory&>(memory).raw_pointer(')==6
assert 'v41_scope.plain' in src['_g'] and 'v41_palette' in src['_g']
assert src['_r'].count('const bool v41_timed')==2
print('V41 pinned combined core / GPU patch anchors PASS')
