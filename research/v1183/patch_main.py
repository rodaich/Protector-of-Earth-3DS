import subprocess,sys,shutil
from pathlib import Path
r=Path(sys.argv[1]);here=Path(__file__).resolve().parent
subprocess.run([sys.executable,str(here.parent/'v1182/patch_main.py'),str(r)],check=True)
p=r/'platform/3ds-ben10/main.cpp';s=p.read_text()
a='#include "psp_vm_hot_operand_v1182.hpp"';assert s.count(a)==1
s=s.replace(a,a+'\n#include "psp_vm_subtype_v1183.hpp"',1)
a='''                        psp::v1182::write(f);std::fclose(f);
                    }'''
assert s.count(a)==1;s=s.replace(a,a+'''
                    if(auto*f=std::fopen(PSP_REPORT_ROOT "/v1183-subtype.txt","wb")){
                        psp::v1183::write(f);std::fclose(f);
                    }
''',1)
p.write_text(s);shutil.copyfile(here/'psp_vm_subtype_v1183.hpp',r/'runtime/ben10/psp_vm_subtype_v1183.hpp')
