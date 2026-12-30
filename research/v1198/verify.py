from pathlib import Path
import json,re,sys,importlib.util
def read(p):
 s=Path(p).read_text().splitlines();assert s[0]=='PSP_VM_THREADED_V1198'
 return {k:(v if k=='digest' else int(v))for k,v in re.findall(r'(\w+)=([^\s]+)',s[1])}
a,b=map(read,sys.argv[1:3])
for k in ['primary','secondary','sampled','digest']:assert a[k]==b[k],k
assert a['primary']>0 and a['secondary']>0 and a['taken_primary']==a['taken_secondary']==0
assert b['taken_primary']>0 and b['taken_secondary']>0
assert b['primary']-b['taken_primary']+b['secondary']-b['taken_secondary']>=b['mismatch']
here=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location('v1204',here.parent/'v1204/call_target_analyze.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
build=next(Path('ben-private/build-v1177-lean').glob('*/generated'))
target_summary,private=m.analyze(Path(sys.argv[1]).with_name('v1204-call-targets.txt'),Path(sys.argv[2]).with_name('v1204-call-targets.txt'),Path('ben-private/v1203-call-operands-private.json'),build)
Path('ben-private/v1204-call-target-proof-private.json').write_text(json.dumps(private,indent=2))
Path('ben-private/v1204-call-target-summary.json').write_text(json.dumps(target_summary,indent=2))
print(json.dumps({'exact_original_dispatch_sequence_and_sampled_context':True,'baseline':a,'candidate':b,'original_call_target_census_equal':True,'call_target_summary':target_summary,'diagnostic_only':True},indent=2))
