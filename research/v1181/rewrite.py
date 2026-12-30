"""Owner-local source bytecode pair lowering. Generates only on-supplied
original boot ELF, verified captured source range, and exact AOT handler text.
No original words or handlers are included in the published generator.

A first packed word is already fetched by the original VM. The candidate
specializes its constant operands, performs the same original fast stack store
and live dispatch table read, then executes a closed original handler body.
The next packed word is fetched in original order AFTER the handler. Match
failure/stack fallback/changed actual target/transfer limit preserve original
execution. No eager fetch, skipped original store, or simulated opcode.
"""
from __future__ import annotations
import argparse,collections,hashlib,json,re,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'v1180'))
from plan_clusters import original_table,blocks,eligible,LABEL
from match_live_pc import parse_trace
PIN='8403261103d886715ec7a4f5397a116b984e8ab46fbf9ecfb1587497750e4ac8'
INC='#include "psprecomp/runtime.hpp"'
DECODE='L_088478C0:\n    {\n      const auto word157=v190_cache.value0;'
NEXT='L_08847920'
FORBIDDEN=re.compile(r'\b(?:entry_id|local_pc|jump_target|local_transfers)\b|ctx\.(?:pc|fpr|vfpu)|\bthrow\b|\bnew\b')
STORE=re.compile(r'aot_mem\.aot_store(8|16|32)\(')
def strict(body):return eligible(body) and not FORBIDDEN.search(body)
def one(s,a,b):
    if s.count(a)!=1:raise ValueError(f'anchor {a[:80]!r}: {s.count(a)}')
    return s.replace(a,b,1)
def select(trace,plan,table,b,limit=16,min_edges=1000):
    q,rows=parse_trace(trace);d=json.loads(plan.read_text())
    pairs=collections.Counter()
    for run in d['private_runs']:
        run=[int(pc,16) for pc in run]
        for aa,bb in zip(run,run[1:]):
            if bb!=aa+4:continue
            wa,va,ca,seq,_=rows[aa];wb,vb,cb,_,_=rows[bb]
            if ca or cb or not strict(b[table[wa>>24]]) or not strict(b[table[wb>>24]]):continue
            pairs[wa,wb]+=min(seq,vb)
    result=[];firsts=set()
    for (wa,wb),n in pairs.most_common():
        if n<min_edges:break
        if wa in firsts:continue
        result.append((wa,wb,n));firsts.add(wa)
        if len(result)==limit:break
    if not result:raise ValueError('no source-backed closed hot pairs')
    return q,result

def wrapped(body):
    return STORE.sub(lambda m:'psp::v1181::store<'+str(int(m[1])//8)+'u>(aot_mem,',body)
def mark(field):return f'psp::v1181::mark(&psp::v1181::Stats::{field});'
def lower(word,target,handler,step,idx):
    """Original fast decode + actual original live table lookup. Every
    context field written exactly as original L_088478C0/F8 path."""
    op=word>>24;aa=(word>>16)&255;bb=(word>>8)&255;cc=word&255
    literal=f'0x{word:08X}u'
    # Original v157_try_store32_main_ram writes nothing on false.
    s=f'''    if(!aot_mem.v157_try_store32_main_ram(ctx.gpr[29]+44u,{literal})){{
        {mark('stack_refused')}
        goto V1181_ORIGINAL_DECODE;
    }}
    psp::v1181::audit_decode(ctx,v190_cache.value0,v190_cache.value1);
    ctx.gpr[17]={aa*4}u+ctx.gpr[23];
    ctx.gpr[18]={bb*4}u+ctx.gpr[21];
    v190_cache.value0={cc*4}u+ctx.gpr[22];
    v190_cache.value1+=4u;
    ctx.gpr[6]=1u;
    ctx.gpr[5]={op*4}u;
    ctx.gpr[1]=(2191u<<16u)+ctx.gpr[5];
    ctx.gpr[1]=aot_mem.aot_load32(ctx.gpr[1]+static_cast<std::uint32_t>(-14704));
    jump_target=ctx.gpr[1];
    local_pc=jump_target;
    if(++local_transfers>=2048u){{ {mark('budget_exit')} ctx.pc=jump_target;return;}}
    entry_id=0u;
    if(jump_target!=0x{target}u){{ {mark('target_mismatch')} goto LOCAL_DISPATCH; }}
    {mark('first' if step==0 else 'second')}
'''
    # Clone only actual original closed handler. Its true exit becomes
    # the next native continuation (or original fetch after final step).
    dest=f'V1181_PAIR_NEXT_{idx}' if step==0 else NEXT
    h=wrapped(handler)
    assert h.count(f'goto {NEXT};')==1
    h=h.replace(f'goto {NEXT};',f'goto {dest};',1)
    return s+'    {\n'+h+'    }\n'

def rewrite(s,table,b,pairs):
    if hashlib.sha256(s.encode()).hexdigest()!=PIN:raise ValueError('original generated VM unit identity drift')
    if s.count(DECODE)!=1:raise ValueError('original V157 decode anchor')
    # Reject source drift in the original decode and dispatch semantics.
    orig=s[s.index(DECODE):s.index('L_08847910:',s.index(DECODE))]
    for a in ('ctx.gpr[17]=((word157>>16u)&255u)<<2u;',
      'ctx.gpr[18]=((word157>>8u)&255u)<<2u;', 'v190_cache.value0=word157&255u;',
      'ctx.gpr[5]=word157>>24u;', 'v190_cache.value0 = (v190_cache.value0 << 2u);',
      'v190_cache.value1 = (v190_cache.value1 + static_cast<std::uint32_t>(4));',
      'ctx.gpr[17] = (ctx.gpr[23] + ctx.gpr[17]);',
      'ctx.gpr[18] = (ctx.gpr[21] + ctx.gpr[18]);',
      'v190_cache.value0 = (ctx.gpr[22] + v190_cache.value0);',
      'ctx.gpr[5] = (ctx.gpr[5] << 2u);',
      'ctx.gpr[1] = (2191u << 16u);',
      'ctx.gpr[1] = (aot_mem.aot_load32(ctx.gpr[1] + static_cast<std::uint32_t>(-14704)));',
      'if (++local_transfers < 2048u) { entry_id = 0u; goto LOCAL_DISPATCH; }'):
        if orig.count(a)!=1:raise ValueError(f'original decode semantics drift {a}')
    selected={table[w>>24] for pair in pairs for w in pair[:2]}
    assert all(strict(b[t]) for t in selected)
    # Original paths instrument the same stores as the candidate audit.
    for t in selected:
        a='L_'+t+':'+b[t];s=one(s,a,'L_'+t+':'+wrapped(b[t]))
    code=['L_088478C0:','    if(psp::v1181::enabled()){','      switch(v190_cache.value0){']
    for i,(w0,w1,n) in enumerate(pairs):
        code.append(f'      case 0x{w0:08X}u: {{')
        code.append(lower(w0,table[w0>>24],b[table[w0>>24]],0,i))
        code.append(f'V1181_PAIR_NEXT_{i}:')
        # Fetch exactly in original order, after prior handler effects.
        code.append('    v190_cache.value0=aot_mem.aot_load32(v190_cache.value1);')
        code.append(f'    if(v190_cache.value0!=0x{w1:08X}u){{ {mark("second_mismatch")} goto V1181_ORIGINAL_DECODE;}}')
        code.append(lower(w1,table[w1>>24],b[table[w1>>24]],1,i))
        code.append('      }')
    code.extend(['      default: break;','      }','    }','V1181_ORIGINAL_DECODE:',
                 '    psp::v1181::audit_decode(ctx,v190_cache.value0,v190_cache.value1);',
                 '    {','      const auto word157=v190_cache.value0;'])
    s=one(s,DECODE,'\n'.join(code))
    s=one(s,INC,INC+'\n#include "psp_vm_source_pair_v1181.hpp"')
    return s
def main():
    p=argparse.ArgumentParser();p.add_argument('unit',type=Path);p.add_argument('trace',type=Path);p.add_argument('plan',type=Path)
    p.add_argument('--boot',type=Path,required=True);p.add_argument('--out',type=Path,required=True);p.add_argument('--summary',type=Path,required=True)
    p.add_argument('--limit',type=int,default=16);p.add_argument('--min-edges',type=int,default=1000)
    a=p.parse_args();table=original_table(a.boot);b=blocks(a.unit);q,pairs=select(a.trace,a.plan,table,b,a.limit,a.min_edges)
    s=rewrite(a.unit.read_text(),table,b,pairs);a.out.write_text(s)
    # No original words/addresses in summary.
    report={'source_pair_count':len(pairs),'selected_opcodes':len({w>>24 for pair in pairs for w in pair[:2]}),
       'observed_edge_upper_bound':sum(x[2] for x in pairs),'total_vm_words':q[0],
       'generated_bytes':len(s),'note':'actual guarded second completions and original state/store/full replay fidelity required'}
    a.summary.write_text(json.dumps(report,indent=2));print(json.dumps(report,indent=2))
if __name__=='__main__':main()
