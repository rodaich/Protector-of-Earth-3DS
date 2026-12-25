#!/usr/bin/env python3
"""Install only owner-local caches whose entire track passed actual ARM audit.
The certificate contains identities/digests, never audio data. A missing or
incompatible cache is optional; the unmodified live decoder remains available.
"""
from pathlib import Path
import argparse,collections,hashlib,json,os,subprocess,tempfile

def digest(path):
    with path.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()

def create_certificate(proof,manifest):
    assert proof['valid_original_replay'] and proof['cache_exact'] and proof['cache']['audited']>0
    entries={x['key']:x for x in manifest['tracks']};rows=[]
    for t in proof['tracks']:
        if t['failures'] or t['verified_prefix']!=t['frames']:continue
        e=entries[t['key']];assert e['frames']==t['frames']
        rows.append({k:e[k]for k in ('key','frames','bytes','source_sha256','cache_sha256')})
    assert rows
    return {'schema':1,'decoder':'ffmpeg-7.1.2-scalar-atrac3p','full_tracks_only':True,'tracks':rows}

def prepare(resources,inventory,converter,out,cert):
    assert cert['schema']==1 and cert['full_tracks_only']
    resources=resources.resolve();out.mkdir(parents=True,exist_ok=True)
    matches=collections.defaultdict(list)
    for r in inventory['tracks']:matches[r['prefix_fnv64']].append(r)
    rows=[]
    for t in cert['tracks']:
        k=t['key'];assert len(k)==16 and all(c in '0123456789abcdef'for c in k)
        found=[r for r in matches[k]if r['identity_sha256']==t['source_sha256'] and r['frame_count']==t['frames']]
        if len(found)!=1:continue
        r=found[0];file=(resources/r['path']).resolve()
        if not file.is_relative_to(resources) or not file.is_file():continue
        final=out/(k+'.apc')
        if final.is_file() and final.stat().st_size==t['bytes'] and digest(final)==t['cache_sha256']:
            rows.append({'key':k,'verified':True,'reused':True,'bytes':t['bytes'],'sha256':t['cache_sha256']});continue
        if final.exists():
            # Dedicated builder-managed cache only; keep the invalid file for inspection,
            # but stop the runtime from seeing it as a certified .apc.
            bad=out/(k+'.apc.rejected');os.replace(final,bad)
        # Stage in output filesystem; never write partial or unverified cache.
        fd,name=tempfile.mkstemp(prefix=k+'-',suffix='.tmp',dir=out);os.close(fd);tmp=Path(name)
        try:
            subprocess.run([str(converter.resolve()),str(file),str(r['riff']),str(tmp)],check=True,stdout=subprocess.DEVNULL)
            if tmp.stat().st_size!=t['bytes'] or digest(tmp)!=t['cache_sha256']:
                print('Cache refused: local converter output differs from exact ARM-audited version',k,'bytes',tmp.stat().st_size,'sha256',digest(tmp));continue
            os.replace(tmp,final);rows.append({'key':k,'verified':True,'reused':False,'bytes':t['bytes'],'sha256':t['cache_sha256']})
        except (OSError,subprocess.CalledProcessError) as e:
            print('Optional ATRAC cache unavailable:',k,type(e).__name__)
        finally:tmp.unlink(missing_ok=True)
    receipt={'schema':1,'local_only':True,'tracks':rows,'bytes':sum(t['bytes']for t in rows)}
    tmp=out/'manifest.json.tmp';tmp.write_text(json.dumps(receipt,indent=2));os.replace(tmp,out/'manifest.json')
    return receipt

def main():
    p=argparse.ArgumentParser();sub=p.add_subparsers(dest='cmd',required=True)
    c=sub.add_parser('certify');c.add_argument('proof',type=Path);c.add_argument('manifest',type=Path);c.add_argument('output',type=Path)
    a=sub.add_parser('prepare');a.add_argument('resources',type=Path);a.add_argument('inventory',type=Path);a.add_argument('converter',type=Path);a.add_argument('certificate',type=Path);a.add_argument('output',type=Path)
    x=p.parse_args();read=lambda p:json.loads(p.read_text())
    if x.cmd=='certify':x.output.write_text(json.dumps(create_certificate(read(x.proof),read(x.manifest)),indent=2))
    else:print(json.dumps(prepare(x.resources,read(x.inventory),x.converter,x.output,read(x.certificate)),indent=2))
if __name__=='__main__':main()
