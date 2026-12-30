"""Enable optional full threaded dispatch for the authenticated original.
Diagnostic B/A controls sample original VM state; fast P emits no audit."""
import sys,shutil
from pathlib import Path
r=Path(sys.argv[1]);here=Path(__file__).resolve().parent
def one(s,a,b):
    assert s.count(a)==1,(a[:90],s.count(a))
    return s.replace(a,b,1)
shutil.copyfile(here/'psp_vm_threaded_v1198.hpp',r/'runtime/ben10/psp_vm_threaded_v1198.hpp')
shutil.copyfile(here.parent/'v1204/psp_vm_call_target_v1204.hpp',r/'runtime/ben10/psp_vm_call_target_v1204.hpp')
p=r/'platform/3ds-ben10/main.cpp';s=p.read_text()
s=one(s,'#include "psp_v59_palette.hpp"','#include "psp_v59_palette.hpp"\n#include "psp_vm_threaded_v1198.hpp"\n#include "psp_vm_call_target_v1204.hpp"')
a='        write_boot_report("aot-register-complete", "Generated function registration returned.");'
s=one(s,a,a+'''
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"){
            if(auto*f=std::fopen(PSP_REPORT_ROOT "/v1198-threaded.flag","rb")){
                int m=std::fgetc(f);std::fclose(f);
                psp::v1198::mode=m=='B'?1u:m=='A'?2u:m=='P'?3u:0u;
            }
        }
''')
a='            const auto presentation=present_guest(info);'
s=one(s,a,'''            if((psp::v1198::mode==1u||psp::v1198::mode==2u)&&v32_stop_vblank==14400u){
                if(guest_vblanks==12960u)psp::v1198::audit_window=true;
                if(guest_vblanks==14160u){
                    psp::v1198::audit_window=false;
                    if(auto*f=std::fopen(PSP_REPORT_ROOT "/v1198-threaded.txt","wb")){
                        psp::v1198::write(f);std::fclose(f);
                    }
                    if(auto*f=std::fopen(PSP_REPORT_ROOT "/v1204-call-targets.txt","wb")){
                        psp::v1204::write(f);std::fclose(f);
                    }
                }
            }
'''+a)
p.write_text(s)
