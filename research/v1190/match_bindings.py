"""Match actual original streaming decompressor input/output SHA chunks to
owner-local R4S FileInfo only. Validate complete destination bases; correlate
with private source-provenance PC ranges and actual original entry PCs.
No original script/audio bytes emitted, no assumed guest allocation lifetime.
"""
from __future__ import annotations
import argparse,collections,csv,hashlib,json,struct,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'v1180'))
from inspect_stratwad import blocks,sha
from match_live_pc import parse_trace
def main():
 p=argparse.ArgumentParser();p.add_argument('decoder_trace',type=Path);p.add_argument('index',type=Path)
 p.add_argument('regions',type=Path);p.add_argument('entry',type=Path);p.add_argument('vmtrace',type=Path)
 p.add_argument('resources',type=Path);p.add_argument('--tools',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args()
 sys.path.insert(0,str(a.tools));from inspect_r4_archive import decode_block
 idx=[x for x in json.loads(a.index.read_text())['private_index']if x['status']=='structural_candidate']
 prefix=collections.defaultdict(list);cat={}
 for r in idx:
  path=a.resources/r['archive']
  with path.open('rb')as f:
   h=f.read(0x198);assert h[:4]==b'BIGB';off=struct.unpack_from('<I',h,4)[0]+16
   fl,_,fc,_=struct.unpack_from('<4I',h,0x84)
   if not fc:continue
   f.seek(off);pre=f.read(min(fc,16))
  cat[r['archive']]={'path':path,'off':off,'cin':fc,'cout':fl,'fi_sha':r['file_info_sha256'],'rel_sha':r['relocation_sha256']}
  prefix[sha(pre)].append(r['archive'])
 cache={}
 def data(name):
  if name not in cache:
   c=cat[name]
   with c['path'].open('rb')as f:f.seek(c['off']);compressed=f.read(c['cin'])
   fi,_,rel_sha=blocks(c['path'],decode_block)
   assert len(fi)==c['cout'] and sha(fi)==c['fi_sha'] and rel_sha==c['rel_sha']
   cache[name]=(compressed,fi)
  return cache[name]
 continuation=collections.defaultdict(set);complete=set();cnt=collections.Counter()
 for r in csv.DictReader(a.decoder_trace.open(),delimiter='\t'):
  cnt['decoder_rows']+=1;dst=int(r['dst'],16)&0x1fffffff;cons=int(r['consumed']);prod=int(r['produced']);frame=int(r['frame'])
  assert cons>0 and prod>0
  candidates={(name,0,0,dst) for name in prefix.get(r['prefix_sha'],())}|continuation.pop(dst,set())
  hits=[]
  for name,ci,co,base in candidates:
   c=cat[name]
   if ci+cons>c['cin'] or co+prod>c['cout'] or dst!=base+co:continue
   d,fi=data(name)
   if sha(d[ci:ci+cons])!=r['input_sha'] or sha(fi[co:co+prod])!=r['output_sha']:continue
   hits.append((name,ci,co,base));ci+=cons;co+=prod
   if co==c['cout']:complete.add((name,base,frame,c['fi_sha']))
   elif ci<c['cin']:continuation[dst+prod].add((name,ci,co,base))
  if hits:
   cnt['matched_r4s_fileinfo_rows']+=1;cnt['matched_input_bytes']+=cons;cnt['matched_output_bytes']+=prod
   if len(hits)>1:cnt['ambiguous_rows']+=1
  else:cnt['other_or_unmatched_rows']+=1
  if len(continuation)>4096:raise ValueError('unbounded continuation table')
 exact={(name,base)for name,base,frame,fi in complete if frame<=12960}
 _,rows= parse_trace(a.vmtrace)
 stable={pc:v for pc,v in rows.items() if not v[2]}
 rs=json.loads(a.regions.read_text())['private_regions'];covered=set();matched_streams=set()
 for r in rs:
  name=r['archive'];s,e,off=r['guest_start'],r['guest_end_exclusive'],r['file_info_offset'];base=(s&0x1fffffff)-off
  if (name,base) not in exact:continue
  matched_streams.add((name,base));covered.update(range(s,e,4))
 assert covered<=set(stable)
 ent=json.loads(a.entry.read_text())['private_entry_matches'];entry_match=set()
 for key,locations in ent.items():
  pc=int(key,16)
  for name,record_start,relative,digest in locations:
   base=(pc&0x1fffffff)-(record_start+relative)
   if (name,base)in exact:entry_match.add(pc)
 summary={'diagnostic_only':True,**dict(cnt),'compressed_r4s_fileinfo_candidates':len(cat),'completed_matched_stream_candidates':len(complete),
  'complete_before_combat_archive_base_candidates':len(exact),'exact_live_source_region_base_matches':len(matched_streams),
  'matched_live_guest_pcs':len(covered),'matched_live_visits':sum(stable[x][1]for x in covered),
  'exact_entry_pc_binding_matches':len(entry_match),
  'note':'Matching complete decoder output base and source-provenance addresses supports load-time binding; allocator lifetime/relocation after decode still requires exact original memory/code guards. No runtime binding or FPS claim.'}
 a.out.write_text(json.dumps({'summary':summary,'private_complete_streams':[{'archive':n,'base':b,'frame':f,'file_info_sha256':h}for n,b,f,h in sorted(complete)],
  'private_matched_archive_bases':sorted(matched_streams),'private_mapped_entry_pcs':sorted(entry_match)},indent=2));print(json.dumps(summary,indent=2))
if __name__=='__main__':main()
