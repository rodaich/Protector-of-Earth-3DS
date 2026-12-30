"""Synthetic data only. No original game asset material."""
import tempfile,struct,random,sys,json
from pathlib import Path
from match_r4m import HEADER,RECORD,fnv,parse,match
sys.path.insert(0,sys.argv[1]);from inspect_r4_archive import decode_block
r=random.Random(1131);vertex=r.randbytes(128);index=r.randbytes(32);unmatched=r.randbytes(64)
with tempfile.TemporaryDirectory()as d:
 p=Path(d);hdr=bytearray(0x198);hdr[:4]=b'BIGB';struct.pack_into('<I',hdr,4,0x198);struct.pack_into('<I',hdr,8,0xA3);struct.pack_into('<I',hdr,12,1)
 fi=b'abc'+vertex+b'xyz';mem=b'ijk'+index+b'end';struct.pack_into('<I',hdr,0x84,len(fi));struct.pack_into('<4I',head:=bytearray(16),0,0,0,len(mem),1)
 asset=p/'synthetic.r4m';asset.write_bytes(bytes(hdr)+bytes(head)+fi+bytes(2048-len(hdr)-16-len(fi))+mem)
 cap=p/'capture.bin';shape=(0,16,8,16,3,0,2,0,1);shape2=(0,16,4,4,3,0,0,0,1)
 cap.write_bytes(HEADER.pack(b'P3GEO131',2,11,1,1,0,len(vertex)+len(index)+len(unmatched)) + RECORD.pack(*shape,len(vertex),len(index),7,fnv(vertex,index))+vertex+index+RECORD.pack(*shape2,len(unmatched),0,2,fnv(unmatched,b''))+unmatched)
 rows,stats=parse(cap);visited,errors=match(rows,[asset],decode_block);assert visited==1 and not errors and stats['all_draws']==11
 assert rows[0]['vertex_match']['offset']==3 and rows[0]['index_match']['offset']==3 and rows[1]['vertex_match']is None
 print(json.dumps({'synthetic_exact_vertex_and_index':True,'unmatched_refused':True,'count_accounting':True}))
