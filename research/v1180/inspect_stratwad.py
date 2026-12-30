"""Offline StratWad index from owner-supplied HVS BIGB archives.

Read FileInfo and relocation blocks only; do not access memory/audio streams.
Candidate ranges are structural, not a claim of decoded script instructions.
Live original VM-PC provenance must corroborate before native code generation.
This tool emits offsets, sizes and hashes only; no original bytecode payload.
"""
from __future__ import annotations
import argparse, collections, hashlib, json, struct, sys
from pathlib import Path

def uints(data):
    if len(data)%4: raise ValueError("unaligned relocation data")
    return struct.unpack('<%dI'%(len(data)//4),data)
def u32(data,off): return struct.unpack_from('<I',data,off)[0]
def sha(data): return hashlib.sha256(data).hexdigest()
def blocks(path,decode):
    with path.open('rb') as f:
        h=f.read(0x198)
        if len(h)!=0x198 or h[:4]!=b'BIGB': raise ValueError('BIGB header')
        off=u32(h,4);fl,rl,fc,rc=struct.unpack_from('<4I',h,0x84)
        if off<0x198 or max(fl,rl,fc,rc)>256*1024*1024: raise ValueError('metadata bounds')
        f.seek(off)
        b=f.read(16)
        if len(b)!=16: raise ValueError('block header')
        end=(u32(b,12)<<11)
        fs,rs=fc or fl,rc or rl
        if off+16+fs+rs>end or end>path.stat().st_size: raise ValueError('metadata range crosses memory stream')
        fi,_=decode(f.read(fs),fc,fl,'FileInfo')
        rel,_=decode(f.read(rs),rc,rl,'Relocations')
    if len(fi)!=fl or len(rel)!=rl: raise ValueError('metadata sizes')
    return fi,uints(rel),sha(rel)

def root_entries(rel,tag):
    return [(i,rel[i+1]) for i,w in enumerate(rel[:-1]) if w==tag]
def aligned_inside(v,n): return v%4==0 and 0<v<n
def candidate(path,decode):
    fi,rel,rel_sha=blocks(path,decode)
    tag=0x8000010e if path.suffix.lower()=='.r4s' else 0x8000010c
    entries=root_entries(rel,tag)
    row={'archive':path.name,'file_info_bytes':len(fi),'file_info_sha256':sha(fi),
         'relocation_sha256':rel_sha,'root_tag':f'{tag:08x}','roots':len(entries)}
    if not entries:return {**row,'status':'no_root'}
    if len(entries)!=1:return {**row,'status':'ambiguous_roots'}
    idx,root=entries[0]
    if not aligned_inside(root,len(fi)) or (root+(72 if tag==0x8000010e else 64)>len(fi)):return {**row,'status':'root_out_of_range'}
    row['root_offset']=root
    # Explicit relocation hints, not a guarantee of field semantics.
    table=set(x for x in rel if aligned_inside(x,len(fi)))
    if tag==0x8000010e:
        h=struct.unpack_from('<18I',fi,root)
        names={'primary_start':5,'primary_end':6,'secondary_start':13,'secondary_end':14}
        ptr={k:h[v] for k,v in names.items()}
        row.update({'self_pointer_matches':h[16]==root,'header_field8':h[8],'header_field9':h[9],
        'allocate_hint':([rel[i+1] for i in range(max(0,idx-5),idx) if rel[i]==0x80000117] or [None])[-1],
        'field_relocation_presence':{k:root+4*v in table for k,v in names.items()}})
        pa,pb,sa,sb=(ptr[k] for k in ('primary_start','primary_end','secondary_start','secondary_end'))
        relcheck=row['field_relocation_presence']
        if not aligned_inside(pa,len(fi)) or not aligned_inside(pb,len(fi)) or pa>=pb:
            return {**row,'status':'unsupported_primary_layout'}
        if not row['self_pointer_matches'] or not relcheck['primary_start'] or not relcheck['primary_end']:
            return {**row,'status':'unverified_root_relocations'}
        row['status']='structural_candidate'
        ranges=[('primary',pa,pb)]
        if aligned_inside(sa,len(fi)) and aligned_inside(sb,len(fi)) and pb<=sa<sb and relcheck['secondary_start'] and relcheck['secondary_end']:
            row['secondary_status']='bounded_range'
            ranges.append(('secondary',sa,sb))
        elif sb==0 and aligned_inside(sa,len(fi)) and pb<=sa and relcheck['secondary_start'] and not relcheck['secondary_end']:
            # Exactly observed primary-only archive variant: the optional end is
            # null and not relocated. Never infer a secondary extent.
            row['secondary_status']='null_end_primary_only'
        else:
            row['secondary_status']='unverified_secondary'
        row['ranges']=[{'role':role,'offset':a,'bytes':b-a,'sha256':sha(fi[a:b]),'words':(b-a)//4}
          for role,a,b in ranges]
        # Histogram is aggregate only; unknown opcodes and data may share high bytes.
        row['primary_high_byte_counts']=dict(collections.Counter(fi[ptr['primary_start']+3:ptr['primary_end']:4]))
        return row
    h=struct.unpack_from('<16I',fi,root)
    row['map_pointer_field2']=h[2]
    row['map_field2_relocation_present']=root+8 in table
    row['status']='structural_map_candidate' if aligned_inside(h[2],len(fi)) and row['map_field2_relocation_present'] else 'unsupported_map_pointer'
    return row

def main():
    p=argparse.ArgumentParser();p.add_argument('resources',type=Path);p.add_argument('--tools',type=Path,required=True)
    p.add_argument('--out',type=Path,required=True);p.add_argument('--only',nargs='*')
    a=p.parse_args();sys.path.insert(0,str(a.tools));from inspect_r4_archive import decode_block
    paths=sorted(x for x in a.resources.glob('*') if x.suffix.lower() in ('.r4s','.r4m') and (not a.only or x.name in a.only))
    assert paths,'no matching supplied archives'
    results=[]
    for f in paths:
        try:results.append(candidate(f,decode_block))
        except (ValueError,struct.error) as e:results.append({'archive':f.name,'status':'rejected','reason':str(e)})
    counts=collections.Counter((Path(r['archive']).suffix,r['status']) for r in results)
    hist=collections.Counter()
    for r in results:hist.update(r.get('primary_high_byte_counts',{}))
    summary={'archives':len(results),'status_counts':{f'{e}:{s}':v for (e,s),v in sorted(counts.items())},
     'primary_candidate_words':sum(r['ranges'][0]['words'] for r in results if r['status']=='structural_candidate'),
     'primary_top_high_bytes':hist.most_common(16),'note':'candidate ranges require original live PC provenance; no decoded script semantics asserted'}
    a.out.write_text(json.dumps({'summary':summary,'private_index':results},indent=2));print(json.dumps(summary,indent=2))
if __name__=='__main__':main()
