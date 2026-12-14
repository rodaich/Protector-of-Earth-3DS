"""Validate generated V31+V32+V33 anchors against the immutable dependency source."""
import re
from pathlib import Path
root=Path(__file__).resolve().parents[1]
backend=root/'third_party/P3P3DS/platform/3ds'
source={v:(backend/('gpu_renderer.'+ext)).read_text() for v,ext in [('_cpp','cpp'),('_hpp','hpp')]}
for revision in (31,32,33):
    patch=(root/f'cmake/apply_psp_gpu_v{revision}_patch.cmake').read_text()
    matches=re.findall(rf'v{revision}_replace\((_cpp|_hpp) \[=\[(.*?)\]=\] \[=\[(.*?)\]=\]\)',patch,re.S)
    assert matches
    for v,old,new in matches:
        assert source[v].count(old)==1,(v,old[:100])
        source[v]=source[v].replace(old,new)
assert source['_cpp'].index('native_textures_.read(')<source['_cpp'].index('native_textures_.record(')
assert 'if (!prepared)' in source['_cpp']
assert 'recover_texture_memory()' not in source['_cpp']
assert 'texture_budget_' in source['_cpp']
assert '++gpu_stats_.texture_forced_evictions' in source['_cpp']
assert source['_cpp'].index('    flush_frame();',source['_cpp'].index('bool GpuRenderer::init_texture'))<source['_cpp'].index('++gpu_stats_.texture_forced_evictions')
print('V31 + V32 + V33 pinned GPU patch anchors: PASS')
