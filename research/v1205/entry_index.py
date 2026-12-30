"""Resolve exact ARM AOT direct-entry identities from the actual Ninja build
graph, not an old intermediate generated directory. Cross-check source
registration order, original case labels, merged wrapper offsets, unit
base/span, and local direct-entry IDs. Output remains owner-local.
"""
from pathlib import Path
import argparse,collections,json,re
BUILD=re.compile(r'^build CMakeFiles/psp_iso_launcher\.dir/\S*generated_unit_\d+\.o:\s+\S+\s+(\S+generated_unit_\d+\.cpp)',re.M)
REG=re.compile(r'runtime\.register_function\(0x([0-9A-Fa-f]+)u,\s*&recomp_unit_(\d+),')
UNIT=re.compile(r'runtime\.register_generated_unit\((\d+)u,\s*0x([0-9A-Fa-f]+)u,\s*(\d+)u,\s*&recomp_unit_(\d+),\s*&recomp_unit_(\d+)_entry\);')
CASES=re.compile(r'case (\d+)u: goto L_([0-9A-Fa-f]{8});')
def compiled_sources(arm):
 files=[Path(x)for x in BUILD.findall((arm/'build.ninja').read_text())]
 assert files and len(files)==len(set(files))
 assert all(p.is_file()for p in files)
 return files
def index(arm):
 files=compiled_sources(arm);out={};regpcs=set();fail=collections.Counter()
 for f in files:
  s=f.read_text();units={int(i):(int(base,16),int(span))for i,base,span,n,e in UNIT.findall(s)if int(i)==int(n)==int(e)}
  cases=collections.defaultdict(set)
  for i,pc in CASES.findall(s):cases[int(pc,16)].add(int(i))
  byunit=collections.defaultdict(list)
  for p,i in REG.findall(s):byunit[int(i)].append(int(p,16));regpcs.add(int(p,16))
  for unit,pcs in byunit.items():
   if unit not in units:
    fail['missing_unit_registration']+=len(pcs);continue
   base,span=units[unit];name=f'recomp_unit_{unit:04d}_entry'
   wrapper=re.search(r'void '+name+r'\(Runtime &rt, AllegrexContext &ctx, std::uint16_t direct_entry_id, GuestMemory::AotFastView &aot_mem_ref\) \{(.*?)\n\}',s,re.S)
   if not wrapper:
    fail['missing_entry_wrapper']+=len(pcs);continue
   body=wrapper[1]
   remap=re.search(r'remapped = direct_entry_id == 0u \? 0u : static_cast<std::uint16_t>\(direct_entry_id \+ (\d+)u\)',body)
   delta=int(remap[1])if remap else 0
   maximum=re.search(r'direct_entry_id > (\d+)u',body)
   if not remap and 'LOCAL_DISPATCH:' not in body:
    fail['unsupported_wrapper']+=len(pcs);continue
   for rank,pc in enumerate(pcs,1):
    k=cases.get(pc,set());want=rank+delta
    if len(k)!=1 or want not in k or not base<=pc<base+span or (maximum and rank>int(maximum[1])):
     fail['label_rank_or_range']+=1;continue
    if pc in out:raise ValueError('ambiguous original direct entry')
    out[pc]={'unit':unit,'entry':rank}
 return out,regpcs,dict(fail),len(files)
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('arm',type=Path);p.add_argument('--out',type=Path,required=True);a=p.parse_args()
 out,reg,fail,files=index(a.arm)
 report={'actual_compiled_sources':files,'actual_registered_original_pcs':len(reg),'exactly_resolved_direct_entries':len(out),'unresolved':fail,'note':'Actual compiled source identity only; runtime target/call proof still required.'}
 a.out.write_text(json.dumps({'summary':report,'private_entries':{f'{pc:08x}':v for pc,v in out.items()}},indent=2));print(json.dumps(report,indent=2))
