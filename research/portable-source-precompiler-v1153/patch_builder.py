"""Source-only optional patch for the existing portable builder.
The asset stage runs after verified original extraction, parallel with AOT
preparation. It writes private SD files, never enables unvalidated FPS flags.
"""
from pathlib import Path
import argparse
def replace_once(s,old,new):
 if s.count(old)!=1:raise ValueError('Builder patch context changed: '+old[:60])
 return s.replace(old,new)
def patch(root):
 root=Path(root);driver=root/'tools/build_psp_aot.py';layout=root/'tools/psp_sd_layout_v200.py'
 s=driver.read_text(encoding='utf-8')
 needle='    parser.add_argument("--native-texture-capture", type=Path, help="V32 optional local raw GE capture; defaults to native-textures.raw beside ISO")'
 s=replace_once(s,needle,needle+'\n    parser.add_argument("--native-source-assets", action="store_true", help="Prepare exact source-derived native texture and mesh banks from the local original game (experimental)")\n    parser.add_argument("--native-source-profile", type=Path, help="Optional metadata-only source-bank priority profile")')
 needle='    if args.native_texture_capture and args.revision < 32:'
 s=replace_once(s,needle,'    if args.native_source_assets and (args.revision < 30 or args.resource_pack or not args.sd_layout):\n        parser.error("--native-source-assets requires loose original resources and --sd-layout")\n    if args.native_source_profile and not args.native_source_assets:\n        parser.error("--native-source-profile requires --native-source-assets")\n'+needle)
 needle='    def prepare_resources():'
 s=replace_once(s,needle,'    source_assets_result=None\n'+needle)
 needle='            print(f"Resources cache: {\'HIT\' if resource_hit else \'MISS\'} ({time.monotonic()-t:.1f}s)",flush=True)'
 s=replace_once(s,needle,needle+'''
            if args.native_source_assets:
                helper=ROOT/"tools"/"native-source-precompiler"
                sys.path.insert(0,str(helper))
                from prepare_source_assets import prepare as prepare_source_assets
                return prepare_source_assets(resource/"PSP_GAME"/"USRDIR",work,ROOT/"tools",digest,args.native_source_profile)
''')
 s=replace_once(s,'        if pending is None: prepare_resources()','        if pending is None: source_assets_result=prepare_resources()')
 s=replace_once(s,'        if pending is not None: pending.result()','        if pending is not None: source_assets_result=pending.result()')
 needle='    if args.sd_layout:\n        from psp_sd_layout_v200 import assemble'
 s=replace_once(s,needle,'''    if source_assets_result:
        sa_path,sa_manifest=source_assets_result
        manifest["native_source_assets"]={"identity_sha":sa_manifest["identity_sha"],"files":len(sa_manifest["files"]),"bytes":sum(x["bytes"]for x in sa_manifest["files"].values()),"experimental":True}
    if args.sd_layout:
        from psp_sd_layout_v200 import assemble''')
 needle='update=args.build_mode=="3dsx-only")'
 s=replace_once(s,needle,'update=args.build_mode=="3dsx-only",source_assets=source_assets_result[0] if source_assets_result else None)')
 t=layout.read_text(encoding='utf-8')
 t=replace_once(t,'def plan_files(work,output,cia,resource,loose,flags,native_textures,native_geometry,update):','def plan_files(work,output,cia,resource,loose,flags,native_textures,native_geometry,update,source_assets=None):')
 needle='    return files\n\ndef assemble('
 t=replace_once(t,needle,'''    if source_assets:
        root=Path(source_assets);data=json.loads((root/"native-source-assets.json").read_text(encoding="utf-8"))
        if data.get("schema")!=1:raise ValueError("Unknown native source asset schema")
        for relative,row in data["files"].items():
            rel=safe_relative(relative)
            if rel.suffix!=".bin":raise ValueError("Unexpected source-bank input")
            src=safe_source(root/"sd",rel)
            add(src,"3ds/psp-iso/"+rel.as_posix(),row["sha256"],row["bytes"])
    return files

def assemble(''')
 t=replace_once(t,'*,update=False):','*,update=False,source_assets=None):')
 t=replace_once(t,'native_textures,native_geometry,update)\n    expected=','native_textures,native_geometry,update,source_assets)\n    expected=')
 # Write only after all expected old contexts were verified.
 driver.write_text(s,encoding='utf-8');layout.write_text(t,encoding='utf-8')
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('source_root',type=Path);a=p.parse_args();patch(a.source_root)
