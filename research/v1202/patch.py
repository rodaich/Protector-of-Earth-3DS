"""Optional owner-local authenticated source-block runtime integration."""
import sys,shutil
from pathlib import Path
here=Path(__file__).resolve().parent
def one(s,a,b):
 assert s.count(a)==1,(a[:90],s.count(a));return s.replace(a,b,1)
def unit(p):
 s=p.read_text()
 a='L_08882ED4:\n    ctx.gpr[29] = (ctx.gpr[29] + static_cast<std::uint32_t>(-64));'
 b='L_08883040:\n    aot_mem.aot_store32(ctx.gpr[29] + static_cast<std::uint32_t>(16), ctx.gpr[18]);'
 s=one(s,a,a.replace('L_08882ED4:\n','L_08882ED4:\n    psp::v1202::load_begin(ctx);\n'))
 s=one(s,b,b.replace('L_08883040:\n','L_08883040:\n    psp::v1202::load_finish(ctx,aot_mem_ref);\n'))
 s=one(s,'#include "psprecomp/runtime.hpp"','#include "psprecomp/runtime.hpp"\n#include "psp_source_block_runtime_v1202.hpp"')
 p.write_text(s)
def main(r):
 dest=r/'runtime/ben10'
 for f in (here/'psp_source_block_runtime_v1202.hpp',here.parent/'v1206/psp_script_dense_registry_v1206.hpp',here.parent/'v1195/psp_script_binding_v1195.hpp',here.parent/'v1196/psp_script_load_binder_v1196.hpp',here.parent/'v1190/psp_sha256_v1014.hpp'):
  shutil.copyfile(f,dest/f.name)
 sys.path.insert(0,str(here.parent/'v1208'))
 from dense_map import emit
 emit(here.parent.parent/'ben-private/v1201-generated-native-map-private.hpp',dest/'v1195-generated-hash-map-private.hpp')
 shutil.copyfile(here.parent.parent/'ben-private/v1201-load-identities-private.hpp',dest/'v1196-load-identities-private.hpp')
 p=r/'platform/3ds-ben10/main.cpp';s=p.read_text()
 s=one(s,'#include "psp_v59_palette.hpp"','#include "psp_v59_palette.hpp"\n#include "psp_source_block_runtime_v1202.hpp"')
 a='        write_boot_report("aot-register-complete", "Generated function registration returned.");'
 s=one(s,a,a+'''
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"){
            if(auto*f=std::fopen(PSP_REPORT_ROOT "/v1202-source-block.flag","rb")){
                int m=std::fgetc(f);std::fclose(f);
                psp::v1202::mode=m=='B'?1u:m=='A'?2u:m=='P'?3u:0u;
            }
        }
''')
 a='            const auto presentation=present_guest(info);'
 s=one(s,a,'''            if((psp::v1202::mode==1u||psp::v1202::mode==2u)&&v32_stop_vblank==14400u){
                if(guest_vblanks==12960u)psp::v1202::audit_window=true;
                if(guest_vblanks==14160u)psp::v1202::audit_window=false;
            }
'''+a)
 a='        write_boot_report("runtime-stopped", runtime.stop_reason().c_str(), &ge_context);'
 s=one(s,a,a+'''
        if(psp::v1202::mode){
            psp::v1202::audit_window=false;
            if(auto*f=std::fopen(PSP_REPORT_ROOT "/v1202-source-block.txt","wb")){
                psp::v1202::write(f);std::fclose(f);
            }
        }
''')
 p.write_text(s)
if __name__=='__main__':m,p=sys.argv[1:];{'main':main,'unit':unit}[m](Path(p))
