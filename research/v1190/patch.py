"""Bind original streaming metadata decoder destinations diagnostically.
Adapt the prior verified V1014 exact entry/exit, using read-only existing
ordinary-RAM spans instead of introducing any global write monitor."""
from pathlib import Path
import shutil,sys
here=Path(__file__).resolve().parent
def one(s,a,b):
 assert s.count(a)==1,(a[:100],s.count(a));return s.replace(a,b,1)
def unit(p):
 s=p.read_text()
 a='L_08882ED4:\n    ctx.gpr[29] = (ctx.gpr[29] + static_cast<std::uint32_t>(-64));'
 b='L_08883040:\n    aot_mem.aot_store32(ctx.gpr[29] + static_cast<std::uint32_t>(16), ctx.gpr[18]);'
 s=one(s,a,a.replace('L_08882ED4:\n','L_08882ED4:\n    if(psp::v1190::active)psp::v1190::begin(ctx);\n'))
 s=one(s,b,b.replace('L_08883040:\n','L_08883040:\n    if(psp::v1190::active)psp::v1190::finish(ctx,aot_mem_ref);\n'))
 s=one(s,'#include "psprecomp/runtime.hpp"','#include "psprecomp/runtime.hpp"\n#include "psp_stratwad_load_bind_v1190.hpp"');p.write_text(s)
def main(r):
 for x in ('psp_sha256_v1014.hpp','psp_stratwad_load_bind_v1190.hpp'):shutil.copyfile(here/x,r/'runtime/ben10'/x)
 p=r/'platform/3ds-ben10/main.cpp';s=p.read_text()
 s=one(s,'#include "psp_v59_palette.hpp"','#include "psp_v59_palette.hpp"\n#include "psp_stratwad_load_bind_v1190.hpp"')
 a='        std::uint64_t guest_vblanks = 0;'
 s=one(s,a,a+'\n        psp::v1190::active=runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee";')
 a='            ++guest_vblanks;';s=one(s,a,a+'\n            psp::v1190::frame=static_cast<unsigned>(guest_vblanks);')
 a='        write_boot_report("runtime-stopped", runtime.stop_reason().c_str(), &ge_context);'
 s=one(s,a,a+'''\n        psp::v1190::active=false;psp::v1190::close();
        write_boot_report("v1190-load-binding-audit",("calls="+std::to_string(psp::v1190::calls)+" ends="+std::to_string(psp::v1190::ends)+" rows="+std::to_string(psp::v1190::rows)+" refused="+std::to_string(psp::v1190::refused)+" overlap="+std::to_string(psp::v1190::overlap)+" unmatched="+std::to_string(psp::v1190::unmatched)).c_str(),&ge_context);
''')
 p.write_text(s)
if __name__=='__main__':
 mode,path=sys.argv[1:];{'unit':unit,'main':main}[mode](Path(path))
