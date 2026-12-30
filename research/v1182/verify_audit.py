import argparse,json,re
from pathlib import Path
def audit(path):
    s=path.read_text().splitlines();assert s[0]=='PSP_VM_HOT_OPERAND_V1182'
    vals=dict(re.findall(r'(\w+)=([^\s]+)',s[1]))
    return {k:(v if 'digest' in k else int(v)) for k,v in vals.items()}
def main():
    p=argparse.ArgumentParser();p.add_argument('baseline',type=Path);p.add_argument('candidate',type=Path)
    a=p.parse_args();b,c=map(audit,(a.baseline,a.candidate))
    assert b['mode']==1 and c['mode']==2
    for k in ['decoded','sampled','stack_stores','post66','post130','context_digest','stack_digest','post_digest']:assert b[k]==c[k],(k,b[k],c[k])
    assert c['direct66']>0 and c['direct130']>0 and b['direct66']==b['direct130']==0
    assert c['direct66']<=c['post66'] and c['direct130']<=c['post130']
    print(json.dumps({'full_original_hot_prefix_state_digest_equal':True,'baseline':b,'candidate':c,
      'direct_opcode_pct':100*(c['direct66']+c['direct130'])/c['decoded'],
      'forwarded_stack_subreads':2*c['direct66']+3*c['direct130'],'diagnostic_only':True},indent=2))
if __name__=='__main__':main()
