"""Integrate the earlier V874 multi-anchor provenance approach with the
current verified original 177-archive index and original VM trace.
No raw original script bytes are emitted; private recipe is owner-local.
"""
from __future__ import annotations
import argparse,collections,json,struct,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'v1180'))
from inspect_stratwad import blocks,sha
from match_live_pc import parse_trace
def anchors(stable):
    out={n:collections.defaultdict(list) for n in (4,3,2)}
    for pc in stable:
        for n in out:
            rr=[stable.get(pc+4*i) for i in range(n)]
            if any(r is None for r in rr) or not any(rr[i][3]>0 for i in range(n-1)):continue
            words=[r[0] for r in rr]
            if len(set(words))<min(n,3):continue
            out[n][struct.pack('<'+'I'*n,*words)].append(pc)
    return out
def extend(data,offset,pc,n,stable):
    assert data[offset:offset+4*n]==struct.pack('<'+'I'*n,*(stable[pc+4*i][0] for i in range(n)))
    start,end,a,b=pc,pc+4*n,offset,offset+4*n
    while a>=4 and start>=4 and (end-start)//4<4096 and start-4 in stable and struct.unpack_from('<I',data,a-4)[0]==stable[start-4][0]:
        start-=4;a-=4
    while b+4<=len(data) and (end-start)//4<4096 and end in stable and struct.unpack_from('<I',data,b)[0]==stable[end][0]:
        end+=4;b+=4
    return start,end,a,b
def main():
    p=argparse.ArgumentParser();p.add_argument('trace',type=Path);p.add_argument('index',type=Path);p.add_argument('resources',type=Path)
    p.add_argument('--tools',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args()
    sys.path.insert(0,str(a.tools));from inspect_r4_archive import decode_block
    q,rows=parse_trace(a.trace);stable={pc:v for pc,v in rows.items() if not v[2]}
    aa=anchors(stable);prefix=collections.defaultdict(list)
    for n,patterns in aa.items():
        for pattern in patterns:prefix[pattern[:4]].append((n,pattern))
    idx=json.loads(a.index.read_text())['private_index'];covered={n:set() for n in aa};matched={n:set() for n in aa}
    spans={};archives=0
    for ar in idx:
        if ar['status']!='structural_candidate':continue
        fi,_,rel_sha=blocks(a.resources/ar['archive'],decode_block)
        assert sha(fi)==ar['file_info_sha256'] and rel_sha==ar['relocation_sha256']
        r=ar['ranges'][0];base=r['offset'];d=fi[base:base+r['bytes']];assert sha(d)==r['sha256']
        did=False
        for off in range(0,len(d)-7,4):
            for n,pattern in prefix.get(d[off:off+4],()):
                if d[off:off+4*n]!=pattern:continue
                did=True
                for pc in aa[n][pattern]:
                    matched[n].add(pc)
                    start,end,x,y=extend(d,off,pc,n,stable)
                    covered[n].update(range(start,end,4))
                    if n<3:continue
                    # Keep exact coherent source displacement groups (even
                    # identical code may be duplicated in different archives).
                    h=sha(d[x:y]);key=(ar['archive'],start,end,base+x,h)
                    old=spans.get(key)
                    if old is None or old['anchor_words']<n:
                        spans[key]={'archive':ar['archive'],'file_info_sha256':ar['file_info_sha256'],
                         'guest_start':start,'guest_end_exclusive':end,'file_info_offset':base+x,
                         'bytes':y-x,'content_sha256':h,'anchor_words':n}
        archives+=did
    def summary(n):
        c=set().union(*(covered[i] for i in covered if i>=n));v=sum(stable[pc][1] for pc in c)
        return {'exact_anchor_starts':len(matched[n]),'covered_pcs':len(c),'observed_visits':v,'coverage_pct':100*v/q[0]}
    # Private exact strong source matches, all archival displacements kept;
    # no original words exported and weak 2-word links excluded.
    rs=sorted(spans.values(),key=lambda r:(r['archive'],r['file_info_offset']-r['guest_start'],r['guest_start'],-r['bytes'],-r['anchor_words']))
    compact=[]
    for r in rs:
        if compact:
            last=compact[-1]
            if (r['archive']==last['archive'] and r['file_info_offset']-r['guest_start']==last['file_info_offset']-last['guest_start']
                and r['guest_end_exclusive']<=last['guest_end_exclusive']):continue
        compact.append(r)
    strong=covered[4]|covered[3]
    assert strong=={pc for r in compact for pc in range(r['guest_start'],r['guest_end_exclusive'],4)}
    result={'diagnostic_only':True,'total_words':q[0],'matching_archives':archives,
     'tiers':{str(n):summary(n) for n in (4,3,2)},'coherent_strong_source_regions':len(compact),
     'longest_region_words':max(x['bytes']//4 for x in compact),
     'note':'strong source matches only; weak two-word tier summarized and not compiler input. No function boundaries or immutability assumed.'}
    a.out.write_text(json.dumps({'summary':result,'private_regions':compact},indent=2));print(json.dumps(result,indent=2))
if __name__=='__main__':main()
