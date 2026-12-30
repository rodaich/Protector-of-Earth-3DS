"""Owner-local PC builder for exact source-backed PICA-ready raw geometry.
Only source bytes from the player's local R4M are used. Diagnostic capture is
an identity manifest, not an asset input. Unknown layouts are rejected."""
from __future__ import annotations
import argparse,hashlib,json,struct,sys,os,tempfile,math
from pathlib import Path
MAGIC=b'P3MESH32'; HEADER=struct.Struct('<8s64sII'); REC=struct.Struct('<12I2Q'); ATTR=struct.Struct('<5I'); MAX_BANK=2*1024*1024

def layout(vt):
 fmt={'uv':vt&3,'color':(vt>>2)&7,'normal':(vt>>5)&3,'pos':(vt>>7)&3,'weight':(vt>>9)&3,'index':(vt>>11)&3};weights=((vt>>14)&7)+1 if fmt['weight']else 0;morphs=((vt>>18)&7)+1;through=bool(vt&(1<<23));off=0;alignment=1;offsets={}
 widths=(0,1,2,4)
 for name,n in [('weight',weights),('uv',2),('color',1),('normal',3),('pos',3)]:
  w=(4 if fmt[name]==7 else 2 if fmt[name]>=4 else 0)if name=='color'else widths[fmt[name]]
  if w:off=(off+w-1)&~(w-1);alignment=max(alignment,w)
  offsets[name]=off;off+=n*w
 return fmt,offsets,(off+alignment-1)&~(alignment-1),weights,morphs,through

def plan(vt,stride):
 f,o,size,w,m,t=layout(vt)
 if t or m!=1 or not f['pos'] or f['color']>=4 and f['color']!=7 or w not in (0,4,8) or size!=stride or not 0<size<=255:return None
 # PICA native shader attribute mapping (same public PSP layout rules as runtime).
 out=[];at=0
 def add(reg,off,n,fmt,scale):
  nonlocal at
  width=2 if fmt in (2,4) else 4 if fmt==3 else 1;at=(at+width-1)&~(width-1)
  if at!=off or off+n*width>size or len(out)>=6:raise ValueError('attribute offset mismatch')
  out.append((reg,off,n,fmt,struct.unpack('<I',struct.pack('<f',scale))[0]));at+=n*width
 def unsigned(reg,off,n,x):add(reg,off,n,(1,4,3)[x-1],(1/128,1/32768,1)[x-1])
 def signed(reg,off,n,x):add(reg,off,n,(0,2,3)[x-1],(1/128,1/32768,1)[x-1])
 try:
  if w:
   unsigned(4,o['weight'],4,f['weight'])
   if w==8:unsigned(5,o['weight']+4*(1,2,4)[f['weight']-1],4,f['weight'])
  if f['uv']:unsigned(2,o['uv'],2,f['uv'])
  if f['color']==7:add(3,o['color'],4,1,1)
  if f['normal']:signed(1,o['normal'],3,f['normal'])
  signed(0,o['pos'],3,f['pos'])
 except ValueError:return None
 return out if at<=size else None

def triangles(prim,seq):
 out=[];n=len(seq)
 if prim==3:
  for j in range(0,n-2,3):out.extend(seq[j:j+3])
 elif prim==4:
  for j in range(n-2):out.extend((seq[j+1],seq[j],seq[j+2])if j&1 else(seq[j],seq[j+1],seq[j+2]))
 elif prim==5:
  for j in range(1,n-1):out.extend((seq[0],seq[j],seq[j+1]))
 return out

def fnv(*seqs):
 h=1469598103934665603
 for seq in seqs:
  for x in seq:h=((h^x)*1099511628211)&0xffffffffffffffff
 return h

def build(manifest,source_dir,decode_sections,boot,output,budget=MAX_BANK,include_keys=False):
 assert len(boot)==64 and all(c in '0123456789abcdef'for c in boot) and HEADER.size<budget<=MAX_BANK
 cache={} # one source archive resident at once
 def load(ref):
  name=ref['file'];assert Path(name).name==name and name.lower().endswith('.r4m')
  if name not in cache:cache.clear();cache[name]=dict(decode_sections(source_dir/name))
  data=cache[name][ref['section']];assert hashlib.sha256(data).hexdigest()==ref['section_sha256'];i=ref['offset'];n=ref['bytes'];assert 0<=i and i+n<=len(data);b=data[i:i+n];assert hashlib.sha256(b).hexdigest()==ref['sha256'];return b
 items=[];skipped=0
 for r in sorted(manifest['records'],key=lambda r:-r['observations']*r['vertices']):
  if not r['vertex_match'] or r['isize'] and not r['index_match']:skipped+=1;continue
  vt,stride,n,count,prim,lo,isize,weights,morphs=[r[k]for k in ('vt','stride','vertices','count','prim','lo','isize','weights','morphs')]
  attrs=plan(vt,stride);f,_,_,w,m,t=layout(vt)
  if attrs is None or not 3<=n<=65535 or not 3<=count<=65535 or m!=morphs or w!=weights or isize not in (0,1,2)or f['index']!=isize or prim not in (3,4,5):skipped+=1;continue
  raw=load(r['vertex_match']);idx=load(r['index_match'])if isize else b''
  if len(raw)!=n*stride or len(idx)!=count*isize:raise ValueError('source range size mismatch')
  if isize:
   seq=list(idx)if isize==1 else list(struct.unpack('<'+'H'*count,idx));assert min(seq)==lo and max(seq)-lo+1==n;seq=[x-lo for x in seq]
  else:
   assert lo==0 and n==count;seq=list(range(n))
  tri=triangles(prim,seq);assert tri and all(0<=x<n<=65535 for x in tri);prepared=struct.pack('<'+'H'*len(tri),*tri)
  head=REC.pack(vt,stride,n,count,prim,lo,isize,weights,len(raw),len(idx),len(tri),len(attrs),fnv(raw,idx),r['observations']);ap=b''.join(ATTR.pack(*x)for x in attrs);payload=head+ap+raw+idx+prepared;items.append((payload,r['observations'],(r['vertex_match']['offset'],r['vertices'],r['vt'],r['prim'])))
 total=HEADER.size;selected=[];keys=[];uses=0
 for payload,obs,key in items:
  if len(selected)>=768 or total+len(payload)+(len(selected)+1)*128>budget:continue
  selected.append(payload);keys.append(key);total+=len(payload);uses+=obs
 if not selected:raise ValueError('no exact source-backed compatible geometry')
 output.parent.mkdir(parents=True,exist_ok=True);tmp=None
 try:
  with tempfile.NamedTemporaryFile(dir=output.parent,delete=False)as f:
   tmp=Path(f.name);f.write(HEADER.pack(MAGIC,boot.encode('ascii'),len(selected),total));f.writelines(selected)
  os.replace(tmp,output)
 finally:
  if tmp and tmp.exists():tmp.unlink()
 result={'entries':len(selected),'bytes':total,'eligible':len(items),'skipped':skipped,'sampled_draws_covered':uses,'sha256':hashlib.sha256(output.read_bytes()).hexdigest()}
 if include_keys:result['selected_keys']=keys
 return result

def main():
 p=argparse.ArgumentParser();p.add_argument('manifest',type=Path);p.add_argument('r4m_dir',type=Path);p.add_argument('output',type=Path);p.add_argument('--tools',type=Path,required=True);p.add_argument('--capture-tools',type=Path,required=True);p.add_argument('--boot-sha',required=True);a=p.parse_args();sys.path.insert(0,str(a.tools));sys.path.insert(0,str(a.capture_tools));from inspect_r4_archive import decode_block;from match_r4m import sections
 print(json.dumps(build(json.loads(a.manifest.read_text()),a.r4m_dir,lambda x:sections(x,decode_block),a.boot_sha,a.output),indent=2))
if __name__=='__main__':main()
