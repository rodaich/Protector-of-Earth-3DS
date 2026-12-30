"""Generate private bounded open-addressed lookup tables for already
validated exact original native block metadata. Only pages with compiled
entry offsets need runtime lookup; no original script bytes emitted.
"""
import argparse,collections,json,re
from pathlib import Path
MASK=(1<<32)-1
def h(off,seed):
 x=(off>>2)^seed;x^=x>>16;x=(x*0x7feb352d)&MASK;x^=x>>15;x=(x*0x846ca68b)&MASK;x^=x>>16;return x
def build(rows):
 cap=1
 while cap<max(4,len(rows)*2):cap*=2
 while cap<=max(16,len(rows)*16):
  for seed in range(4096):
   slots=[(0,0)]*cap;worst=0
   for off,id in rows:
    at=h(off,seed)&(cap-1)
    for probe in range(1,5):
     if not slots[at][1]:
      slots[at]=(off,id);worst=max(worst,probe);break
     at=(at+1)&(cap-1)
    else:break
   else:return seed,worst,slots
  cap*=2
 raise ValueError('unable to create bounded lookup')
def parse(s):
 arrays=[]
 for i,content in re.findall(r'inline constexpr psp::v1193::Block blocks(\d+)\[\]=\{(.*?)\};',s,re.S):
  assert int(i)==len(arrays)
  rows=[(int(x),int(y))for x,y in re.findall(r'\{(\d+)u,(\d+)u\}',content)]
  assert rows and all(a[0]<b[0]for a,b in zip(rows,rows[1:]))
  arrays.append(rows)
 descriptors=[]
 for key,fi,off,n,i,count in re.findall(r'\{\{([^}]+)\},\{(\d+)u,(\d+)u,(\d+)u,blocks(\d+),(\d+)u\}\},',s):
  assert int(i)==len(descriptors) and int(count)==len(arrays[int(i)])
  assert len(key.split(','))==32
  descriptors.append((key,int(fi),int(off),int(n),int(i),int(count)))
 assert arrays and len(arrays)==len(descriptors)
 return arrays,descriptors
def main():
 p=argparse.ArgumentParser();p.add_argument('header',type=Path);p.add_argument('--out',type=Path,required=True);p.add_argument('--summary',type=Path,required=True);a=p.parse_args()
 arrays,descs=parse(a.header.read_text());maps=[build(rows)for rows in arrays]
 lines=['#pragma once','#include "psp_script_binding_v1195.hpp"','#include <array>','namespace psp::v1195 {','struct Descriptor{std::array<std::uint8_t,32> identity; psp::v1193::Archive archive;};']
 for i,rows in enumerate(arrays):
  lines.append(f'inline constexpr psp::v1193::Block blocks{i}[]={{'+','.join('{'+str(x)+'u,'+str(y)+'u}'for x,y in rows)+'};')
  seed,worst,slots=maps[i]
  lines.append(f'inline constexpr psp::v1193::HashSlot hash{i}[]={{'+','.join('{'+str(x)+'u,'+str(y)+'u}'for x,y in slots)+'};')
 lines.append('inline constexpr Descriptor descriptors[]={')
 for key,fi,off,n,i,count in descs:
  seed,worst,slots=maps[i]
  lines.append('{{'+key+'},{'+f'{fi}u,{off}u,{n}u,blocks{i},{count}u,hash{i},{len(slots)}u,{seed}u,{worst}u'+'}},')
 lines.extend(['};','inline constexpr unsigned descriptor_count=sizeof(descriptors)/sizeof(descriptors[0]);','}'])
 a.out.write_text('\n'.join(lines)+'\n')
 # Verify all entries and exact maximum hit probes; negative keys never
 # return a false ID because the runtime compares the full source offset.
 hist=collections.Counter()
 for rows,(seed,worst,slots) in zip(arrays,maps):
  for off,id in rows:
   at=h(off,seed)&(len(slots)-1)
   for n in range(1,worst+1):
    if slots[at][0]==off and slots[at][1]==id:hist[n]+=1;break
    at=(at+1)&(len(slots)-1)
   else:raise AssertionError('generated hash cannot find original entry')
 result={'archive_maps':len(arrays),'block_offsets':sum(map(len,arrays)),'hash_slots':sum(len(v[2])for v in maps),
  'hash_bytes':8*sum(len(v[2])for v in maps),'live_hit_probe_histogram':dict(hist),
  'worst_hit_probes':max(v[1]for v in maps),'note':'Actual static metadata lookup bounds; no runtime FPS claim'}
 a.summary.write_text(json.dumps(result,indent=2));print(json.dumps(result,indent=2))
if __name__=='__main__':main()
