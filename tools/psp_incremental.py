"""Verified local caches. Cache markers are written only after successful steps."""
import hashlib, json, os, shutil, tempfile
from pathlib import Path

def file_hash(path):
    h=hashlib.sha256()
    with Path(path).open('rb') as f:
        for b in iter(lambda:f.read(1024*1024),b''): h.update(b)
    return h.hexdigest()

def write_changed(path,data):
    path=Path(path)
    if isinstance(data,str): data=data.encode('utf-8')
    if path.is_file() and path.read_bytes()==data: return
    with tempfile.NamedTemporaryFile(dir=path.parent,delete=False) as f:
        tmp=Path(f.name); f.write(data)
    try: os.replace(tmp,path)
    finally:
        if tmp.exists(): tmp.unlink()

def read_marker(path):
    try: return json.loads(Path(path).read_text(encoding='utf-8'))
    except (OSError,ValueError): return {}

def marker(path,value): write_changed(path,json.dumps(value,sort_keys=True)+'\n')

def generated_inventory(path):
    return {p.name:file_hash(p) for p in sorted(Path(path).iterdir()) if p.is_file() and p.name not in ('generated_aot_hot.cmake','generated_iso_plan.hpp')}

def generate_cached(generated, key, produce, clean=False):
    generated=Path(generated); generated.mkdir(exist_ok=True)
    stamp=generated.parent/'aot-cache.json'
    data=read_marker(stamp)
    if not clean and data.get('key')==key and data.get('files') and data['files']==generated_inventory(generated):
        return True
    with tempfile.TemporaryDirectory(dir=generated.parent,prefix='aot-stage-') as tmp:
        stage=Path(tmp); produce(stage)
        inventory=generated_inventory(stage)
        if not {'generated_registry.cpp','generated_units.hpp'}<=inventory.keys() or not any(k.startswith('generated_unit_') and k.endswith('.cpp') for k in inventory):
            raise ValueError('Incomplete generated AOT')
        # Preserve unchanged source mtimes so Ninja can reuse object files.
        stamp.unlink(missing_ok=True)
        for p in generated.iterdir():
            if p.is_file() and p.name not in inventory and p.name not in ('generated_aot_hot.cmake','generated_iso_plan.hpp'): p.unlink()
        for name,digest in inventory.items():
            dest=generated/name
            if not dest.is_file() or file_hash(dest)!=digest: os.replace(stage/name,dest)
        marker(stamp,{'key':key,'files':inventory})
    return False

def resources_valid(work,resource,key,loose):
    info=read_marker(work/'resources-cache.json')
    if info.get('key')!=key: return False
    try:
        if not loose: return resource.is_file() and file_hash(resource)==info['pack_sha']
        idx=work/'resources.index'; manifest=work/'resources-manifest.json'
        if file_hash(idx)!=info['index_sha'] or file_hash(manifest)!=info['manifest_sha']: return False
        meta=json.loads(manifest.read_text(encoding='utf-8'))
        if not resource.is_dir() or meta['version']!=30: return False
        for item in meta['files']:
            p=resource/item['path']
            if not p.is_file() or p.stat().st_size!=item['bytes'] or file_hash(p)!=item['sha256']: return False
        return True
    except (OSError,ValueError,KeyError,TypeError): return False

def record_resources(work,resource,key,loose):
    info={'key':key}
    if loose: info.update(index_sha=file_hash(work/'resources.index'),manifest_sha=file_hash(work/'resources-manifest.json'))
    else: info['pack_sha']=file_hash(resource)
    marker(work/'resources-cache.json',info)
