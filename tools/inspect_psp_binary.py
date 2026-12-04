"""Conservative static inspector for PSP EBOOT/PRX binaries.

This module never decrypts or executes code. It identifies ELF32/MIPS images,
PSP PBP wrappers and common encrypted PRX headers, then reports structures
that are safe to parse. Unknown/encrypted formats are explicitly unresolved.
"""
from __future__ import annotations
from pathlib import Path
import struct

class PspBinaryError(ValueError): pass

def inspect_psp_binary(path: Path) -> dict:
    raw=Path(path).read_bytes()
    result={"file":Path(path).name,"size":len(raw),"format":"unknown","architecture":None,
            "encrypted":None,"loadable":False,"segments":[],"sections":[],"warnings":[]}
    if raw[:4]==b"\x00PBP":
        if len(raw)<40: raise PspBinaryError("PBP header truncated")
        version=struct.unpack_from("<I",raw,4)[0]
        offsets=list(struct.unpack_from("<8I",raw,8))
        if any(x<40 or x>len(raw) for x in offsets) or offsets!=sorted(offsets):
            raise PspBinaryError("PBP offsets invalid")
        result.update(format="PSP_PBP",pbp_version=version,
                      pbp_sections=dict(zip(("param_sfo","icon0","icon1","pic0","pic1","snd0","data_psp","data_psar"),offsets)))
        if offsets[6]<len(raw) and raw[offsets[6]:offsets[6]+4]==b"\x7ePSP":
            result["embedded_psp_header_offset"]=offsets[6]
        return result
    if raw[:4]==b"\x7ePSP":
        if len(raw)<0x150: raise PspBinaryError("PSP PRX header truncated")
        result.update(format="PSP_PRX",encrypted=None,protection_status="undetermined",
                      prx_header_version=struct.unpack_from("<I",raw,4)[0],
                      module_attribute=struct.unpack_from("<H",raw,6)[0],
                      module_version=raw[8:10].hex(),
                      module_name=raw[10:0x1a].split(b"\0",1)[0].decode("ascii","replace"),
                      payload_offset=0x150,
                      warnings=["PSP PRX signature detected. The payload protection/decryption state is undetermined; ELF parsing is not attempted without a verified decrypted ELF."])
        return result
    if raw[:4]!=b"\x7fELF":
        result["warnings"].append("No PBP, PSP PRX or ELF signature recognized.")
        return result
    if len(raw)<52: raise PspBinaryError("ELF32 header truncated")
    ident=raw[:16]
    if ident[4]!=1 or ident[5]!=1:
        raise PspBinaryError("Only ELF32 little-endian is supported by this inspector.")
    fields=struct.unpack_from("<HHIIIIIHHHHHH",raw,16)
    etype,machine,version,entry,phoff,shoff,flags,ehsize,phentsize,phnum,shentsize,shnum,shstrndx=fields
    if ehsize<52 or ehsize>len(raw): raise PspBinaryError("Invalid ELF header size")
    if phnum>4096 or shnum>8192 or (phnum and phentsize<32) or (shnum and shentsize<40):
        raise PspBinaryError("ELF table counts or entry sizes exceed safe limits")
    if phoff+phnum*phentsize>len(raw) or shoff+shnum*shentsize>len(raw):
        raise PspBinaryError("ELF program/section table exceeds file bounds")
    segments=[]
    for i in range(phnum):
        off=phoff+i*phentsize
        p_type,p_offset,p_vaddr,p_paddr,p_filesz,p_memsz,p_flags,p_align=struct.unpack_from("<8I",raw,off)
        if p_offset+p_filesz>len(raw) or p_filesz>p_memsz:
            raise PspBinaryError(f"Invalid ELF load segment {i}")
        segments.append({"type":p_type,"offset":p_offset,"vaddr":p_vaddr,"filesz":p_filesz,"memsz":p_memsz,"flags":p_flags,"align":p_align})
    sections=[]
    shdrs=[]
    for i in range(shnum):
        off=shoff+i*shentsize
        row=struct.unpack_from("<10I",raw,off)
        shdrs.append(row)
        name_idx,stype,sflags,saddr,soff,ssize,link,info,align,entsize=row
        if stype!=8 and soff+ssize>len(raw): raise PspBinaryError(f"ELF section {i} exceeds file bounds")
        sections.append({"index":i,"name_offset":name_idx,"type":stype,"addr":saddr,"offset":soff,"size":ssize,"link":link,"entsize":entsize})
    if shstrndx not in (0, 0xffff) and shstrndx >= shnum:
        raise PspBinaryError("ELF section-name string table index is out of range")
    if shstrndx not in (0, 0xffff):
        name_table_section = sections[shstrndx]
        if name_table_section["type"] != 3:  # SHT_STRTAB
            raise PspBinaryError("ELF section-name table is not SHT_STRTAB")
        table = raw[name_table_section["offset"]:name_table_section["offset"]+name_table_section["size"]]
        for sec in sections:
            n=sec["name_offset"]
            if n == 0:
                sec["name"] = ""
            elif n >= len(table):
                raise PspBinaryError(f"ELF section {sec['index']} name offset exceeds string table")
            else:
                end=table.find(b"\0",n)
                if end < 0:
                    raise PspBinaryError(f"ELF section {sec['index']} name is not NUL-terminated")
                sec["name"]=table[n:end].decode("ascii","replace")
    symbols=[]
    relocations=[]
    import_sections=[]
    for sec in sections:
        if sec.get("name","") in (".lib.stub",".lib.ent",".rodata.sceModuleInfo",".sceStub.text",".sceStub.rodata"):
            import_sections.append({"name":sec["name"],"offset":sec["offset"],"size":sec["size"]})
        if sec["type"] in (2,11):
            if sec["link"]>=len(shdrs) or sec["entsize"]<16 or sec["entsize"]==0:
                raise PspBinaryError("Invalid ELF symbol table linkage/entry size")
            strrow=shdrs[sec["link"]]
            if strrow[1] != 3:  # SHT_STRTAB
                raise PspBinaryError("ELF symbol table does not link to SHT_STRTAB")
            strings=raw[strrow[4]:strrow[4]+strrow[5]]
            if sec["size"]%sec["entsize"]:
                raise PspBinaryError("ELF symbol table size is not entry-aligned")
            for pos in range(sec["offset"],sec["offset"]+sec["size"],sec["entsize"]):
                name_off,value,size,info,other,shndx=struct.unpack_from("<IIIBBH",raw,pos)
                if name_off>=len(strings): name=""
                else:
                    end=strings.find(b"\0",name_off)
                    if end < 0:
                        raise PspBinaryError("ELF symbol name is not NUL-terminated")
                    name=strings[name_off:end].decode("ascii","replace")
                if name:
                    symbols.append({"name":name,"value":value,"size":size,"binding":info>>4,"type":info&15,"section_index":shndx})
        if sec["type"] in (4,9):
            entry_size=12 if sec["type"]==4 else 8
            if sec["entsize"] not in (0,entry_size) or sec["size"]%entry_size:
                raise PspBinaryError("Invalid MIPS relocation table size")
            for pos in range(sec["offset"],sec["offset"]+sec["size"],entry_size):
                address,info=struct.unpack_from("<II",raw,pos)
                addend=struct.unpack_from("<i",raw,pos+8)[0] if sec["type"]==4 else None
                relocations.append({"section_index":sec["index"],"offset":address,"symbol_index":info>>8,
                                    "type":info&0xff,"addend":addend})
    result.update(format="ELF32",architecture="MIPS" if machine==8 else f"EM_{machine}",
                  elf_type=etype,elf_type_name={2:"ET_EXEC",3:"ET_DYN",0xFFA0:"ET_SCE_PRX"}.get(etype,f"ET_{etype}"),
                  psp_prx_elf=etype==0xFFA0,entry=entry,flags=f"0x{flags:08x}",encrypted=False,
                  loadable=machine==8 and bool(segments),execution_ready=False,
                  segments=segments, sections=sections,
                  symbols=symbols, relocations=relocations, psp_import_sections=import_sections)
    if machine!=8: result["warnings"].append("ELF machine is not EM_MIPS.")
    if machine==8 and etype in (3,0xFFA0): result["warnings"].append("PSP relocatable/PRX ELF requires validated relocations, imports/NIDs and runtime initialization before execution; load segments alone do not make it runnable.")
    if not segments: result["warnings"].append("No program segments found.")
    return result
