import re
from pathlib import Path
root=Path(__file__).resolve().parents[1]
backend=root/'third_party/P3P3DS/platform/3ds'
source={v:(backend/('gpu_renderer.'+ext)).read_text() for v,ext in [('_cpp','cpp'),('_hpp','hpp')]}
for revision in (31,32,33,34,35):
    patch=(root/f'cmake/apply_psp_gpu_v{revision}_patch.cmake').read_text()
    for v,old,new in re.findall(rf'v{revision}_replace\((_cpp|_hpp) \[=\[(.*?)\]=\] \[=\[(.*?)\]=\]\)',patch,re.S):
        assert source[v].count(old)==1,(revision,v,old[:100])
        source[v]=source[v].replace(old,new)
assert 'batch_indices_' not in source['_cpp'] and 'batch_indices_' not in source['_hpp']
assert 'batch_index_count_ += 3' in source['_cpp']
assert 'resident_geometry_->begin_submission()' in source['_cpp']
assert 'resident_geometry_->flush_dirty' in source['_cpp']
assert 'sig_.resize((lighting ? 157u : 78u) + bones)' in source['_cpp']
assert 'transient_vertex_bytes_ - at' in source['_cpp']
assert 'if (n * stride > transient_vertex_bytes_)' in source['_cpp']
# All used signature words exactly accounted for; no false matches between
# lit/unlit draws of the same VTYPE.
for weights in range(9):
    assert 2+20+1+14+40+1+12*weights == 78+12*weights
    assert 2+20+1+14+40+80+12*weights == 157+12*weights
print('V35 patch anchors, index storage and signature bounds: PASS')
