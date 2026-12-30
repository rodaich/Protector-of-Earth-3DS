"""Owner-local opt-in rewriter. Never packages original AOT or assets."""
from pathlib import Path
import argparse,subprocess,sys,shutil
p=argparse.ArgumentParser();p.add_argument('--source-root',type=Path,required=True);p.add_argument('--input-unit',type=Path,required=True);p.add_argument('--output-unit',type=Path,required=True);p.add_argument('--variant',choices=('clone','root'),default='clone');a=p.parse_args()
here=Path(__file__).resolve().parent
assert a.input_unit.resolve()!=a.output_unit.resolve(),'Use a separate experimental output unit'
assert a.input_unit.name=='generated_unit_0031.cpp' and a.input_unit.is_file()
d=a.source_root/'runtime/ben10';main=a.source_root/'platform/3ds-ben10/main.cpp'
assert d.is_dir() and main.is_file()
a.output_unit.parent.mkdir(parents=True,exist_ok=True)
mid=a.output_unit.with_name(a.output_unit.name+'.material.tmp');assert not mid.exists()
subprocess.run([sys.executable,here/'rewrite_material.py',a.input_unit,mid],check=True)
subprocess.run([sys.executable,here/('rewrite_clone.py'if a.variant=='clone'else 'rewrite_split_root.py'),mid,a.output_unit],check=True)
mid.unlink()
for name in ['psp_material_span_v1117.hpp','psp_local_clone_v1118.hpp','psp_split_graphics_root_v1121.hpp']:
 dst=d/name
 if dst.exists():assert dst.read_bytes()==(here/name).read_bytes(),f'Conflicting existing header: {name}'
 else:shutil.copyfile(here/name,dst)
s=main.read_text()
anchor='#include "psp_runtime_v21.hpp"';assert s.count(anchor)==1
assert 'psp_material_span_v1117.hpp' not in s,'Already integrated; use a fresh source tree'
s=s.replace(anchor,anchor+'\n#include "psp_material_span_v1117.hpp"\n#include "psp_local_clone_v1118.hpp"\n#include "psp_split_graphics_root_v1121.hpp"')
anchor='        std::uint64_t guest_vblanks = 0;';assert s.count(anchor)==1
s=s.replace(anchor,anchor+'''
        if(auto*f=std::fopen(PSP_REPORT_ROOT "/v1117-material-span.flag","rb")){
            const int m=std::fgetc(f);std::fclose(f);psp::v1117::mode=m=='A'?1u:m=='P'?2u:0u;
        }
        if(auto*f=std::fopen(PSP_REPORT_ROOT "/v1118-local-clone.flag","rb")){
            const int m=std::fgetc(f);std::fclose(f);psp::v1118::mode=m=='A'?1u:m=='P'?2u:m=='C'?3u:0u;
        }
        if(auto*f=std::fopen(PSP_REPORT_ROOT "/v1121-split-graphics-root.flag","rb")){
            const int m=std::fgetc(f);std::fclose(f);psp::v1121::mode=m=='A'?1u:m=='P'?2u:m=='C'?3u:0u;
        }''')
anchor='        write_boot_report("audio-summary", audio_summary.c_str(), &ge_context);';assert s.count(anchor)==1
s=s.replace(anchor,anchor+'''
        if(psp::v1117::mode){if(auto*f=std::fopen(PSP_REPORT_ROOT "/v1117-material-span.txt","wb")){psp::v1117::report(f);std::fclose(f);}}
        if(psp::v1118::mode){if(auto*f=std::fopen(PSP_REPORT_ROOT "/v1118-local-clone.txt","wb")){psp::v1118::report(f);std::fclose(f);}}
        if(psp::v1121::mode){if(auto*f=std::fopen(PSP_REPORT_ROOT "/v1121-split-graphics-root.txt","wb")){psp::v1121::report(f);std::fclose(f);}}''')
main.write_text(s)
print('Generated private unit:',a.output_unit)
