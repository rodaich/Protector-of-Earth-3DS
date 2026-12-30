"""Require actual original source binding, native execution, and exact
sampled architecture/store/replay fidelity before any timing experiment."""
from pathlib import Path
import json,re,sys
def read(p):
 s=Path(p).read_text().splitlines();assert s[0]=='PSP_SOURCE_BLOCK_V1218'
 return {k:(v if 'digest' in k else int(v))for k,v in re.findall(r'(\w+)=([^\s]+)',s[1])}
a,b=map(read,sys.argv[1:3])
for k in ['bound','decoder_calls','decoder_ends','stream_starts','hash_mismatch','decoded','sampled','post_count','post_sampled','stores','context_digest','post_digest','store_digest','dense_peak_pages','dense_refused']:assert a[k]==b[k],k
assert a['terminal']==0 and b['terminal']>0
assert a['dense_refused']==0 and b['dense_refused']==0
assert a['mode']==1 and b['mode']==2 and a['bound']>0 and a['decoded']>0 and a['entries']==a['steps']==0 and b['entries']>0 and b['steps']>=b['entries']
# Actual fallback is allowed, but never count it as a completed step.
for k in ['target_mismatch','budget_exit']:assert b[k]==0,k
print(json.dumps({'exact_sampled_original_architecture':True,'actual_source_binding':True,'baseline':a,'candidate':b,'diagnostic_only':True},indent=2))
