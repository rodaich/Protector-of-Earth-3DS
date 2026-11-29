#!/usr/bin/env python3
"""
PSP Game Scanner - inventário local e relatório preliminar para PSP2CTR.
Uso:
  python psp_game_scanner.py "/caminho/para/PSP_GAME" --out psp_scan
Não modifica os arquivos de origem. Usa apenas a biblioteca padrão do Python.
"""
import argparse, hashlib, json, os, struct, sys
from pathlib import Path
from collections import Counter

MAGIC_TYPES = [
    (b"\x7fELF", "ELF"),
    (b"~PSP", "PSP_SCE_PRX"),
    (b"RIFF", "RIFF_container"),
    (b"OggS", "OGG"),
    (b"ID3", "MP3_ID3"),
    (b"\xff\xfb", "MP3_frame"),
    (b"\xff\xf3", "MP3_frame"),
    (b"\xff\xf2", "MP3_frame"),
    (b"PSMF", "PSMF_video"),
    (b"TIM2", "TIM2_texture"),
    (b"GIM", "GIM_texture"),
    (b"PNG", "PNG"),
    (b"\x89PNG\r\n\x1a\n", "PNG"),
    (b"DDS ", "DDS_texture"),
]
ASSET_EXTS = {
    ".gim":"texture_candidate", ".tm2":"texture_candidate",
    ".png":"image", ".jpg":"image", ".jpeg":"image",
    ".wav":"audio", ".at3":"audio_atrac3_candidate",
    ".mp3":"audio", ".ogg":"audio", ".vag":"audio_psp_candidate",
    ".pmf":"video_psp_candidate", ".mp4":"video",
    ".sfo":"psp_metadata", ".prx":"psp_module_candidate",
    ".bin":"binary", ".dat":"data", ".pak":"archive_candidate",
    ".idx":"index_candidate", ".mdl":"model_candidate",
    ".obj":"model", ".smd":"model", ".lua":"script",
}

def sha256_file(path):
    h=hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda:f.read(1024*1024), b""):
            h.update(chunk)
    return h.hexdigest()

def detect_magic(head):
    for magic, label in MAGIC_TYPES:
        if head.startswith(magic):
            return label
    return "unknown"

def parse_elf(path):
    data=path.read_bytes()
    if len(data)<52 or data[:4] != b"\x7fELF":
        return None
    ident=data[:16]
    cls, endian=ident[4], ident[5]
    if cls != 1 or endian != 1:
        return {"format":"ELF","class":cls,"endianness":endian,
                "note":"Este scanner detalha apenas ELF32 little-endian."}
    try:
        vals=struct.unpack_from("<HHIIIIIHHHHHH",data,16)
        etype,machine,version,entry,phoff,shoff,flags,ehsize,phentsize,phnum,shentsize,shnum,shstrndx=vals
        sections=[]
        raw=[]
        for i in range(shnum):
            off=shoff+i*shentsize
            if off+40>len(data): break
            raw.append(struct.unpack_from("<IIIIIIIIII",data,off))
        names=b""
        if shstrndx < len(raw):
            s=raw[shstrndx]
            if s[4]+s[5] <= len(data):
                names=data[s[4]:s[4]+s[5]]
        for s in raw:
            n=s[0]
            end=names.find(b"\0",n) if n<len(names) else -1
            name=names[n:end].decode("ascii","replace") if end>=0 else ""
            sections.append({
                "name":name, "type":hex(s[1]), "flags":hex(s[2]),
                "address":hex(s[3]), "file_offset":hex(s[4]),
                "size":s[5], "link":s[6], "info":s[7]
            })
        segments=[]
        for i in range(phnum):
            off=phoff+i*phentsize
            if off+32>len(data): break
            t,o,v,p,fs,ms,fl,al=struct.unpack_from("<IIIIIIII",data,off)
            segments.append({"type":hex(t),"offset":hex(o),"vaddr":hex(v),
                             "file_size":fs,"memory_size":ms,
                             "flags":hex(fl),"alignment":hex(al)})
        return {
            "format":"ELF32", "endianness":"little",
            "type":hex(etype), "machine_id":machine,
            "machine_name":{8:"MIPS",40:"ARM"}.get(machine,"unknown"),
            "entry_point":hex(entry), "flags":hex(flags),
            "program_header_count":phnum, "section_count":len(sections),
            "segments":segments, "sections":sections,
            "note":"Metadados ELF não provam que o binário esteja descriptografado ou pronto para execução."
        }
    except Exception as e:
        return {"format":"ELF","parse_error":str(e)}

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("root", help="Pasta PSP_GAME extraída ou diretório do jogo")
    ap.add_argument("--out",default="psp_scan",help="Diretório dos relatórios")
    args=ap.parse_args()
    root=Path(args.root).expanduser().resolve()
    out=Path(args.out).expanduser().resolve()
    if not root.is_dir():
        print(f"Erro: pasta não encontrada: {root}",file=sys.stderr); return 2
    out.mkdir(parents=True,exist_ok=True)
    files=[]; ext_counts=Counter(); magic_counts=Counter(); total=0
    exec_reports=[]
    for p in sorted(root.rglob("*")):
        if not p.is_file(): continue
        try:
            st=p.stat(); size=st.st_size
            with p.open("rb") as f: head=f.read(64)
            magic=detect_magic(head)
            ext=p.suffix.lower()
            item={"relative_path":str(p.relative_to(root)).replace(os.sep,"/"),
                  "size_bytes":size,"extension":ext or "(sem extensão)",
                  "detected_signature":magic,"sha256":sha256_file(p)}
            files.append(item); total+=size
            ext_counts[ext or "(sem extensão)"]+=1; magic_counts[magic]+=1
            if magic=="ELF" or p.name.upper() in ("BOOT.BIN","EBOOT.BIN"):
                elf=parse_elf(p)
                exec_reports.append({"file":item["relative_path"],
                                     "signature":magic,"elf_analysis":elf})
        except (OSError,PermissionError) as e:
            files.append({"relative_path":str(p),"error":str(e)})
    summary={
        "scanner":"PSP Game Scanner",
        "version":"0.1",
        "source_directory":str(root),
        "file_count":len(files),
        "total_bytes":total,
        "extension_counts":dict(ext_counts.most_common()),
        "signature_counts":dict(magic_counts.most_common()),
        "important_note":"Inventário e metadados preliminares. Não descriptografa PRX, não extrai ISO e não identifica NIDs de importação."
    }
    (out/"game_manifest.json").write_text(json.dumps({"summary":summary,"files":files},indent=2,ensure_ascii=False),encoding="utf-8")
    (out/"executable_report.json").write_text(json.dumps(exec_reports,indent=2,ensure_ascii=False),encoding="utf-8")
    (out/"asset_summary.json").write_text(json.dumps({
        "extension_counts":dict(ext_counts.most_common()),
        "signature_counts":dict(magic_counts.most_common()),
        "asset_candidates":[x for x in files if ASSET_EXTS.get(Path(x["relative_path"]).suffix.lower())]
    },indent=2,ensure_ascii=False),encoding="utf-8")
    print(f"Concluído: {len(files)} arquivos, {total:,} bytes.")
    print(f"Relatórios salvos em: {out}")
    print("Arquivos: game_manifest.json, executable_report.json, asset_summary.json")
    return 0

if __name__=="__main__":
    raise SystemExit(main())
