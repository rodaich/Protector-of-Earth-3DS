"""Builder-side native block metadata map (no generated original body in
source repository). Select bounded hot exact source-record block plans,
re-read the user's actual original FileInfo, validate every word/hash and
reject any relocation site at a specialized instruction word; original multiword operands remain live. Emit private
archive hash/offset -> block-ID tables for future verified loader binding.
"""
from __future__ import annotations
import argparse,collections,hashlib,json,struct,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'v1180'))
from inspect_stratwad import blocks,sha,aligned_inside
def main():
 p=argparse.ArgumentParser();p.add_argument('plan',type=Path);p.add_argument('index',type=Path);p.add_argument('records',type=Path)
 p.add_argument('resources',type=Path);p.add_argument('--tools',type=Path,required=True);p.add_argument('--header',type=Path,required=True)
 p.add_argument('--out',type=Path,required=True);p.add_argument('--limit',type=int,default=256);p.add_argument('--word-budget',type=int,default=1024)
 a=p.parse_args();sys.path.insert(0,str(a.tools));from inspect_r4_archive import decode_block
 plan=json.loads(a.plan.read_text());native=plan['private_blocks']
 ranked=sorted(native.items(),key=lambda kv:(kv[1]['observed_saved_dispatch_upper']/kv[1]['instructions'],kv[1]['observed_saved_dispatch_upper']),reverse=True)
 selected={};budget=0
 for key,d in ranked:
  if len(selected)>=a.limit:break
  if budget+d['instructions']>a.word_budget:continue
  if not d['observed_saved_dispatch_upper']:continue
  steps=[(int(v['offset']),int(v['word'],16),int(v['width']))for v in d['steps_private']]
  assert len(steps)==d['instructions']>=2 and steps[0][0]==0 and all(width in (1,2,3)for _,_,width in steps[:-1]) and steps[-1][2] in (0,1,2,3)
  assert all(a[0]+4*a[2]==b[0]for a,b in zip(steps,steps[1:]))
  assert steps[-1][0]+4*max(1,steps[-1][2])==d['source_span_bytes']
  data=b''.join(struct.pack('<III',*v)for v in steps)
  assert sha(data)==key
  selected[key]={'id':len(selected)+1,'steps':steps,'span':d['source_span_bytes'],'score':d['observed_saved_dispatch_upper'],'words':d['instructions']}
  budget+=d['instructions']
 assert selected
 aridx={d['archive']:d for d in json.loads(a.index.read_text())['private_index'] if d['status']=='structural_candidate'}
 recidx={r['archive']:{x['start']:x for x in r['records'] if not x['overlaps_other_candidate']}for r in json.loads(a.records.read_text())['private_records']}
 by_archive=collections.defaultdict(list)
 for row in plan['private_bindings']:
  if row['native_block_key'] in selected:by_archive[row['archive']].append(row)
 tables={};details=[];stats=collections.Counter()
 for name,bindings in sorted(by_archive.items()):
  ar=aridx[name];fi,rel,rsha=blocks(a.resources/name,decode_block)
  assert sha(fi)==ar['file_info_sha256'] and rsha==ar['relocation_sha256']
  primary=ar['ranges'][0];rec=recidx[name];entries={}
  # Ordinary aligned relocation offsets plus conservative special-tag argument
  # rejection. Never emit source instructions whose actual words may relocate.
  reloc_sites={v for v in rel if aligned_inside(v,len(fi)-3)}
  for row in bindings:
   rr=rec[row['record_start']];assert rr['raw_record_sha256']==row['record_sha256']
   s=rr['start'];e=rr['end_exclusive'];assert sha(fi[s:e])==rr['raw_record_sha256']
   off=s+row['entry_offset_in_record'];d=selected[row['native_block_key']]
   if not s<=off<off+d['span']<=e:raise ValueError('candidate block outside validated record')
   assert all(struct.unpack_from('<I',fi,off+step)[0]==word for step,word,width in d['steps']),'original source instruction drift'
   # Never specialize relocated instruction words. Operand bytes are
   # not constants in native code; they remain original live reads.
   if any(off+step in reloc_sites for step,word,width in d['steps']):
    stats['relocation_site_refused']+=1;continue
   stats['live_operand_words']+=sum(max(0,width-1) for step,word,width in d['steps'])
   if d['steps'][-1][2]==0:stats['terminal_dispatch_bindings']+=1
   if off not in entries or d['score']>entries[off]['score']:entries[off]=d
  if not entries:continue
  key=ar['file_info_sha256'];v={'file_info_bytes':len(fi),'primary_offset':primary['offset'],'primary_bytes':primary['bytes'],
    'entries':tuple((off,d['id'])for off,d in sorted(entries.items()))}
  if key in tables:
   old=tables[key]
   assert all(old[x]==v[x] for x in ('file_info_bytes','primary_offset','primary_bytes'))
   score={x['id']:x['score'] for x in selected.values()}
   merged=dict(old['entries'])
   for off,id in v['entries']:
    if off not in merged or score[id]>score[merged[off]]:merged[off]=id
   old['entries']=tuple(sorted(merged.items()))
  else:tables[key]=v
  details.append({'archive':name,'file_info_sha256':key,'mapped_offsets':len(entries)})
  stats['archive_instances']+=1
 # Header only contains private source metadata. Original packed instruction
 # words stay in separate private compiler input and are reconstructed from
 # owner bytes at every build.
 assert tables,'no original source bindings survived exact relocation guard'
 lines=['#pragma once','#include "psp_script_binding_v1193.hpp"','#include <array>','namespace psp::v1194 {',
 'struct Descriptor{std::array<std::uint8_t,32> identity; psp::v1193::Archive archive;};']
 for i,(key,t) in enumerate(sorted(tables.items())):
  lines.append(f'inline constexpr psp::v1193::Block blocks{i}[]={{'+','.join('{'+str(off)+'u,'+str(id)+'u}'for off,id in t['entries'])+'};')
 lines.append('inline constexpr Descriptor descriptors[]={')
 for i,(key,t) in enumerate(sorted(tables.items())):
  h=','.join('0x'+key[j:j+2]+'u' for j in range(0,64,2))
  lines.append('{{'+h+'},{'+f"{t['file_info_bytes']}u,{t['primary_offset']}u,{t['primary_bytes']}u,blocks{i},{len(t['entries'])}u"+'}},')
 lines.extend(['};','inline constexpr unsigned descriptor_count=sizeof(descriptors)/sizeof(descriptors[0]);','}'])
 a.header.write_text('\n'.join(lines)+'\n')
 used={id for t in tables.values()for _,id in t['entries']}
 report={'diagnostic_only':True,'native_word_sequences_selected':len(selected),'native_word_sequences_mapped':len(used),'selected_instruction_word_budget':budget,
  'unique_fileinfo_archive_maps':len(tables),'mapped_offsets':sum(len(t['entries'])for t in tables.values()),**dict(stats),
  'note':'Exact original source instruction validation and bounded multiword metadata mapping, with operands left live; no native executable block body or runtime binding verified yet.'}
 a.out.write_text(json.dumps({'summary':report,'private_archive_maps':details,'private_native_ids':{key:d['id']for key,d in selected.items()}},indent=2))
 print(json.dumps(report,indent=2))
if __name__=='__main__':main()
