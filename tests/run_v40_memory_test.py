"""Exercise actual patched pinned GuestMemory on host, without modifying checkout."""
from pathlib import Path
import os, re, shutil, subprocess, tempfile
root=Path(__file__).resolve().parents[1]
pinned=root/'third_party/P3P3DS'
prefix='recomp/PSPRecomp'
paths=[f'{prefix}/include/psprecomp/{name}.hpp' for name in ('guest_memory','runtime','common')]
paths += [f'{prefix}/src/{name}.cpp' for name in ('guest_memory','runtime')]
paths += ["core/src/hle/ge.cpp"]
with tempfile.TemporaryDirectory() as tmp:
    tmp=Path(tmp)
    for path in paths:
        dest=tmp/path
        dest.parent.mkdir(parents=True,exist_ok=True)
        shutil.copyfile(pinned/path,dest)
    script=root/'cmake/apply_psp_v40_core_patch.cmake'
    if shutil.which("cmake"):
        for _ in range(2):
            subprocess.run(['cmake',f'-DBEN10_ROOT={root}',f'-DBEN10_P3P3DS_ROOT={tmp}','-P',str(script)],check=True)
    else:
        # Minimal literal-patch fallback for host development without CMake.
        for name in ("psp_memory_epoch_v40.hpp","psp_dispatch_v40.hpp"):
            shutil.copyfile(root/'runtime/ben10'/name,tmp/prefix/'include/psprecomp'/name)
        files={'_mh':paths[0],'_rh':paths[1],'_mc':paths[3],'_rc':paths[4],'_g':paths[5]}
        for v,old,new in re.findall(r'v40_core_replace\((_mh|_mc|_rh|_rc|_g) \[=\[(.*?)\]=\] \[=\[(.*?)\]=\]\)',script.read_text(),re.S):
            p=tmp/files[v];data=p.read_text()
            assert old in data,(v,old)
            p.write_text(data.replace(old,new))
    cmd=['g++','-std=c++20','-O2','-Wall','-Wextra','-Werror','-fsanitize=undefined','-DPSP_GE_V40=1','-DPSP_V40_MEMORY_EPOCH=1',f'-I{tmp/prefix/"include"}',str(root/'tests/psp_cpu_epoch_v40_test.cpp'),str(tmp/prefix/'src/guest_memory.cpp'),'-o',str(tmp/'test')]
    for extra,watch in [(['-DPSPRECOMP_AOT_ASSUME_NO_WRITE_WATCH=1'],None),([], '0x08010000')]:
        subprocess.run(cmd+extra,check=True)
        env=os.environ.copy()
        env.pop('PSPRECOMP_WATCH_WRITE',None)
        if watch: env['PSPRECOMP_WATCH_WRITE']=watch
        subprocess.run([str(tmp/'test')],check=True,env=env,stderr=subprocess.DEVNULL)
