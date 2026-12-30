"""Independent owner-local texture identities from original BIGB descriptors.
No runtime capture or original asset data packaged in this program.
"""
from pathlib import Path
import argparse,struct,hashlib,json,collections,sys
MAGIC=b'\0\x38\x62\0';MASK=(1<<64)-1;PRIME=0x100000001b3
def blocks(path,decode_block):
 with path.open('rb')as f:
  header=f.read(0x198);assert len(header)==0x198 and header[:4]==b'BIGB'
  u=lambda off:struct.unpack_from('<I',header,off)[0]
  fs=u(0x8c)or u(0x84);rs=u(0x90)or u(0x88);off=u(4)
  assert off>=0x198 and fs<=256*1024*1024 and rs<=32*1024*1024 and off+16+fs+rs<=path.stat().st_size
  f.seek(off+16);fi,_=decode_block(f.read(fs),u(0x8c),u(0x84),'file-info')
  rel,_=decode_block(f.read(rs),u(0x90),u(0x88),'relocation')
  return fi,rel
def ge_hash(raw,words,mode=0xff03):
 h=0x9e3779b97f4a7c15^(len(raw)<<32)
 def mix(h,v):
  h=((h^v)*PRIME)&MASK;return h^(h>>29)
 i=0
 for (v,)in struct.iter_unpack('<Q',raw[:len(raw)&~7]):h=mix(h,v);i+=8
 for v in raw[i:]:h=mix(h,v)
 h=mix(h,mode)
 for v in words:h=mix(h,v)
 return h
def clut_hash(words):
 h=0x84222325cbf29ce4^len(words)
 for v in words:h=((h^v)*PRIME)&MASK
 return h
def candidates(path,fi,rel):
 assert len(rel)%4==0;words=struct.unpack('<'+'I'*(len(rel)//4),rel)
 refs={words[i+1]for i in range(len(words)-1)if words[i]==0x80000001}
 rows=[];reject=collections.Counter()
 for pos in sorted(refs):
  if pos+36>len(fi):reject['bounds']+=1;continue
  magic,w,h,u0,u1,pal,fmt,flags,raw=struct.unpack_from('<9I',fi,pos)
  if magic!=0x00623800:reject['magic']+=1;continue
  if w<8 or h<8 or w>512 or h>512 or w&(w-1)or h&(h-1)or fmt not in (4,5):reject['layout']+=1;continue
  nentries=16 if fmt==4 else 256;bpp=4 if fmt==4 else 8
  # Descriptor points to the PSP level-of-detail table, not pixel data.
  # First two words are original relative pixel pointer and buffer stride.
  if raw+8>len(fi):reject['mip_header']+=1;continue
  pixels,stride=struct.unpack_from('<2I',fi,raw)
  if stride<w or stride>65535 or pixels<raw+8:reject['mip_layout']+=1;continue
  row=stride*bpp//8;xb=(w-1)*bpp//8;y=h-1
  if row%16 or h%8:reject['swizzle']+=1;continue
  n=((y//8)*(row//16)+xb//16)*128+(y%8)*16+xb%16+1;pn=nentries*4
  if pixels+n>len(fi)or pal+pn>len(fi):reject['payload']+=1;continue
  pix=fi[pixels:pixels+n];palette=fi[pal:pal+pn];word=struct.unpack('<'+'I'*nentries,palette)
  key=[ge_hash(pix,word),fmt,3,1,w,h,stride,0xff03,clut_hash(word)]
  sha=hashlib.sha256(pix).hexdigest();rows.append({'key':key,'raw_bytes':n,'raw_sha256':sha,'palette_bytes':pn,'palette_sha256':hashlib.sha256(palette).hexdigest(),'source':{'path':'PSP_GAME/USRDIR/'+path.name,'offset':pixels,'block':'file_info','layout':'exact_raw','source_sha256':sha},'descriptor_offset':pos})
 return rows,reject
def main():
 p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('out',type=Path);p.add_argument('--tools',type=Path,required=True);p.add_argument('--group',action='append',default=[]);p.add_argument('--reference',type=Path);p.add_argument('--keep-all',action='store_true',help='Keep per-resource identity records, including exact duplicate textures.');a=p.parse_args();sys.path.insert(0,str(a.tools));from inspect_r4_archive import decode_block
 rows=[];err=[];reject=collections.Counter();visited=0
 for f in sorted(a.source.iterdir()):
  if f.suffix.lower()not in ('.r4m','.r4s')or a.group and not any(f.name.startswith(x)for x in a.group):continue
  try:fi,rel=blocks(f,decode_block);r,rej=candidates(f,fi,rel);rows+=r;reject.update(rej);visited+=1
  except (ValueError,AssertionError,OSError,struct.error)as e:err.append({'file':f.name,'error':str(e)})
 unique={tuple(x['key']):x for x in rows};out={'textures':rows if a.keep_all else list(unique.values()),'files':visited,'records':len(rows),'unique_keys':len(unique),'rejected':dict(reject),'errors':err}
 if a.reference:
  ref=json.loads(a.reference.read_text())['textures'];want={tuple(x['key']):x for x in ref if not a.group or any(Path(x['source']['path']).name.startswith(g)for g in a.group)}
  match=[x for k,x in want.items()if k in unique and x['raw_sha256']==unique[k]['raw_sha256']and x['palette_sha256']==unique[k]['palette_sha256']]
  out['reference_keys']=len(want);out['reference_exact']=len(match)
 a.out.parent.mkdir(parents=True,exist_ok=True);a.out.write_text(json.dumps(out,indent=2));print(json.dumps({k:v for k,v in out.items()if k!='textures'}))
if __name__=='__main__':main()
