"""Direct-thread all authenticated original VM primary and secondary table
entries using GNU C++ labels-as-values on ARM11. Original live relocated
table loads, context updates and transfer budget are preserved. Unknown
or changed targets use the original local dispatcher. The generated local
table/labels are owner-local and are not part of this source distribution.
"""
from pathlib import Path
import argparse,hashlib,importlib.util,json,re,sys
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'v1180'))
from plan_clusters import blocks,original_table
s=importlib.util.spec_from_file_location('v1183',root/'v1183/rewrite.py');sub=importlib.util.module_from_spec(s);s.loader.exec_module(sub)
PIN='8403261103d886715ec7a4f5397a116b984e8ab46fbf9ecfb1587497750e4ac8'
def one(s,a,b):
 assert s.count(a)==1,(a[:110],s.count(a));return s.replace(a,b,1)
def lower(body,table,ids,secondary):
 sec='true' if secondary else 'false';idx='v190_cache.value0' if secondary else 'ctx.gpr[5]'
 anchor='    if (++local_transfers < 2048u) { entry_id = 0u; goto LOCAL_DISPATCH; }'
 assert body.count(anchor)==1
 # The original live table load and local_pc/jump_target assignments remain.
 # Local variables are trivial and initialized in the source scope only.
 entries=',\n'.join(f'        {{0x{t}u,{ids[t]}u,&&L_{t}}}'for t in table)
 code=f'''    psp::v1198::audit(ctx,v190_cache.value0,v190_cache.value1,jump_target,{idx},{sec});
    if (++local_transfers < 2048u) {{
        entry_id=0u;
        if(enabled1198) {{
            struct ThreadTarget1198 {{std::uint32_t guest;std::uint16_t id;const void* target;}};
            static const ThreadTarget1198 threaded[]={{
{entries}
            }};
            const auto shifted1198={idx};
            const auto index1198=shifted1198>>2u;
            if((shifted1198&3u)==0u&&index1198<sizeof(threaded)/sizeof(threaded[0])) {{
                const auto&t1198=threaded[index1198];
                if(t1198.guest==jump_target) {{
                    entry_id=t1198.id;
                    psp::v1198::taken({sec});
                    goto *t1198.target;
                }}
            }}
            psp::v1198::mismatch();
        }}
        goto LOCAL_DISPATCH;
    }}'''
 return one(body,anchor,code)
def rewrite(unit,boot):
 src=unit.read_text();assert hashlib.sha256(src.encode()).hexdigest()==PIN
 table=original_table(boot);st=sub.subtype_table(boot);b=blocks(unit)
 start=src.index('static void v174_merged_entry(');end=src.index('\nvoid recomp_unit_0016_entry(',start)
 ids={pc:int(i)for i,pc in re.findall(r'case (\d+)u: goto L_([0-9A-F]{8});',src[start:end])}
 assert set(table+st)<=set(ids)
 for anchor,t,sec in (('088478F8',table,False),('08848608',st,True)):
  src=one(src,'L_'+anchor+':'+b[anchor],'L_'+anchor+':'+lower(b[anchor],t,ids,sec))
 # Original dynamic native-call operand already loaded; observe resolved
 # target at the actual handler, preserving all call and return semantics.
 targetbody=b['088499E0'];anchor='    jump_target = ctx.gpr[7];'
 assert targetbody.count(anchor)==1
 src=one(src,'L_088499E0:'+targetbody,'L_088499E0:'+targetbody.replace(anchor,anchor+'\n    psp::v1204::target(psp::v1198::audit_window,v190_cache.value1-8u,jump_target);'))
 src=one(src,'L_088499F8:\n','L_088499F8:\n    psp::v1204::returned(psp::v1198::audit_window);\n')
 sig='static void v174_merged_entry(Runtime &rt, AllegrexContext &ctx, std::uint16_t direct_entry_id, GuestMemory::AotFastView &aot_mem_ref) {'
 src=one(src,sig,sig+'\n    const bool enabled1198=psp::v1198::enabled();')
 inc='#include "psprecomp/runtime.hpp"';src=one(src,inc,inc+'\n#include "psp_vm_threaded_v1198.hpp"\n#include "psp_vm_call_target_v1204.hpp"')
 return src,dict(primary_entries=len(table),primary_distinct_targets=len(set(table)),secondary_entries=len(st),secondary_distinct_targets=len(set(st)),actual_original_table_verified=True)
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('unit',type=Path);p.add_argument('--boot',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args()
 src,r=rewrite(a.unit,a.boot);a.out.write_text(src);print(json.dumps(r,indent=2))
