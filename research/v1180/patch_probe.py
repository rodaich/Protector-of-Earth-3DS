"""Install an opt-in, diagnostic-only original interpreter address census.
Original program text stays locally generated. No guest instruction mutation."""
from pathlib import Path
import sys,shutil,re
here=Path(__file__).resolve().parent
def one(s,a,b):
    if s.count(a)!=1:raise ValueError(f'expected exact anchor: {a[:90]!r}, count={s.count(a)}')
    return s.replace(a,b,1)
def patch_main(src):
    dest=src/'runtime/ben10/psp_stratwad_pc_v1180.hpp';shutil.copyfile(here/dest.name,dest)
    p=src/'platform/3ds-ben10/main.cpp';s=p.read_text()
    s=one(s,'#include "psp_v59_palette.hpp"','#include "psp_v59_palette.hpp"\n#include "psp_stratwad_pc_v1180.hpp"')
    anchor='            const auto presentation=present_guest(info);'
    # Start/stop at matching original guest VBlank numbers; no host pacing changes.
    s=one(s,anchor,'''            if(v32_stop_vblank==14400u && runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"){
                if(guest_vblanks==12960u)psp::v1180::census.start();
                if(guest_vblanks==14160u){
                    psp::v1180::census.stop();
                    if(auto*f=std::fopen(PSP_REPORT_ROOT "/v1180-stratwad-pc.txt","wb")){
                        psp::v1180::census.write(f);std::fclose(f);
                    }
                }
            }
'''+anchor)
    p.write_text(s)
def patch_unit(unit):
    s=unit.read_text()
    # Two original sites: fetched packed word before original byte decoding,
    # and original table dispatch after the real table read.
    a='L_088478C0:\n    {\n      const auto word157=v190_cache.value0;'
    s=one(s,a,'L_088478C0:\n    psp::v1180::census.decode(v190_cache.value1,v190_cache.value0);\n    {\n      const auto word157=v190_cache.value0;')
    b='''L_088478F8:
    ctx.gpr[5] = (ctx.gpr[5] << 2u);
    ctx.gpr[1] = (2191u << 16u);
    ctx.gpr[1] = (ctx.gpr[1] + ctx.gpr[5]);
    ctx.gpr[1] = (aot_mem.aot_load32(ctx.gpr[1] + static_cast<std::uint32_t>(-14704)));
    jump_target = ctx.gpr[1];'''
    s=one(s,b,b+'\n    psp::v1180::census.dispatch();')
    s=one(s,'#include "psprecomp/runtime.hpp"','#include "psprecomp/runtime.hpp"\n#include "psp_stratwad_pc_v1180.hpp"')
    unit.write_text(s)
if __name__=='__main__':
    mode,path=sys.argv[1:]
    {'main':patch_main,'unit':patch_unit}[mode](Path(path))
