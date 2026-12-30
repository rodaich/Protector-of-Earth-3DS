"""Owner-local offline native-script builder integration. Re-create all
original script words from the user's verified original installation and
a word-free recipe, generate a private overlay and patch only disposable
generated units after CMake configuration. Stable source/profile is not
mutated during an individual build.
"""
from pathlib import Path
import argparse,hashlib,importlib.util,json,shutil,subprocess,sys
HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]
BOOT='054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee'
PIN='8403261103d886715ec7a4f5397a116b984e8ab46fbf9ecfb1587497750e4ac8'
VARIANTS=(1202,1216,1218)
def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def text_digest(p):return hashlib.sha256(p.read_text(encoding="utf-8").encode("utf-8")).hexdigest()
def write(p,d):p.write_text(json.dumps(d,indent=2))
def run(*args):subprocess.run([sys.executable,*map(str,args)],check=True)
def module(name,path):
 spec=importlib.util.spec_from_file_location(name,path);m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);return m
def header(variant):
 ns=f'v{variant}'
 return f'''#pragma once
#include "psp_source_block_runtime_{ns}.hpp"
#include <cstdio>
#include <cstdint>
#include <string>
namespace psp::builder_native {{
inline void configure(const std::string&boot,const char*root) {{
 if(boot!="{BOOT}")return;
 const auto path=std::string(root)+"/{ns}-source-block.flag";
 if(auto*f=std::fopen(path.c_str(),"rb")){{
  int m=std::fgetc(f);std::fclose(f);
  psp::{ns}::mode=m=='B'?1u:m=='A'?2u:m=='P'?3u:0u;
 }}
}}
inline void tick(std::uint64_t v,std::uint64_t stop) {{
 if((psp::{ns}::mode==1u||psp::{ns}::mode==2u)&&stop==14400u){{
  if(v==12960u)psp::{ns}::audit_window=true;
  if(v==14160u)psp::{ns}::audit_window=false;
 }}
}}
inline void report(const char*root) {{
 if(psp::{ns}::mode){{
  psp::{ns}::audit_window=false;
  const auto path=std::string(root)+"/{ns}-source-block.txt";
  if(auto*f=std::fopen(path.c_str(),"wb")){{
   psp::{ns}::write(f);std::fclose(f);
  }}
 }}
}}
}}
'''
def prepare(variant,recipe,boot,resources,resources_index,out,clean=False,tool_root=None):
 assert variant in VARIANTS and digest(boot)==BOOT
 recipe=recipe.resolve();out=out.resolve();resources=resources.resolve();tools=Path(tool_root or ROOT/'tools')
 recipe_data=json.loads(recipe.read_text());assert recipe_data['boot_sha256']==BOOT
 if variant in(1202,1216):assert all(s['width']>0 for b in recipe_data['blocks'].values()for s in b['step_positions'])
 else:assert any(s['width']==0 for b in recipe_data['blocks'].values()for s in b['step_positions'])
 script_dirs=[1180,1181,1182,1183,1184,1188,1190,1195,1196,1197,1199,1200,1201,1202,1206,1208,1216,1218,1219,1220]
 schema={str(f.relative_to(ROOT)):digest(f)for n in script_dirs for f in sorted((ROOT/'research'/f'v{n}').glob('*'))if f.is_file()and f.suffix in('.py','.hpp')}
 key={'variant':variant,'recipe':digest(recipe),'boot':BOOT,'resources_index':digest(resources_index),'schema':schema,'archive_decoder':digest(tools/'inspect_r4_archive.py')}
 marker=out/'manifest.json'
 if not clean and marker.is_file():
  old=json.loads(marker.read_text())
  if old.get('key')==key and all((out/n).is_file()and digest(out/n)==v for n,v in old.get('outputs',{}).items()) and old.get('outputs'):
   return old
 out.mkdir(parents=True,exist_ok=True);marker.unlink(missing_ok=True)
 # Fresh verified structural record boundaries from ORIGINAL local resources,
 # not from captured game bytes. The recipe supplies live-derived positions
 # and expected digests separately; no fake live match coverage is emitted.
 empty_matches=out/'structural-only-no-live-matches.json';write(empty_matches,{'private_matches':{}})
 index=out/'private-stratwad-index.json';records=out/'private-script-records.json'
 names=[x['archive']for x in recipe_data['archives']]
 assert all(Path(n).name==n for n in names)
 run(ROOT/'research/v1180/inspect_stratwad.py',resources,'--tools',tools,'--out',index,'--only',*names)
 run(ROOT/'research/v1188/script_records.py',index,empty_matches,resources,'--tools',tools,'--out',records)
 plan=out/'private-native-plan.json'
 run(ROOT/'research/v1219/recipe.py','rebuild',recipe,records,resources,'--tools',tools,'--boot',boot,'--out',plan)
 raw=out/'private-native-map.hpp';proof=out/'private-native-map-proof.json'
 gen=ROOT/('research/v1218/build_terminal_map.py'if variant==1218 else'research/v1201/build_cfg_map.py')
 run(gen,plan,index,records,resources,'--tools',tools,'--header',raw,'--out',proof)
 run(ROOT/'research/v1208/dense_map.py',raw,'--out',out/'v1195-generated-hash-map-private.hpp')
 run(ROOT/'research/v1196/build_load_catalog.py',raw,index,resources,'--tools',tools,'--out',out/'v1196-load-identities-private.hpp','--summary',out/'private-load-summary.json')
 for f in (ROOT/f'research/v{variant}/psp_source_block_runtime_v{variant}.hpp',ROOT/'research/v1206/psp_script_dense_registry_v1206.hpp',
 ROOT/'research/v1195/psp_script_binding_v1195.hpp',ROOT/'research/v1196/psp_script_load_binder_v1196.hpp',ROOT/'research/v1190/psp_sha256_v1014.hpp'):
  shutil.copyfile(f,out/f.name)
 (out/'psp_builder_native_script_overlay.hpp').write_text(header(variant))
 outputs={p.name:digest(p)for p in out.iterdir()if p.is_file()and p!=marker}
 result={'key':key,'variant':variant,'runtime_flag':f'v{variant}-source-block.flag','outputs':outputs,'runtime_speed_validated':False}
 write(marker,result);return result
def apply(arm,overlay,boot):
 manifest=json.loads((overlay/'manifest.json').read_text());variant=manifest['variant'];assert variant in VARIANTS and digest(boot)==BOOT
 assert all(digest(overlay/n)==v for n,v in manifest['outputs'].items())
 unit=arm/'v190/generated_unit_0016.cpp';decoder=arm/'v408/generated_unit_0031.cpp'
 marker=arm/'native-script-overlay-patch.json';prior=json.loads(marker.read_text())if marker.is_file()else {}
 key={'variant':variant,'overlay':digest(overlay/'manifest.json')}
 current={'vm':digest(unit),'decoder':digest(decoder)}
 if prior.get('key')==key and prior.get('patched')==current:return prior
 if prior and prior.get('key')!=key:raise ValueError("Unexpected native overlay cache identity; use clean build")
 mod=module('native_rewrite',ROOT/f'research/v{variant}/rewrite.py')
 patch=module('native_decoder_patch',ROOT/f'research/v{variant}/patch.py')
 pristine=arm/'native-script-pristine';pristine.mkdir(exist_ok=True)
 vm_orig=pristine/'generated_unit_0016.cpp';dec_orig=pristine/'generated_unit_0031.cpp'
 if text_digest(unit)==PIN:vm_orig.write_bytes(unit.read_text(encoding='utf-8').encode('utf-8'))
 elif not(prior.get('patched',{}).get('vm')==current['vm']and vm_orig.is_file()and text_digest(vm_orig)==PIN):raise ValueError("Native overlay needs pristine authenticated VM unit")
 if prior.get('patched',{}).get('decoder')==current['decoder']:
  assert dec_orig.is_file() and digest(dec_orig)==prior['original']['decoder']
 else:dec_orig.write_bytes(decoder.read_text(encoding='utf-8').encode('utf-8'))
 original={'vm':digest(vm_orig),'decoder':digest(dec_orig)}
 assert digest(vm_orig)==PIN
 text,summary=mod.rewrite(vm_orig,boot,overlay/'private-native-plan.json',overlay/'private-native-map-proof.json',overlay/'private-native-map.hpp')
 tmp=pristine/'decoder-overlay.tmp.cpp';shutil.copyfile(dec_orig,tmp)
 try:patch.unit(tmp);decoder_text=tmp.read_text()
 finally:tmp.unlink(missing_ok=True)
 # Write both staged sources and a transaction manifest before atomic
 # replacement; a same-key interrupted pair can be recovered from originals.
 vm_tmp=unit.with_suffix('.overlay.tmp.cpp');dec_tmp=decoder.with_suffix('.overlay.tmp.cpp')
 vm_tmp.write_text(text);dec_tmp.write_text(decoder_text)
 result={'key':key,'original':original,'patched':{'vm':digest(vm_tmp),'decoder':digest(dec_tmp)},'codegen':summary}
 write(marker,result);vm_tmp.replace(unit);dec_tmp.replace(decoder)
 return result
