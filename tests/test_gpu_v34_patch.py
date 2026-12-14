"""Check V34's exact patch anchors and signature size for all PSP weight counts."""
import re
from pathlib import Path
root=Path(__file__).resolve().parents[1]
backend=root/'third_party/P3P3DS/platform/3ds'
source={v:(backend/('gpu_renderer.'+ext)).read_text() for v,ext in [('_cpp','cpp'),('_hpp','hpp')]}
for revision in (31,32,33,34):
    patch=(root/f'cmake/apply_psp_gpu_v{revision}_patch.cmake').read_text()
    matches=re.findall(rf'v{revision}_replace\((_cpp|_hpp) \[=\[(.*?)\]=\] \[=\[(.*?)\]=\]\)',patch,re.S)
    assert matches
    for v,old,new in matches:
        assert source[v].count(old)==1,(revision,v,old[:100])
        source[v]=source[v].replace(old,new)
for weights in range(9):
    assert 2+20+1+14+12+16+12+12*weights+5+75 == 157+12*weights
assert (1536<<10)//28 < 65536
assert 'arena_ + kVertexBytes' not in source['_cpp']
assert 'vertex_bytes_ = kVertexBytes' in source['_cpp']
assert 'sig_.resize(157u + bones)' in source['_cpp']
# The 32-bit descriptor hash does not change full key equality or bank identity.
assert 'std::unordered_map<TextureKey, CachedTexture, TextureKeyHash>' in source['_hpp']
assert 'native_textures_.read(' in source['_cpp']
core=root/'cmake/apply_psp_v34_core_patch.cmake'
# The source is present in a recursive checkout; the staging tree may hold
# only the GPU pin. Check anchors when it is available.
files={'_g':root/'third_party/P3P3DS/core/src/hle/ge.cpp',
       '_h':root/'third_party/P3P3DS/recomp/PSPRecomp/include/psprecomp/runtime.hpp',
       '_c':root/'third_party/P3P3DS/recomp/PSPRecomp/src/runtime.cpp'}
if all(p.exists() for p in files.values()):
    texts={k:p.read_text() for k,p in files.items()}
    for v,old,new in re.findall(r'v34_core_replace\((_g|_h|_c) \[=\[(.*?)\]=\] \[=\[(.*?)\]=\]\)',core.read_text(),re.S):
        assert old in texts[v],(v,old[:100])
        texts[v]=texts[v].replace(old,new)
    assert texts['_g'].count('v34_matrix_write(regs_.')==5
    assert 'case 0xC4: case 0xEA: ++regs_.state_version;' in texts['_g']
    assert texts['_c'].count('if (g_v34_aot_profile) v34_sample_aot(')==5
    assert texts['_h'].count('if (g_v34_aot_profile) v34_sample_aot(')==1
print('V34 GPU/core patch anchors and arena/signature bounds: PASS')
