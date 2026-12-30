from pathlib import Path
import sys,re,json
def read(p):
 s=Path(p).read_text().splitlines();assert s[0]=='PSP_VM_SUBTYPE_V1183'
 return {k:(v if 'digest' in k else int(v)) for k,v in re.findall(r'(\w+)=([^\s]+)',s[1])}
a,b=map(read,sys.argv[1:3])
for k in ['dispatches','sampled','stores','dispatch_digest','store_digest']:assert a[k]==b[k],(k,a[k],b[k])
assert a['direct']==0 and b['direct']>0
print(json.dumps({'original_secondary_dispatch_and_store_digest_equal':True,'baseline':a,'candidate':b,'diagnostic_only':True},indent=2))
