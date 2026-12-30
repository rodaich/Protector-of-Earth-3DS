import argparse,json,re
from pathlib import Path
def audit(path):
    s=path.read_text().splitlines();assert s[0]=='PSP_VM_SOURCE_PAIR_V1181'
    vals=dict(re.findall(r'(\w+)=([^\s]+)',s[1]))
    return {k:(v if 'digest' in k else int(v)) for k,v in vals.items()}
def main():
    p=argparse.ArgumentParser();p.add_argument('baseline',type=Path);p.add_argument('candidate',type=Path)
    a=p.parse_args();b,c=map(audit,(a.baseline,a.candidate))
    assert b['mode']==1 and c['mode']==2
    for k in ['decoded','sampled','stores','context_digest','store_digest']:assert b[k]==c[k],(k,b[k],c[k])
    assert c['first']>0 and c['second']>0 and b['first']==b['second']==0
    print(json.dumps({'original_vm_context_and_store_digest_equal':True,'baseline':b,'candidate':c,
      'actual_second_completions_pct':100*c['second']/c['decoded'],'diagnostic_only':True},indent=2))
if __name__=='__main__':main()
