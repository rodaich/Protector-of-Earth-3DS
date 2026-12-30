"""Trace-backed owner-local VM external call operand provenance. Read only
original FileInfo/relocation blocks from the five independently matched
loaded-base mappings; verify actual opcode word and classify raw operand
against registered original AOT entry addresses. Do not assume raw
operand equals relocated live target; runtime target census is required.
"""
from pathlib import Path
import argparse,collections,json,re,sys
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'v1180'))
from match_live_pc import parse_trace
from inspect_stratwad import blocks,sha,u32,aligned_inside
def main():
 p=argparse.ArgumentParser();p.add_argument('trace',type=Path);p.add_argument('regions',type=Path);p.add_argument('binding',type=Path);p.add_argument('records',type=Path);p.add_argument('resources',type=Path)
 p.add_argument('--tools',type=Path,required=True);p.add_argument('--generated',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args()
 sys.path.insert(0,str(a.tools));from inspect_r4_archive import decode_block
 q,trace=parse_trace(a.trace);live={pc:r for pc,r in trace.items()if not r[2] and r[0]>>24==129}
 bound=json.loads(a.binding.read_text())['private_matched_archive_bases'];bound={(n,b)for n,b in bound}
 region=json.loads(a.regions.read_text())['private_regions'];rec={v['archive']:v for v in json.loads(a.records.read_text())['private_records']}
 reg=set()
 for file in a.generated.glob('generated_unit_*.cpp'):
  reg.update(int(x,16)for x in re.findall(r'runtime\.register_function\(0x([0-9A-Fa-f]+)u,',file.read_text()))
 assert reg
 cache={};seen={};c=collections.Counter()
 for r in region:
  n,s,e,off=r['archive'],r['guest_start'],r['guest_end_exclusive'],r['file_info_offset'];base=(s&0x1fffffff)-off
  if(n,base)not in bound:continue
  if n not in cache:
   fi,rel,rsha=blocks(a.resources/n,decode_block);assert sha(fi)==rec[n]['file_info_sha256']
   cache[n]=(fi,{x for x in rel if aligned_inside(x,len(fi)-3)})
  fi,sites=cache[n]
  for pc in range(s,e,4):
   if pc not in live:continue
   src=off+pc-s
   if not any(z['start']<=src<src+8<=z['end_exclusive'] and not z['overlaps_other_candidate'] for z in rec[n]['records']):continue
   assert u32(fi,src)==live[pc][0]
   operand=u32(fi,src+4);reloc=src+4 in sites
   kind='registered_guest_entry' if operand in reg else 'reloc_source_offset' if reloc and operand<len(fi) else 'zero' if not operand else 'other_raw'
   key=(pc,n,base)
   seen[key]={'guest_pc':pc,'archive':n,'base':base,'operand_source_offset':src+4,'raw_operand':operand,'relocation_site':reloc,'classification':kind,'observed_visits':live[pc][1]}
 bypc=collections.defaultdict(list)
 for r in seen.values():bypc[r['guest_pc']].append(r)
 conflicts=0
 for pc,rs in bypc.items():
  k={(r['raw_operand'],r['relocation_site'],r['classification'])for r in rs}
  if len(k)!=1:conflicts+=1;continue
  c[rs[0]['classification']]+=live[pc][1]
 summary={'diagnostic_only':True,'original_op129_pcs':len(live),'original_op129_visits':sum(r[1]for r in live.values()),'matched_source_operand_pcs':len(bypc),'matched_source_operand_visits':sum(live[pc][1]for pc in bypc),'unique_registered_aot_entries':len(reg),'conflicting_source_pc_candidates':conflicts,'observed_visits_by_raw_operand_class':dict(c),'note':'Raw source operand provenance only; actual relocated live target and returning original call still need runtime proof.'}
 a.out.write_text(json.dumps({'summary':summary,'private_operands':list(seen.values())},indent=2));print(json.dumps(summary,indent=2))
if __name__=='__main__':main()
