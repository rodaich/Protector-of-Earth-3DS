"""Owner-local compressed FileInfo identity catalog for future load-time
binding of verified native script records. Reads ONLY original compressed
R4S FileInfo blocks, not memory/audio streams. Prefix, input and output
hashes are generated privately at builder time; public code contains none.
"""
import argparse,collections,hashlib,json,struct,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'v1195'))
from hash_maps import parse
def digest(b):return hashlib.sha256(b).digest()
def main():
 p=argparse.ArgumentParser();p.add_argument('map_header',type=Path);p.add_argument('index',type=Path);p.add_argument('resources',type=Path)
 p.add_argument('--tools',type=Path,required=True);p.add_argument('--out',type=Path,required=True);p.add_argument('--summary',type=Path,required=True);a=p.parse_args()
 sys.path.insert(0,str(a.tools));from inspect_r4_archive import decode_block
 _,descs=parse(a.map_header.read_text());keys={}
 for key,fi,off,n,i,count in descs:
  k=bytes(int(v.strip().removesuffix('u'),16)for v in key.split(','));assert len(k)==32
  keys[k.hex()]=(i,fi)
 idx=json.loads(a.index.read_text())['private_index'];entries={};groups=collections.Counter();skipped=0
 for ar in idx:
  key=ar.get('file_info_sha256')
  if key not in keys:continue
  di,expected=keys[key];path=a.resources/ar['archive']
  with path.open('rb')as f:
   h=f.read(0x198);assert h[:4]==b'BIGB';off=struct.unpack_from('<I',h,4)[0]+16
   fl,_,fc,_=struct.unpack_from('<4I',h,0x84)
   if not fc:skipped+=1;continue
   f.seek(off);compressed=f.read(fc)
  fi,stats=decode_block(compressed,fc,fl,'FileInfo')
  assert len(fi)==expected and digest(fi).hex()==key
  used=stats['consumed_bytes'];assert 0<used<=fc
  prefix=compressed[:min(64,used)];ih=digest(compressed[:used]);oh=digest(fi)
  eid=(prefix,used,fl,ih,oh,di)
  if eid not in entries:entries[eid]=ar['archive']
  groups[prefix]+=1
 lines=['#pragma once','#include <array>','#include <cstdint>','namespace psp::v1196 {',
 'struct LoadIdentity {std::uint32_t descriptor,prefix_size,input_bytes,output_bytes; std::array<std::uint8_t,64> prefix; std::array<std::uint8_t,32> input_sha,output_sha;};',
 'inline constexpr LoadIdentity identities[]={']
 for prefix,used,fl,ih,oh,di in sorted(entries):
  def array(b,n=32):return '{'+','.join(f'0x{x:02x}u'for x in b.ljust(n,b'\0'))+'}'
  lines.append('{'+f'{di}u,{len(prefix)}u,{used}u,{fl}u,'+array(prefix,64)+','+array(ih)+','+array(oh)+'},')
 lines+=['};','inline constexpr unsigned identity_count=sizeof(identities)/sizeof(identities[0]);','}']
 assert entries
 a.out.write_text('\n'.join(lines)+'\n')
 summary={'catalog_entries':len(entries),'unique_prefixes':len({x[0]for x in entries}),'max_prefix_candidates':max(collections.Counter(x[0]for x in entries).values()),
  'mapped_archive_descriptors':len({x[5]for x in entries}),'raw_fileinfo_archives_skipped':skipped,
  'input_bytes':sum(x[1]for x in entries),'output_bytes':sum(x[2]for x in entries),
  'note':'Private compile-time compressed FileInfo identity catalog. Native runtime loading and source destination binding still unverified.'}
 a.summary.write_text(json.dumps(summary,indent=2));print(json.dumps(summary,indent=2))
if __name__=='__main__':main()
