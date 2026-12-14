import re
from pathlib import Path
root=Path(__file__).resolve().parents[1]
backend=root/'third_party/P3P3DS/platform/3ds'
source={v:(backend/('gpu_renderer.'+ext)).read_text() for v,ext in [('_cpp','cpp'),('_hpp','hpp')]}
for revision in (31,32,33,34,35,36,38,39,40):
    patch=(root/f'cmake/apply_psp_gpu_v{revision}_patch.cmake').read_text()
    matches=re.findall(rf'v{revision}_replace\((_cpp|_hpp) \[=\[(.*?)\]=\] \[=\[(.*?)\]=\]\)',patch,re.S)
    assert matches
    for v,old,new in matches:
        count=source[v].count(old)
        expected=(3 if old=='last_texture_=nullptr;' and revision==40 else 7 if old=='memory.raw_pointer(' and revision==40 else 2 if revision==36 and 'textures_.erase(oldest)' in old else 1)
        assert count==expected,(revision,v,old[:100],count)
        source[v]=source[v].replace(old,new)
assert source['_cpp'].count('last_texture_=nullptr;')==3
assert 'last_texture_->checked_frame==frame_' in source['_cpp']
assert 'return ge::texture_hash(memory,regs,info);' in source['_cpp']
assert 'psp::v36::tile_scanout(dst,stride>=480u ? src : nullptr,stride,bpp' in source['_cpp']
assert 'if (layout.through || !on(regs,0x17))' in source['_cpp']
assert 'large_geometry_->begin_submission()' in source['_cpp']
assert 'large_geometry_->flush_dirty' in source['_cpp']
assert 'large_geometry_->get(' in source['_cpp']
assert 'native_geometry_.lookup(native_key,native_raw,out)' in source['_cpp']
assert 'index_ranges_.range(index_address,count,isize,ip,index_at,lo,hi)' in source['_cpp']
assert 'material_state != frag_key_' in source['_cpp']
assert '*env=material_envs_[psp::v39::env_index(func)]' in source['_cpp']
assert 'signature_matches(batch_sig_,sig_words,emit_signature)' in source['_cpp']
assert 'memory.v40_texture_epoch(info.address,span)' in source['_cpp']
assert source['_cpp'].count('v40_texture_front_.clear()')==3
assert 'v40_texture_front_.remember(key,last_texture_)' in source['_cpp']
assert 'if(native_raw && native_geometry_.capturing())' in source['_cpp']
print('V40 exact pinned GPU patch anchors: PASS')
