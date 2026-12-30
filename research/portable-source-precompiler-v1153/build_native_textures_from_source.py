"""Original-source PCP/PICA texture builder. No captured pixels are needed.
The optional reference file is used only to verify reconstructed hashes.
"""
from pathlib import Path
import argparse,struct,hashlib,json,sys,zlib,os,tempfile
ENTRY=struct.Struct('<9Q5I')
def decode_source(k,raw,palette):
 fmt,w,h,stride=k[1],k[4],k[5],k[6]
 assert fmt in (4,5) and k[2:4]==[3,1] and k[7]==0xff03
 bpp=4 if fmt==4 else 8;row=stride*bpp//8;pw=w*bpp//8
 assert row%16==0 and h%8==0 and len(palette)==(64 if fmt==4 else 1024)
 entries=[palette[i:i+4]for i in range(0,len(palette),4)];out=bytearray(w*h*4)
 for y in range(h):
  line=bytearray(pw)
  for x in range(0,pw,16):
   at=((y//8)*(row//16)+x//16)*128+(y%8)*16+x%16
   n=min(16,pw-x);line[x:x+n]=raw[at:at+n]
  q=y*w*4
  if fmt==5:out[q:q+w*4]=b''.join(entries[x]for x in line)
  else:out[q:q+w*4]=b''.join(entries[x&15]+entries[x>>4]for x in line)
 return bytes(out)
def build(manifest,src,out,decoder,tile,reference=None,only_reference=False,budget=128<<20):
 rows=json.loads(manifest.read_text())['textures'];refs={}
 if reference:refs={tuple(x['key']):x for x in json.loads(reference.read_text())['textures']}
 seen=set();items=[];attested=0;cache={};total=12
 for r in sorted(rows,key=lambda x:(x['source']['path'],x['descriptor_offset'])):
  k=tuple(r['key'])
  if k in seen or only_reference and k not in refs:continue
  name=Path(r['source']['path']).name
  if name not in cache:cache.clear();cache[name]=decoder(src/name)[0]
  fi=cache[name];q=struct.unpack_from('<9I',fi,r['descriptor_offset']);off=r['source']['offset'];n=r['raw_bytes'];pal=q[5];pn=r['palette_bytes']
  raw=fi[off:off+n];palette=fi[pal:pal+pn]
  assert len(raw)==n and len(palette)==pn and hashlib.sha256(raw).hexdigest()==r['raw_sha256'] and hashlib.sha256(palette).hexdigest()==r['palette_sha256']
  rgba=decode_source(list(k),raw,palette);native=tile(k,rgba)
  if k in refs:
   ref=refs[k];assert hashlib.sha256(rgba).hexdigest()==ref['rgba_sha256'] and hashlib.sha256(native).hexdigest()==ref['native_sha256'];attested+=1
  if total+ENTRY.size+n+pn+len(native)>budget or len(items)>=2048:continue
  items.append((k,raw,palette,native));seen.add(k);total+=ENTRY.size+n+pn+len(native)
 assert items;out.parent.mkdir(parents=True,exist_ok=True)
 items.sort(key=lambda x:x[0]);offset=12+len(items)*ENTRY.size
 with tempfile.NamedTemporaryFile(dir=out.parent,delete=False)as f:
  tmp=Path(f.name);f.write(b'P3TXEX01'+struct.pack('<I',len(items)))
  for k,r,p,n in items:f.write(ENTRY.pack(*k,offset,len(r),len(p),len(n),zlib.crc32(n)&0xffffffff));offset+=len(r)+len(p)+len(n)
  for k,r,p,n in items:f.write(r);f.write(p);f.write(n)
 os.replace(tmp,out);assert out.stat().st_size==offset
 return {'entries':len(items),'native_bytes':sum(len(x[3])for x in items),'bank_bytes':offset,'exact_reference_matches':attested,'sha256':hashlib.sha256(out.read_bytes()).hexdigest()}
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('manifest',type=Path);p.add_argument('source',type=Path);p.add_argument('output',type=Path);p.add_argument('--tools',type=Path,required=True);p.add_argument('--discovery-tools',type=Path,required=True);p.add_argument('--reference',type=Path);p.add_argument('--only-reference',action='store_true');p.add_argument('--budget',type=int,default=128<<20);p.add_argument('--shards',action='store_true',help='Create four runtime-compatible exact texture banks in the output directory.');a=p.parse_args();sys.path[:0]=[str(a.tools),str(a.discovery_tools)];from inspect_r4_archive import decode_block;from discover_raw_textures import blocks;from psp_native_textures import tile
 if not a.shards:
  print(json.dumps(build(a.manifest,a.source,a.output,lambda p:blocks(p,decode_block),tile,a.reference,a.only_reference,a.budget),indent=2))
 else:
  rows=json.loads(a.manifest.read_text())['textures'];a.output.mkdir(parents=True,exist_ok=True);results=[]
  with tempfile.TemporaryDirectory()as temp:
   for i in range(4):
    entries=[r for r in rows if r['key'][0]>>62==i]
    if not entries:continue
    manifest=Path(temp)/f'{i}.json';manifest.write_text(json.dumps({'textures':entries}))
    result=build(manifest,a.source,a.output/f'native-textures-exact-v1072-{i}.bin',lambda p:blocks(p,decode_block),tile,a.reference,a.only_reference,a.budget)
    result['shard']=i;results.append(result)
  print(json.dumps({'shards':results,'entries':sum(x['entries']for x in results),'native_bytes':sum(x['native_bytes']for x in results),'bank_bytes':sum(x['bank_bytes']for x in results)},indent=2))
