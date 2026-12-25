#!/usr/bin/env python3
"""Build an exact local texture bank from certified original source offsets.
Standard-library only, no external assets, no media included in builder.
"""
from pathlib import Path
import argparse,functools,hashlib,json,os,struct,sys,tempfile,zlib
HEADER=struct.Struct('<8sI');ENTRY=struct.Struct('<9QIIIII');MAX=128*1024*1024
def digest(data):return hashlib.sha256(data).hexdigest()
def source_blocks(path,decode_block,header_size):
 raw=path.read_bytes()
 if len(raw)<header_size or raw[:4]!=b'BIGB':raise ValueError('archive header')
 off=struct.unpack_from('<I',raw,4)[0]
 if off<header_size or off+16>len(raw):raise ValueError('archive offset')
 fs,rs,fc,rc=struct.unpack_from('<4I',raw,0x84);start=off+16;end=start+(fc or fs);rend=end+(rc or rs)
 ms,mu=struct.unpack_from('<II',raw,off+8);mstart=mu<<11
 if rend>len(raw) or mstart<rend or mstart+ms>len(raw):raise ValueError('archive bounds')
 fi,_=decode_block(raw[start:end],fc,fs,'file-info')
 return {'file_info':fi,'memory_stream':raw[mstart:mstart+ms],'archive':raw}
def offset(key,x,y):
 _,storage,_,sw,w,h,stride,*_=key;bpp=4 if storage==4 else 8;row=stride*bpp//8;xb=x*bpp//8
 return ((y//8)*(row//16)+xb//16)*128+(y%8)*16+xb%16 if sw else y*row+xb
def decode(key,raw,pal):
 _,storage,pf,sw,w,h,stride,mode,_=key
 if storage not in (4,5) or pf!=3 or not 1<=w<=512 or not 1<=h<=512 or not w<=stride<=65535:raise ValueError('descriptor')
 bpp=4 if storage==4 else 8;row=stride*bpp//8
 if sw and row%16:raise ValueError('swizzle')
 span=offset(key,w-1,h-1)+1
 if span!=len(raw) or not len(pal)%4==0:raise ValueError('source size')
 shift=(mode>>2)&31;mask=(mode>>8)&255;start=(mode>>16)&31
 lookup=[]
 for i in range(16 if bpp==4 else 256):
  j=(((i>>shift)&mask)|(start<<4))&255
  lookup.append(pal[j*4:j*4+4] if j*4+4<=len(pal) else None)
 # Fast immutable linear row extraction; use exact PSP swizzle for each row.
 out=bytearray()
 for y in range(h):
  n=(w*bpp+7)//8
  if sw:
   # Each 16-byte texture block is contiguous; byte coordinate converted to texel.
   step=8//bpp
   parts=[]
   for xb in range(0,n,16):
    pos=offset(key,xb*step,y);parts.append(raw[pos:pos+min(16,n-xb)])
   data=b''.join(parts)
  else:
   pos=offset(key,0,y);data=raw[pos:pos+n]
  if bpp==8:
   for v in data:
    px=lookup[v]
    if px is None:raise ValueError('palette range')
    out.extend(px)
  else:
   for v in data:
    p0=lookup[v&15];p1=lookup[v>>4]
    if p0 is None or p1 is None:raise ValueError('palette range')
    out.extend(p0);out.extend(p1)
 return bytes(out)
def swizzle_from_linear(key,linear):
 _,storage,_,sw,w,h,stride,*_=key;bpp=4 if storage==4 else 8;row=w*bpp//8
 if not sw or stride!=w or row%16 or h%8 or len(linear)!=row*h:raise ValueError('unsupported linear source')
 out=bytearray(len(linear))
 for y in range(h):
  for xb in range(0,row,16):
   at=offset(key,xb*(8//bpp),y);out[at:at+16]=linear[y*row+xb:y*row+xb+16]
 return bytes(out)
def build(resources,cert,out,decode_block,header_size,tile,valid,budget=MAX):
 if cert.get('schema')!=1 or cert.get('exact_source_and_live_decoded_rgba') is not True:raise ValueError('certificate')
 resources=resources.resolve()
 @functools.lru_cache(maxsize=3)
 def blocks(path):
  f=(resources/path).resolve()
  if not f.is_relative_to(resources) or not f.is_file():raise ValueError('source outside resources')
  return source_blocks(f,decode_block,header_size)
 def payload(loc,n):
  b=blocks(loc['path'])[loc['block']];off=loc['offset']
  if not 0<=off<=len(b)-n:raise ValueError('source offset')
  data=b[off:off+n]
  if 'source_sha256'in loc and digest(data)!=loc['source_sha256']:raise ValueError('source SHA')
  return data
 rows=[];seen=set();used=HEADER.size;rejected=0
 for t in cert['textures']:
  key=tuple(t['key'])
  if not valid(key) or key in seen:raise ValueError('key')
  seen.add(key)
  try:
   raw=payload(t['source'],t['raw_bytes'])
   if t['source']['layout']=='linear_from_swizzled':raw=swizzle_from_linear(key,raw)
   elif t['source']['layout']!='exact_raw':raise ValueError('layout')
   pal=payload(t['palette'],t['palette_bytes'])
   if digest(raw)!=t['raw_sha256'] or digest(pal)!=t['palette_sha256']:raise ValueError('raw/palette SHA')
   rgba=decode(key,raw,pal)
   if digest(rgba)!=t['rgba_sha256']:raise ValueError('decoded SHA')
   native=tile(key,rgba)
   if len(native)!=t['native_bytes'] or digest(native)!=t['native_sha256']:raise ValueError('native SHA')
   size=ENTRY.size+len(raw)+len(pal)+len(native)
   if used+size>budget:continue
   rows.append((key,raw,pal,native));used+=size
  except (ValueError,OSError,KeyError)as e:
   rejected+=1;print('Optional texture entry refused:',type(e).__name__,flush=True)
 if not rows:raise ValueError('no exact local textures')
 rows.sort(key=lambda r:r[0]);out.parent.mkdir(parents=True,exist_ok=True)
 fd,name=tempfile.mkstemp(dir=out.parent,prefix='local-tex-',suffix='.tmp');tmp=Path(name)
 try:
  with os.fdopen(fd,'wb')as f:
   f.write(HEADER.pack(b'P3TXEX01',len(rows)));off=HEADER.size+len(rows)*ENTRY.size
   for key,raw,pal,native in rows:
    f.write(ENTRY.pack(*key,off,len(raw),len(pal),len(native),zlib.crc32(native)&0xffffffff));off+=len(raw)+len(pal)+len(native)
   for _,raw,pal,native in rows:f.write(raw);f.write(pal);f.write(native)
  if tmp.stat().st_size!=used:raise ValueError('output size')
  tmp.replace(out)
 finally:tmp.unlink(missing_ok=True)
 return {'schema':1,'local_only':True,'entries':len(rows),'bytes':used,'rejected':rejected,'bank_sha256':digest(out.read_bytes())}
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('resources',type=Path);p.add_argument('certificate',type=Path);p.add_argument('output',type=Path);p.add_argument('--tools',type=Path,required=True);p.add_argument('--budget-mib',type=int,default=128);a=p.parse_args()
 sys.path.insert(0,str(a.tools.resolve()))
 from inspect_r4_archive import decode_block,HEADER_SIZE
 from psp_native_textures import tile,valid
 result=build(a.resources,json.loads(a.certificate.read_text()),a.output,decode_block,HEADER_SIZE,tile,valid,min(MAX,a.budget_mib*1024*1024));a.output.with_suffix('.json').write_text(json.dumps(result,indent=2));print(result)
