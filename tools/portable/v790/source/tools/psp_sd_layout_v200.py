"""Assemble a private copy-ready SD directory, never bundle original game data externally."""
from pathlib import Path,PurePosixPath
from tempfile import TemporaryDirectory
import hashlib,json,shutil,re
from psp_incremental import file_hash,marker

def safe_relative(value):
    if not isinstance(value,str) or not value or '\\' in value or any(ord(c)<32 for c in value):
        raise ValueError("Invalid SD path")
    p=PurePosixPath(value)
    if p.is_absolute() or any(part in ('','.','..') for part in value.split('/')) or ':' in value:
        raise ValueError("Unsafe SD path")
    return Path(*p.parts)

def safe_source(root,relative):
    q=root/relative
    if not q.is_file() or any(p.is_symlink() for p in (q,*q.parents) if p==root or root in p.parents):
        raise ValueError("Unsafe or missing original resource")
    if not q.resolve().is_relative_to(root.resolve()):raise ValueError("Resource outside verified root")
    return q

def short_stem(output):
    if len(output.stem)<=60:return output.stem
    # Keep the actual candidate's version recognizable but avoid MAX_PATH
    # when resource paths are nested below the Windows appdata build folder.
    m=re.search(r"\bV[0-9]+(?:-[A-Z][A-Z0-9]*)*",output.stem)
    version=m.group(0)[:32] if m else "Native"
    key=hashlib.sha256(output.name.encode()).hexdigest()[:10]
    return "Ben10-"+version+"-"+key

def plan_files(work,output,cia,resource,loose,flags,native_textures,native_geometry,update):
    files={}
    def add(src,rel,digest=None,size=None):
        src=Path(src)
        if not src.is_file() or src.is_symlink():raise ValueError("Missing/unsafe SD input: "+src.name)
        rel=safe_relative(rel).as_posix()
        if rel in files:raise ValueError("Duplicate SD input")
        actual=file_hash(src)
        if digest and actual!=digest:raise ValueError("Original resource hash mismatch")
        if size is not None and src.stat().st_size!=size:raise ValueError("Original resource size mismatch")
        files[rel]=(src,actual,src.stat().st_size)
    add(output,"3ds/Ben10/"+short_stem(output)+".3dsx")
    if cia:add(cia,"cias/"+(cia.stem if len(cia.stem)<=60 else short_stem(output))+".cia")
    if not update and resource:
        if loose:
            data=json.loads((work/"resources-manifest.json").read_text(encoding="utf-8"))
            if data.get("version")!=30:raise ValueError("Unknown original resource schema")
            for row in data["files"]:
                path=safe_relative(row["path"])
                src=safe_source(resource,path)
                add(src,"3ds/psp-iso/resources/"+path.as_posix(),row["sha256"],row["bytes"])
            add(work/"resources.index","3ds/psp-iso/resources.index")
        else:add(resource,"3ds/psp-iso/resources.pak")
    for flag in flags:
        if not isinstance(flag,str) or '/' in flag or '\\' in flag or (not flag.endswith('.flag') and flag!='hud-layout-v789.txt'):
            raise ValueError("Unsafe activation flag")
        add(work/(output.stem+"-sd-flags")/flag,"3ds/psp-iso/"+flag)
    if "v639-apz.flag" in flags and "v578-atrac-fast.flag" in flags and not update:
        cache=work/"atrac-cache-compact"
        receipt=json.loads((cache/"manifest.json").read_text(encoding="utf-8"))
        raw=json.loads((work/"atrac-cache"/"manifest.json").read_text(encoding="utf-8"))
        verified={r["key"]:r for r in raw["tracks"] if r["verified"]}
        if not receipt.get("local_only") or receipt["tracks"]!=len(verified) or len(receipt["rows"])!=len(verified):
            raise ValueError("Unverified compact cache")
        for row in receipt["rows"]:
            key=row["key"]
            if not re.fullmatch(r"[0-9a-f]{16}",key) or key not in verified or row["raw_sha256"]!=verified[key]["sha256"]:
                raise ValueError("Unverified compact ATRAC entry")
            name=key+".apz";add(safe_source(cache,Path(name)),"3ds/psp-iso/atrac-cache/"+name,row["compressed_sha256"],row["compressed_bytes"])
        add(cache/"manifest.json","3ds/psp-iso/atrac-cache/manifest.json")
    elif "v578-atrac-fast.flag" in flags and not update:
        cache=work/"atrac-cache"
        receipt=json.loads((cache/"manifest.json").read_text(encoding="utf-8"))
        if not receipt.get("local_only") or not receipt["tracks"]:raise ValueError("Unverified local ATRAC cache")
        for row in receipt["tracks"]:
            key=row["key"]
            if not re.fullmatch(r"[0-9a-f]{16}",key) or not row["verified"]:raise ValueError("Unverified local ATRAC entry")
            name=key+".apc";add(safe_source(cache,Path(name)),"3ds/psp-iso/atrac-cache/"+name,row["sha256"],row["bytes"])
        add(cache/"manifest.json","3ds/psp-iso/atrac-cache/manifest.json")
    if "v606-exact-textures.flag" in flags and not update:
        bank=work/"native-textures-exact.bin"
        receipt=json.loads(bank.with_suffix(".json").read_text(encoding="utf-8"))
        if not receipt.get("local_only") or not receipt.get("entries"):raise ValueError("Unverified local texture bank")
        add(bank,"3ds/psp-iso/native-textures-exact.bin",receipt["bank_sha256"],receipt["bytes"])
        add(bank.with_suffix(".json"),"3ds/psp-iso/native-textures-exact.json")
    for path in (native_textures,native_geometry):
        if path:add(path,"3ds/psp-iso/"+Path(path).name)
    return files

def assemble(work,output,cia,resource,loose,flags,native_textures=None,native_geometry=None,*,update=False):
    work,output=Path(work),Path(output)
    files=plan_files(work,output,Path(cia) if cia else None,Path(resource) if resource else None,loose,flags,native_textures,native_geometry,update)
    expected={k:{"sha256":v[1],"bytes":v[2]} for k,v in sorted(files.items())}
    identity={"version":200,"update_only":bool(update),"files":expected}
    root=work/(short_stem(output)+("-SD-update" if update else "-SD"))
    def verified_existing(p):
        try:
            if p.is_symlink() or json.loads((p/"SD-manifest.json").read_text(encoding="utf-8"))!=identity:return False
            found={f.relative_to(p).as_posix() for f in p.rglob("*") if f.is_file()}
            if found!=set(expected)|{"SD-manifest.json","LEIA-ME.txt"}:return False
            return all(safe_source(p,safe_relative(k)).stat().st_size==v["bytes"] and file_hash(p/k)==v["sha256"] for k,v in expected.items())
        except (OSError,ValueError,KeyError,TypeError):return False
    if root.exists():
        if verified_existing(root):return root
        # Never delete or replace user-edited output. A new version gets
        # a distinct directory if an earlier copy has different data.
        for i in range(1,1000):
            candidate=root.with_name(root.name+"-"+str(i))
            if candidate.exists():
                if verified_existing(candidate):return candidate
            else:root=candidate;break
        else:raise ValueError("Too many existing SD output copies")
    with TemporaryDirectory(dir=work,prefix="sd-stage-") as tmp:
        stage=Path(tmp)/"SD"
        stage.mkdir()
        for rel,(src,digest,size) in files.items():
            dest=stage/safe_relative(rel)
            dest.parent.mkdir(parents=True,exist_ok=True)
            shutil.copy2(src,dest)
            if dest.stat().st_size!=size or file_hash(dest)!=digest:raise IOError("SD copy verification failed")
        msg=("Copie o conteúdo desta pasta para a raiz do cartão SD. Use New Nintendo 3DS.\n"
             "Para Homebrew Launcher, abra o arquivo .3dsx em 3ds/Ben10.\n"
             "Se houver uma pasta cias, instale o .cia pelo FBI em um console com CFW.\n"
             "Não copie flags antigas de resolução reduzida. Preserve os saves.\n"
             "A compilação não comprova desempenho no console físico.\n")
        if update:msg+="ATUALIZAÇÃO: recursos originais não foram copiados; mantenha os recursos verificados já instalados.\n"
        (stage/"LEIA-ME.txt").write_text(msg,encoding="utf-8")
        marker(stage/"SD-manifest.json",identity)
        stage.replace(root)
    return root
