import sys,tempfile,struct,hashlib,json,random
from pathlib import Path
from build_mesh_bank import *
sys.path.insert(0,sys.argv[1]);sys.path.insert(0,sys.argv[2]);from inspect_r4_archive import decode_block;from match_r4m import sections
r=random.Random(1132);vt=2|(7<<2)|(3<<7)|(2<<11);assert layout(vt)[2]==20 and len(plan(vt,20))==3
assert triangles(4,[0,1,2,3,4])==[0,1,2,2,1,3,2,3,4] and triangles(5,[0,1,2,3])==[0,1,2,0,2,3]
with tempfile.TemporaryDirectory()as d:
 p=Path(d);v=r.randbytes(80);i=struct.pack('<9H',5,6,7,7,6,8,5,7,8);fi=b'abc'+v+b'xyz';mem=b'ijk'+i+b'end';hdr=bytearray(0x198);hdr[:4]=b'BIGB';struct.pack_into('<I',hdr,4,0x198);struct.pack_into('<I',hdr,0x84,len(fi));head=struct.pack('<4I',0,0,len(mem),1);file=p/'source.r4m';file.write_bytes(bytes(hdr)+head+fi+bytes(2048-len(hdr)-len(head)-len(fi))+mem)
 ref=lambda section,data,payload:{'file':file.name,'section':section,'section_sha256':hashlib.sha256(data).hexdigest(),'offset':3,'bytes':len(payload),'sha256':hashlib.sha256(payload).hexdigest()}
 entry={'vt':vt,'stride':20,'vertices':4,'count':9,'prim':3,'lo':5,'isize':2,'weights':0,'morphs':1,'observations':10,'vertex_match':ref('file-info',fi,v),'index_match':ref('memory',mem,i)};out=p/'bank.bin';stats=build({'records':[entry]},p,lambda x:sections(x,decode_block),'0'*64,out);assert stats['entries']==1
 data=out.read_bytes();magic,boot,n,total=HEADER.unpack_from(data);assert magic==MAGIC and n==1 and total==len(data);fields=REC.unpack_from(data,HEADER.size);assert fields[8:12]==(80,18,9,3);off=HEADER.size+REC.size+3*ATTR.size;assert data[off:off+80]==v and data[off+80:off+98]==i and struct.unpack_from('<9H',data,off+98)==(0,1,2,2,1,3,0,2,3)
 bad=dict(entry);bad['vertex_match']=dict(entry['vertex_match'],sha256='0'*64)
 try:build({'records':[bad]},p,lambda x:sections(x,decode_block),'0'*64,out);raise AssertionError('accepted corrupt source identity')
 except AssertionError as e:
  if str(e)=='accepted corrupt source identity':raise
 if len(sys.argv)>3:Path(sys.argv[3]).write_bytes(data)
 print(json.dumps({'exact_source_geometry':True,'normalized_indices':True,'corrupt_source_refused':True,'bytes':total}))
