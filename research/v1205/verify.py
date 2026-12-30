from pathlib import Path
import json,re,sys
def read(p):
 s=Path(p).read_text().splitlines();assert s[0]=='PSP_VM_CALL_DIRECT_V1205'
 return {k:(v if 'digest'in k else int(v))for k,v in re.findall(r'(\w+)=([^\s]+)',s[1])}
a,b=map(read,sys.argv[1:3])
for k in ['calls','returns','successful','pre_samples','post_samples','pre_digest','post_digest','outcome_digest']:assert a[k]==b[k],k
assert a['calls']>0 and a['direct']==0 and b['direct']>0 and a['fallback']==a['calls'] and b['direct']+b['fallback']==b['calls']
print(json.dumps({'exact_original_call_context_and_return_outcome':True,'baseline':a,'candidate':b,'diagnostic_only':True},indent=2))
