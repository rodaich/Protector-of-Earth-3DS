"""Direct native operand forwarding for two top original VM opcodes.
Exact owner-local generated source and original table are required. Preserve
original stack write, live table read, local transfer budget, full guest
register state, original branches and subsequent opcode fetch.

No global per-store monitor. Forward the packed word only within this
selected native path after the original ordinary-RAM store and table read.
Opcode 130 also requires its one intervening original data load to be
ordinary RAM (no observer). Every miss retains original handler.
"""
from __future__ import annotations
import argparse,hashlib,re,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'v1180'))
from plan_clusters import original_table,blocks
PIN='8403261103d886715ec7a4f5397a116b984e8ab46fbf9ecfb1587497750e4ac8'
INC='#include "psprecomp/runtime.hpp"'
ANCHOR='L_088478C0:\n    {\n      const auto word157=v190_cache.value0;'
def one(s,a,b):
    if s.count(a)!=1:raise ValueError(f'original anchor {a[:100]!r}: {s.count(a)}')
    return s.replace(a,b,1)
def mark(n):return f'psp::v1182::mark(&psp::v1182::Stats::{n});'
def rewrite(s,t,b):
    assert hashlib.sha256(s.encode()).hexdigest()==PIN
    assert t[66]=='088485EC' and t[130]=='08849BAC'
    ids={pc:int(i) for i,pc in re.findall(r'case (\d+)u: goto L_([0-9A-F]{8});',s)}
    assert all(t[k] in ids for k in (66,130))
    a66='    ctx.gpr[6] = (ctx.gpr[6] & 4095u);'
    a130='    ctx.gpr[22] = (ctx.gpr[22] + v190_cache.value0);'
    assert b[t[66]].count(a66)==1 and b[t[130]].count(a130)==1
    for a in ('aot_mem.aot_load16(ctx.gpr[29] + static_cast<std::uint32_t>(44))',
      'aot_mem.aot_load8(ctx.gpr[29] + static_cast<std::uint32_t>(45))',
      'goto L_08848778;', 'goto L_08848608;'):
        assert b[t[66]].count(a)==1
    for a in ('aot_mem.aot_load8(ctx.gpr[29] + static_cast<std::uint32_t>(46))',
      'aot_mem.aot_load8(ctx.gpr[29] + static_cast<std::uint32_t>(45))',
      'aot_mem.aot_load8(ctx.gpr[29] + static_cast<std::uint32_t>(44))',
      'aot_mem.aot_load32(ctx.gpr[19] + static_cast<std::uint32_t>(472))','goto L_08847920;'):
        assert b[t[130]].count(a)==1
    # Audit exact same original post-prefix observations in baseline/direct.
    for op,a in ((66,a66),(130,a130)):
        label='L_'+t[op]+':'
        ss=b[t[op]];s=one(s,label+ss,label+ss.replace(a,a+f'\n    psp::v1182::post<{op}u>(ctx,v190_cache.value0,v190_cache.value1);',1))
    code=f'''L_088478C0:
    if(psp::v1182::enabled()){{
        const auto packed1182=v190_cache.value0;
        const auto op1182=packed1182>>24u;
        if(op1182==66u||op1182==130u){{
            if(!aot_mem.v157_try_store32_main_ram(ctx.gpr[29]+44u,packed1182)){{
                {mark('stack_refused')}
                goto V1182_ORIGINAL_DECODE;
            }}
            psp::v1182::decode(ctx,v190_cache.value0,v190_cache.value1);
            const auto aa1182=(packed1182>>16u)&255u;
            const auto bb1182=(packed1182>>8u)&255u;
            const auto cc1182=packed1182&255u;
            ctx.gpr[17]=(aa1182<<2u)+ctx.gpr[23];
            ctx.gpr[18]=(bb1182<<2u)+ctx.gpr[21];
            v190_cache.value0=(cc1182<<2u)+ctx.gpr[22];
            v190_cache.value1+=4u;
            ctx.gpr[6]=1u;
            ctx.gpr[5]=op1182<<2u;
            ctx.gpr[1]=(2191u<<16u)+ctx.gpr[5];
            const auto table_addr1182=ctx.gpr[1]+static_cast<std::uint32_t>(-14704);
            std::uint32_t target1182=0u;
            const bool ordinary1182=aot_mem.v373_try_load32(table_addr1182,target1182);
            ctx.gpr[1]=ordinary1182?target1182:aot_mem.aot_load32(table_addr1182);
            jump_target=ctx.gpr[1];
            local_pc=jump_target;
            if(++local_transfers>=2048u){{{mark('budget_exit')}ctx.pc=jump_target;return;}}
            entry_id=0u;
            if(!ordinary1182){{{mark('slow_table')}goto LOCAL_DISPATCH;}}
            if(op1182==66u){{
                if(jump_target!=0x{t[66]}u){{{mark('target_mismatch')}goto LOCAL_DISPATCH;}}
                entry_id={ids[t[66]]}u;
                {mark('direct66')}
                ctx.gpr[6]=static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(packed1182&65535u)));
                v190_cache.value0=bb1182;
                v190_cache.value0=static_cast<std::uint32_t>(static_cast<std::int32_t>(v190_cache.value0)>>4u);
                ctx.gpr[5]=v190_cache.value0+static_cast<std::uint32_t>(-1);
                ctx.gpr[5]=ctx.gpr[5]<15u?1u:0u;
                const bool branch1182=ctx.gpr[5]==0u;
                ctx.gpr[6]&=4095u;
                psp::v1182::post<66u>(ctx,v190_cache.value0,v190_cache.value1);
                if(branch1182)goto L_08848778;
                goto L_08848608;
            }}
            if(jump_target!=0x{t[130]}u){{{mark('target_mismatch')}goto LOCAL_DISPATCH;}}
            entry_id={ids[t[130]]}u;
            std::uint32_t base1182=0u;
            if(!aot_mem.v373_try_load32(ctx.gpr[19]+472u,base1182)){{
                {mark('slow_base')}
                goto L_{t[130]};
            }}
            // This ordinary RAM read has no observer; the prior stack store
            // and dispatch table read were both ordinary RAM as well.
            {mark('direct130')}
            v190_cache.value0=aa1182;
            ctx.gpr[22]=base1182;
            v190_cache.value0<<=10u;
            ctx.gpr[5]=bb1182;
            ctx.gpr[23]=v190_cache.value0;
            v190_cache.value0=ctx.gpr[5]<<10u;
            ctx.gpr[5]=cc1182;
            ctx.gpr[21]=v190_cache.value0;
            v190_cache.value0=ctx.gpr[5]<<10u;
            ctx.gpr[23]+=ctx.gpr[22];
            ctx.gpr[21]+=ctx.gpr[22];
            ctx.gpr[22]+=v190_cache.value0;
            psp::v1182::post<130u>(ctx,v190_cache.value0,v190_cache.value1);
            goto L_08847920;
        }}
    }}
V1182_ORIGINAL_DECODE:
    psp::v1182::decode(ctx,v190_cache.value0,v190_cache.value1);
    {{
      const auto word157=v190_cache.value0;'''
    s=one(s,ANCHOR,code);s=one(s,INC,INC+'\n#include "psp_vm_hot_operand_v1182.hpp"')
    return s
def main():
    p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('output',type=Path);p.add_argument('--boot',type=Path,required=True);a=p.parse_args()
    text=rewrite(a.source.read_text(),original_table(a.boot),blocks(a.source));a.output.write_text(text)
    print('2 targeted exact original hot opcode prefixes; no original generated code distributed')
if __name__=='__main__':main()
