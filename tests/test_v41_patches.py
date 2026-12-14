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
assert 'C3D_TexInitVRAM(&t.tex, render_target_size(), render_target_size(), GPU_RGBA8)' in gpu['_cpp']
assert 'C3D_TexInit(&fallback_, kTargetSize, kTargetSize, GPU_RGBA8)' in gpu['_cpp']
assert '2.0f / kTargetSize' in gpu['_cpp']
assert 'v42-half-resolution.flag' in gpu['_cpp']
assert 'half_resolution_=true;simple_lighting_=true;' in gpu['_cpp']
assert '!(simple_lighting_ && tex!=nullptr)' in gpu['_cpp']
assert '(simple_lighting_ && textured)' in gpu['_cpp']
assert 'psp::v42::lower(v,true)' in gpu['_cpp']
assert 'kTargetSize * 272u *' in gpu['_cpp']
ge=(backend/'core/src/hle/ge.cpp').read_text()
# CMakeLists applies list-offset compatibility before the performance patches.
# Reproduce the changed dispatch tail that originally broke the V41 patch.
ge=ge.replace("execute(rt,l,word);\n            l.previous=op;",
              "execute(rt,l,word);\n            l.list_offset=state_.offset;\n            l.previous=op;")
runtime=(backend/'recomp/PSPRecomp/src/runtime.cpp').read_text()
old={'_g':ge,'_c':runtime}
apply(old,root/'cmake/apply_psp_v34_core_patch.cmake',r'v34_core_replace\((_g|_c) \[=\[(.*?)\]=\] \[=\[(.*?)\]=\]\)')
src={'_g':old['_g'],'_rc':old['_c'],'_geo_src':(backend/'core/src/ge/geometry.cpp').read_text()}
apply(src,root/'cmake/apply_psp_v40_core_patch.cmake',r'v40_core_replace\((_g|_rc) \[=\[(.*?)\]=\] \[=\[(.*?)\]=\]\)')
src['_r']=src.pop('_rc')
apply(src,root/'cmake/apply_psp_v41_core_patch.cmake',r'v41_core_replace\((_g|_r|_geo_src) \[=\[(.*?)\]=\] \[=\[(.*?)\]=\]\)')
assert src['_geo_src'].count('static_cast<const psprecomp::GuestMemory&>(memory).raw_pointer(')==6
assert 'v41_scope.plain' in src['_g'] and 'v41_palette' in src['_g']
assert src['_g'].count('const bool v42_same_palette')==1
assert '++psp::v41::profile.clut_reuse;break;' in src['_g']
assert 'l.pc+=4;l.list_offset=state_.offset;l.previous=op;' in src['_g']
assert src['_r'].count('const bool v41_timed')==2
print('V41 pinned combined core / GPU patch anchors PASS')

# In CI actually run CMake (rather than only simulating literal replacements).
# The initial V41 passed the Python test but failed during CMake configuration.
import shutil, subprocess, tempfile
if shutil.which("cmake"):
    paths = ["core/src/hle/ge.cpp", "core/src/ge/geometry.cpp"]
    paths += [f"recomp/PSPRecomp/include/psprecomp/{n}.hpp" for n in ("guest_memory", "runtime", "common")]
    paths += [f"recomp/PSPRecomp/src/{n}.cpp" for n in ("guest_memory", "runtime")]
    with tempfile.TemporaryDirectory() as name:
        temp = Path(name)
        for rel in paths:
            dst = temp / rel
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(backend / rel, dst)
        (temp / paths[0]).write_text(ge)
        for _ in range(2):
            for rev in (34, 40, 41):
                subprocess.run(["cmake", f"-DBEN10_ROOT={root}",
                   f"-DBEN10_P3P3DS_ROOT={temp}", "-P",
                   str(root / f"cmake/apply_psp_v{rev}_core_patch.cmake")], check=True)
        ge = (temp / paths[0]).read_text()
        assert ge.count("const bool v41_plain") == 1
        assert ge.count("const auto* v41_palette") == 1
        assert ge.count("const bool v42_same_palette") == 1
        assert ge.count("++v41_scope.plain") == 1
        assert "l.pc+=4;l.list_offset=state_.offset;l.previous=op;" in ge
        assert (temp / paths[1]).read_text().count("static_cast<const psprecomp::GuestMemory&>(memory).raw_pointer(") == 6
        print("V41 actual CMake core patch chain & repeated configuration PASS")
else:
    print("CMake absent: actual configuration test deferred to CI")
