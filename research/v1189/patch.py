"""Original VM entry + exact successor width probe. No execution changes."""
import hashlib,importlib.util,shutil,sys
from pathlib import Path
here=Path(__file__).resolve().parent
PIN='8403261103d886715ec7a4f5397a116b984e8ab46fbf9ecfb1587497750e4ac8'
def load1190():
 spec=importlib.util.spec_from_file_location('v1190_patch',here.parent/'v1190'/'patch.py')
 m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);return m
def one(s,a,b):
 assert s.count(a)==1,(a[:100],s.count(a));return s.replace(a,b,1)
def patch_unit(p):
 s=p.read_text();assert hashlib.sha256(s.encode()).hexdigest()==PIN
 sig='static void v174_merged_entry(Runtime &rt, AllegrexContext &ctx, std::uint16_t direct_entry_id, GuestMemory::AotFastView &aot_mem_ref) {'
 s=one(s,sig,sig+'\n    psp::v1189::Scope scope1189;')
 s=one(s,'L_088477A8:\n','L_088477A8:\n    scope1189.entry();\n')
 s=one(s,'L_088478C0:\n','L_088478C0:\n    scope1189.decode(v190_cache.value1,v190_cache.value0);\n')
 a='''L_088478F8:
    ctx.gpr[5] = (ctx.gpr[5] << 2u);
    ctx.gpr[1] = (2191u << 16u);
    ctx.gpr[1] = (ctx.gpr[1] + ctx.gpr[5]);
    ctx.gpr[1] = (aot_mem.aot_load32(ctx.gpr[1] + static_cast<std::uint32_t>(-14704)));
    jump_target = ctx.gpr[1];'''
 s=one(s,a,a+'\n    scope1189.dispatch();')
 s=one(s,'#include "psprecomp/runtime.hpp"','#include "psprecomp/runtime.hpp"\n#include "psp_vm_entry_delta_v1189.hpp"')
 p.write_text(s)
 if p.parent.name=='v190':
  secondary=p.parent.parent/'v408'/'generated_unit_0031.cpp'
  assert secondary.is_file(),'original decoder generated unit missing'
  load1190().unit(secondary)
def patch_main(r):
 shutil.copyfile(here/'psp_vm_entry_delta_v1189.hpp',r/'runtime/ben10/psp_vm_entry_delta_v1189.hpp')
 p=r/'platform/3ds-ben10/main.cpp';s=p.read_text()
 s=one(s,'#include "psp_v59_palette.hpp"','#include "psp_v59_palette.hpp"\n#include "psp_vm_entry_delta_v1189.hpp"')
 a='            const auto presentation=present_guest(info);'
 s=one(s,a,'''            if(v32_stop_vblank==14400u&&runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"){
                if(guest_vblanks==12960u)psp::v1189::active=true;
                if(guest_vblanks==14160u)psp::v1189::active=false;
            }
'''+a)
 a='        write_boot_report("runtime-stopped", runtime.stop_reason().c_str(), &ge_context);'
 s=one(s,a,a+'''
        if(psp::v1189::decoded){
            if(auto*f=std::fopen(PSP_REPORT_ROOT "/v1189-entry-delta.txt","wb")){
                psp::v1189::write(f);std::fclose(f);
            }
        }
''')
 p.write_text(s)
 load1190().main(r)
if __name__=='__main__':
 mode,path=sys.argv[1:];{'main':patch_main,'unit':patch_unit}[mode](Path(path))
