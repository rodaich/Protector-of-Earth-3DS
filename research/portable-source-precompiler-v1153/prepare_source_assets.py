"""Portable, owner-local precompilation stage for the PSPRecomp builder.
All outputs are produced only from the verified extracted original resources.
No asset payload is embedded in this source package, and flags remain opt-in.
"""
from pathlib import Path
import argparse,hashlib,json,os,shutil,subprocess,sys,tempfile
HERE=Path(__file__).resolve().parent
SCRIPTS=('discover_raw_textures.py','build_native_textures_from_source.py','discover_compact_descriptors.py','descriptor_audit.py','build_resident_shards.py','group_resident.py','build_mesh_bank.py','match_r4m.py','build_atlas.py','extend_atlas.py','build_raw_texture_bank.py')
def digest(path):
 h=hashlib.sha256()
 with path.open('rb')as f:
  for b in iter(lambda:f.read(1<<20),b''):h.update(b)
 return h.hexdigest()
def run(name,*args):
 cmd=[sys.executable,str(HERE/name),*[str(x)for x in args]]
 print('+',subprocess.list2cmdline(cmd),flush=True)
 subprocess.run(cmd,check=True,stdin=subprocess.DEVNULL)
def identity(root,tools,boot,profile):
 inputs=[(p.name,p.stat().st_size,digest(p))for p in sorted(root.iterdir())if p.suffix.lower()in ('.r4m','.r4s')and p.is_file()and not p.is_symlink()]
 if not inputs:raise ValueError('Missing original R4 files')
 scripts=[(n,digest(HERE/n))for n in SCRIPTS]
 scripts.extend((n,digest(tools/n))for n in ('inspect_r4_archive.py','psp_native_textures.py'))
 return {'schema':1,'boot_sha':boot,'inputs':inputs,'scripts':scripts,'profile_sha':digest(profile)if profile else None}
def check_cache(path,identity_sha):
 try:
  m=json.loads((path/'native-source-assets.json').read_text())
  if m['identity_sha']!=identity_sha:return None
  sd=path/'sd';expected=m['files']
  if {x.relative_to(sd).as_posix()for x in sd.rglob('*')if x.is_file()}!=set(expected):return None
  for rel,row in expected.items():
   p=sd/rel
   if p.is_symlink()or not p.resolve().is_relative_to(sd.resolve())or p.stat().st_size!=row['bytes']or digest(p)!=row['sha256']:return None
  return m
 except (OSError,ValueError,KeyError,TypeError):return None
def selected_profile(mesh_manifest,tex_manifest,profile,out):
 pref=json.loads(profile.read_text());wanted=pref['mesh_weights']
 source=json.loads(mesh_manifest.read_text())['records']
 available={(x['vertex_match']['offset'],x['vertices'],x['vt'],x['prim']):x for x in source}
 rows=[]
 for w in wanted:
  k=(w['offset'],w['vertices'],w['vt'],w['prim']);r=dict(available[k]);r['observations']=w['observations'];rows.append(r)
 mp=out/'profile-mesh.json';mp.write_text(json.dumps({'records':rows}))
 wanted_keys={tuple(x)for x in pref['texture_keys']}
 entries={tuple(x['key']):x for x in json.loads(tex_manifest.read_text())['textures']if tuple(x['key'])in wanted_keys}
 if set(entries)!=wanted_keys:raise ValueError('Missing exact original profile texture identity')
 tp=out/'profile-texture.json';tp.write_text(json.dumps({'textures':list(entries.values())}))
 return mp,tp
def prepare(root,work,tools,boot,profile=None):
 root,work,tools=map(Path,(root,work,tools));profile=Path(profile)if profile else None
 if len(boot)!=64 or any(x not in '0123456789abcdef'for x in boot):raise ValueError('Expected original boot SHA-256')
 if root.is_symlink()or not root.is_dir():raise ValueError('Original source directory is invalid')
 obj=identity(root,tools,boot,profile);key=hashlib.sha256(json.dumps(obj,sort_keys=True).encode()).hexdigest()
 work.mkdir(parents=True,exist_ok=True);target=work/('native-source-'+key[:16])
 for i in range(1000):
  p=target if not i else work/(target.name+'-'+str(i))
  if not p.exists():target=p;break
  old=check_cache(p,key)
  if old:print('Verified source bank cache HIT',p,flush=True);return p,old
 else:raise ValueError('Too many existing source bank output directories')
 with tempfile.TemporaryDirectory(dir=work,prefix='source-precompile-')as tmp:
  stage=Path(tmp)/'stage';sd=stage/'sd';meta=stage/'metadata';sd.mkdir(parents=True);meta.mkdir()
  tex=meta/'textures.json';mesh=meta/'mesh'
  run('discover_raw_textures.py',root,tex,'--tools',tools,'--keep-all')
  run('build_native_textures_from_source.py',tex,root,sd,'--tools',tools,'--discovery-tools',HERE,'--shards')
  run('discover_compact_descriptors.py',root,mesh,'--tools',tools)
  resident=meta/'resident-mesh'
  run('build_resident_shards.py',mesh,root,resident,'--boot-sha',boot,'--tools',tools,'--capture-tools',HERE,'--bank-tools',HERE)
  group=meta/'group-mesh';run('group_resident.py',resident,group)
  d=sd/'source-mesh-shards';d.mkdir()
  for file in sorted(group.glob('*.mesh.bin')):shutil.copy2(file,d/file.name)
  if profile:
   name=json.loads(profile.read_text())['mesh_resource']
   if Path(name).name!=name:raise ValueError('Unsafe mesh profile resource')
   mm=mesh/(Path(name).stem+'.mesh-candidates.json')
   mp,tp=selected_profile(mm,tex,profile,meta)
   run('build_mesh_bank.py',mp,root,sd/'source-mesh-v1132.bin','--tools',tools,'--capture-tools',HERE,'--boot-sha',boot)
   atlas=meta/'geometry-atlas.bin'
   run('build_atlas.py',mm,root/name,atlas,'--tools',tools,'--capture-tools',HERE,'--boot-sha',boot)
   run('extend_atlas.py',atlas,tex,root/name,sd/'source-atlas-v1142.bin','--tools',tools,'--capture-tools',HERE)
   run('build_raw_texture_bank.py',tp,root,sd/'source-texture-v1146.bin','--tools',tools,'--capture-tools',HERE,'--boot-sha',boot,'--budget',850000)
  files={x.relative_to(sd).as_posix():{'bytes':x.stat().st_size,'sha256':digest(x)}for x in sorted(sd.rglob('*'))if x.is_file()}
  # Metadata and source profile are private builder inputs, not copied to SD.
  manifest={'schema':1,'identity_sha':key,'boot_sha':boot,'files':files,'profile':bool(profile),'qualification':'Original-source local output; runtime guards and physical FPS validation still required.'}
  (stage/'native-source-assets.json').write_text(json.dumps(manifest,indent=2),encoding='utf-8')
  # Atomic output directory. No prior user-modified directory is removed.
  stage.replace(target)
 return target,manifest
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('original_usrdir',type=Path);p.add_argument('work',type=Path);p.add_argument('--tools',type=Path,required=True);p.add_argument('--boot-sha',required=True);p.add_argument('--profile',type=Path);a=p.parse_args()
 d,m=prepare(a.original_usrdir,a.work,a.tools,a.boot_sha,a.profile)
 print(json.dumps({'output':str(d),'files':len(m['files']),'bytes':sum(x['bytes']for x in m['files'].values()),'profile':m['profile']},indent=2))
