"""Build a generic indexed read-only resource archive from a local ISO9660."""
import os
import hashlib
import struct
import tempfile
import json
from pathlib import Path

SECTOR = 2048
MAGIC = b"PSPRPK08"
def build_pack(iso, output, optimize=False, deduplicate=False, hot_blocks=None, loose=False):
    iso, output = Path(iso), Path(output)
    if iso.resolve() == output.resolve():
        raise ValueError("input and output must differ")
    size = iso.stat().st_size
    entries, seen, names = [], set(), set()
    def extent(r):
        return struct.unpack_from("<I", r, 2)[0]*SECTOR, struct.unpack_from("<I", r, 10)[0]
    with iso.open("rb") as f:
        f.seek(16*SECTOR)
        pvd = f.read(SECTOR)
        if len(pvd)!=SECTOR or pvd[:7]!=b"\x01CD001\x01":
            raise ValueError("unsupported ISO9660")
        def walk(path, off, length, depth):
            if depth>32 or (off,length) in seen or not 0<length<=16*1024*1024 or off+length>size:
                raise ValueError("invalid directory extent")
            seen.add((off,length))
            f.seek(off); data=f.read(length)
            pos=0
            while pos<len(data):
                n=data[pos]
                if not n:
                    pos=(pos//SECTOR+1)*SECTOR; continue
                if n<34 or pos+n>len(data) or pos%SECTOR+n>SECTOR:
                    raise ValueError("invalid directory record")
                r=data[pos:pos+n]; pos+=n
                if not 0<r[32]<=n-33: raise ValueError("invalid name")
                raw=r[33:33+r[32]]
                if raw in (b"\0",b"\1"): continue
                name=raw.decode("ascii").split(";")[0]
                if not name or name in (".","..") or any(ord(c)<32 or c in "/\\:" for c in name):
                    raise ValueError("unsafe name")
                child=path+"/"+name if path else name
                if child.upper() in names or len(entries)>=99999 or len(child)>1024:
                    raise ValueError("duplicate or excessive entries")
                names.add(child.upper())
                start,count=extent(r)
                if start+count>size or r[25]&128: raise ValueError("unsupported extent")
                directory=bool(r[25]&2)
                entries.append((child.encode("ascii"),directory,start,count))
                if directory: walk(child,start,count,depth+1)
        walk("",*extent(pvd[156:190]),0)
        if loose:
            # Produce an immutable FAT-friendly file tree without rebuilding
            # the ISO container. Preserve file bytes until a format-specific
            # converter AND its matching runtime reader are validated.
            if output.is_symlink() or (output.exists() and not output.is_dir()):
                raise ValueError("resource output must be a directory")
            output.parent.mkdir(parents=True, exist_ok=True)
            with tempfile.TemporaryDirectory(prefix="resources-",dir=output.parent) as tmp:
                tree=Path(tmp)/"tree"
                tree.mkdir()
                metadata=[]
                for path,directory,start,count in entries:
                    rel=path.decode("ascii")
                    parts=rel.split("/")
                    if any(part.rstrip(" .")!=part or any(c in '<>?"*|' for c in part)
                           or part.split(".")[0].upper() in {"CON","PRN","AUX","NUL",*[f"COM{i}" for i in range(1,10)],*[f"LPT{i}" for i in range(1,10)]}
                           for part in parts):
                        raise ValueError("unsupported FAT/Windows resource name")
                    dest=tree.joinpath(*parts)
                    if directory:
                        dest.mkdir()
                        continue
                    f.seek(start)
                    left=count
                    digest=hashlib.sha256()
                    with dest.open("xb") as dst:
                        while left:
                            data=f.read(min(left,1024*1024))
                            if not data: raise ValueError("short source read")
                            dst.write(data);digest.update(data);left-=len(data)
                    metadata.append({"path":rel,"bytes":count,"sha256":digest.hexdigest(),"format":"original"})
                # The manifest is outside disc0, so it cannot alter guest enumeration.
                index=Path(tmp)/"resources.index"
                with index.open("wb") as dst:
                    dst.write(b"PSPLS030"+struct.pack("<I",len(entries)))
                    for path,directory,_,count in entries:
                        if not directory and count>0x7fffffff: raise ValueError("loose file exceeds seek limit")
                        dst.write(struct.pack("<III",len(path),int(directory),0 if directory else count)+path)
                manifest=Path(tmp)/"resources-manifest.json"
                manifest.write_text(json.dumps({"version":30,"files":metadata},indent=2)+"\n",encoding="utf-8")
                old=Path(tmp)/"previous"
                if output.exists(): os.replace(output,old)
                try: os.replace(tree,output)
                except OSError:
                    if old.exists(): os.replace(old,output)
                    raise
                os.replace(index,output.parent/"resources.index")
                os.replace(manifest,output.parent/"resources-manifest.json")
            return len(entries)

        index_size=sum(16+len(p) for p,_,_,_ in entries)
        if index_size>16*1024*1024: raise ValueError("index too large")
        cursor=(16+index_size+SECTOR-1)//SECTOR*SECTOR
        records=[]
        # Preserve directory enumeration; arrange payload separately by source
        # extent. Identical extents are aliases on a read-only filesystem.
        files=[(p,start,count) for p,d,start,count in entries if not d]
        if optimize and hot_blocks:
            from bisect import bisect_left, bisect_right
            from psp_iso_plan import BLOCK
            blocks = sorted(hot_blocks)
            prefix = [0]
            for b in blocks: prefix.append(prefix[-1]+hot_blocks[b])
            def hot_score(entry):
                _, start, count = entry
                if not count: return 0
                return prefix[bisect_right(blocks,(start+count-1)//BLOCK)]-prefix[bisect_left(blocks,start//BLOCK)]
            files.sort(key=lambda f:(-hot_score(f),f[1],f[2],f[0]))
        elif optimize: files.sort(key=lambda f:(f[1],f[2],f[0]))
        offsets={}
        copies=[]
        # Only hash repeated sizes; verify equality byte-for-byte before aliasing.
        from collections import Counter
        size_counts = Counter(count for _, _, count in files)
        content_offsets = {}
        def digest_extent(start, count):
            f.seek(start)
            h = hashlib.sha256()
            while count:
                chunk = f.read(min(count, 1024*1024))
                if not chunk: raise ValueError("short file extent")
                h.update(chunk); count -= len(chunk)
            return h.digest()
        def equal_extents(a, b, count):
            for off in range(0, count, 1024*1024):
                n = min(count-off, 1024*1024)
                f.seek(a+off); left = f.read(n)
                f.seek(b+off); right = f.read(n)
                if len(left)!=n or left!=right: return False
            return True
        for p,start,count in files:
            key=(start,count) if optimize else p
            if key not in offsets:
                if deduplicate and size_counts[count]>1:
                    identity=(count,digest_extent(start,count))
                    matches=content_offsets.setdefault(identity,[])
                    alias=next((lba for source,lba in matches if equal_extents(start,source,count)),None)
                    if alias is not None:
                        offsets[key]=alias
                        continue
                    matches.append((start,cursor//SECTOR))
                offsets[key]=cursor//SECTOR
                copies.append((start,count))
                cursor=(cursor+count+SECTOR-1)//SECTOR*SECTOR
        for p,d,start,count in entries:
            key=(start,count) if optimize else p
            records.append(struct.pack("<IIII",len(p),int(d),0 if d else offsets[key],0 if d else count)+p)
        if cursor>0xffffffff: raise ValueError("archive exceeds FAT32 limit")
        tmp=output.with_suffix(".tmp")
        try:
            with tmp.open("wb") as dst:
                dst.write(MAGIC+struct.pack("<II",len(entries),index_size))
                for r in records: dst.write(r)
                dst.write(b"\0"*((-dst.tell())%SECTOR))
                for start,count in copies:
                    f.seek(start)
                    while count:
                        data=f.read(min(count,1024*1024))
                        if not data: raise ValueError("short source read")
                        dst.write(data); count-=len(data)
                    dst.write(b"\0"*((-dst.tell())%SECTOR))
            os.replace(tmp,output)
        finally:
            if tmp.exists(): tmp.unlink()
    return len(entries)

def pack_metadata_plan(path, limit=16):
    """Rank already indexed small and adjacent files by block locality."""
    from collections import Counter
    scores=Counter()
    with Path(path).open("rb") as f:
        magic,count,index_size=struct.unpack("<8sII",f.read(16))
        if magic!=MAGIC or index_size>16*1024*1024 or count>99999:
            raise ValueError("invalid pack")
        for _ in range(count):
            n,d,lba,size=struct.unpack("<IIII",f.read(16))
            if not 0<n<=1024: raise ValueError("invalid pack name")
            f.seek(n,1)
            if not d and 0<size<=128*1024:
                for block in range(lba*SECTOR//32768,(lba*SECTOR+size-1)//32768+1):
                    scores[block]+=1
    return sorted(b for b,_ in sorted(scores.items(),key=lambda x:(-x[1],x[0]))[:limit])
