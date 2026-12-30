"""Optional offline original-script record index in the existing owner
builder. Metadata-only: no runtime execution or performance claim. SD copy
participates in the existing verified atomic manifest; no manual copying.
"""
from pathlib import Path
import sys
r=Path(sys.argv[1])
def one(s,a,b):
 assert s.count(a)==1,(a[:90],s.count(a));return s.replace(a,b,1)
p=r/'tools/build_psp_aot.py';s=p.read_text()
a='    parser.add_argument("--resource-pack", action="store_true", help="V30 compatibility: use a packed archive rather than loose resources")'
s=one(s,a,a+'\n    parser.add_argument("--offline-script-index",action="store_true",help="Prepare verified original script record metadata on PC (experimental, not a runtime speed claim)")')
a='    native_textures = None'
s=one(s,a,'''    script_index=None
    if args.offline_script_index:
        if not loose or resource is None or not (resource/"PSP_GAME"/"USRDIR").is_dir():
            parser.error("--offline-script-index requires verified loose PSP resources")
        script_index=work/"script-records-v1191.idx"
        script_marker=work/"script-records-v1191-cache.json"
        script_key={"iso":iso_digest,"resources_index":file_hash(work/"resources.index"),
            "builder":file_hash(ROOT/"research/v1191/build_script_index.py"),
            "stratwad":file_hash(ROOT/"research/v1180/inspect_stratwad.py"),
            "archive":file_hash(ROOT/"tools/inspect_r4_archive.py")}
        cached_script=read_marker(script_marker)
        script_hit=(args.build_mode!="clean" and script_index.is_file() and
                    cached_script.get("key")==script_key and
                    cached_script.get("sha256")==file_hash(script_index))
        if not script_hit:
            script_marker.unlink(missing_ok=True)
            run(sys.executable,ROOT/"research/v1191/build_script_index.py",resource/"PSP_GAME"/"USRDIR",
                "--tools",ROOT/"tools","--out",script_index)
            if not script_index.is_file():raise ValueError("Offline script index was not generated")
            marker(script_marker,{"key":script_key,"sha256":file_hash(script_index)})
        print("Script record index cache:", "HIT" if script_hit else "MISS",flush=True)
'''+a)
a='    # Do not write opt-in flags directly into the shared resource directory.'
s=one(s,a,'''    if script_index:
        manifest["offline_script_index"]={"file":script_index.name,"sha256":file_hash(script_index),
            "bytes":script_index.stat().st_size,"runtime_consumption_validated":False}
'''+a)
a='update=args.build_mode=="3dsx-only")'
s=one(s,a,'update=args.build_mode=="3dsx-only",script_index=script_index)')
p.write_text(s)
p=r/'tools/psp_sd_layout_v200.py';s=p.read_text()
s=one(s,'def plan_files(work,output,cia,resource,loose,flags,native_textures,native_geometry,update):',
 'def plan_files(work,output,cia,resource,loose,flags,native_textures,native_geometry,update,script_index=None):')
s=one(s,'    for path in (native_textures,native_geometry):','    for path in (native_textures,native_geometry,script_index):')
s=one(s,'def assemble(work,output,cia,resource,loose,flags,native_textures=None,native_geometry=None,*,update=False):',
 'def assemble(work,output,cia,resource,loose,flags,native_textures=None,native_geometry=None,*,update=False,script_index=None):')
s=one(s,'loose,flags,native_textures,native_geometry,update)','loose,flags,native_textures,native_geometry,update,script_index)')
p.write_text(s)
