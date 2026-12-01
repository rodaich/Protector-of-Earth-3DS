#!/usr/bin/env python3
"""Conservative PSP PRX/ELF inspector. No decryption, disassembly or emulation."""
from __future__ import annotations

import argparse
import hashlib
import json
import struct
import sys
from collections import Counter
from pathlib import Path

ELF_MAGIC = b"\x7fELF"
SHT_SYMTAB, SHT_DYNSYM, SHT_REL, SHT_RELA, SHT_NOBITS = 2, 11, 9, 4, 8
SHT_PSP_REL = 0x700000A0
MACHINE_NAMES = {8: "MIPS", 40: "ARM", 183: "AArch64"}

PSP_RELOCATION_NAMES = {
    0: "R_MIPS_NONE", 1: "R_MIPS_16", 2: "R_MIPS_32",
    4: "R_MIPS_26", 5: "R_MIPS_HI16", 6: "R_MIPS_LO16",
    7: "R_MIPS_GPREL16", 13: "R_MIPS_X_HI16", 14: "R_MIPS_X_LO16",
}


def analyze_psp_relocations(entries: list[dict]) -> dict:
    """Summarize PSP segment fields and conservative HI16/LO16 pairing candidates.

    This is inventory only: no instruction words or addresses are modified.
    The scan looks beyond intervening HI16 records for a later LO16 or R_MIPS_16.
    """
    type_counts = Counter(entry["type"] for entry in entries)
    target_segments = Counter(entry["target_segment"] for entry in entries)
    relative_segments = Counter(entry["relative_segment"] for entry in entries)
    pairs = []
    unpaired_hi16 = []
    lo_candidates = type_counts.get(6, 0)
    next_low = None
    for entry in reversed(entries):
        if entry["type"] in (1, 6):
            next_low = entry
            continue
        if entry["type"] != 5:
            continue
        if next_low is None:
            unpaired_hi16.append(entry["index"])
            continue
        pairs.append({
            "hi16_index": entry["index"], "lo16_index": next_low["index"],
            "lo16_type": PSP_RELOCATION_NAMES.get(next_low["type"], "UNKNOWN"),
            "segment_fields_match": (
                entry["target_segment"] == next_low["target_segment"]
                and entry["relative_segment"] == next_low["relative_segment"]
            ),
        })
    pairs.sort(key=lambda pair: pair["hi16_index"])
    unpaired_hi16.sort()
    return {
        "type_name_counts": {
            PSP_RELOCATION_NAMES.get(kind, f"R_MIPS_UNKNOWN_{kind}"): count
            for kind, count in sorted(type_counts.items())
        },
        "target_segment_counts": dict(sorted(target_segments.items())),
        "relative_segment_counts": dict(sorted(relative_segments.items())),
        "hi16_count": type_counts.get(5, 0),
        "lo16_count": lo_candidates,
        "hi16_pair_candidate_count": len(pairs),
        "hi16_pair_segment_mismatch_count": sum(
            1 for pair in pairs if not pair["segment_fields_match"]
        ),
        "hi16_without_later_lo16_count": len(unpaired_hi16),
        "hi16_pair_samples": pairs[:12],
        "unpaired_hi16_index_samples": unpaired_hi16[:12],
        "application_performed": False,
    }
SECTION_TYPE_NAMES = {
    0: "NULL", 1: "PROGBITS", 2: "SYMTAB", 3: "STRTAB", 4: "RELA",
    5: "HASH", 6: "DYNAMIC", 7: "NOTE", 8: "NOBITS", 9: "REL", 11: "DYNSYM",
}


class ParseError(ValueError):
    pass


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def checked_slice(data: bytes, offset: int, size: int, label: str) -> bytes:
    if offset < 0 or size < 0 or offset > len(data) or size > len(data) - offset:
        raise ParseError(f"{label} fora dos limites do arquivo (offset={offset}, size={size})")
    return data[offset:offset + size]


def c_string(table: bytes, offset: int) -> str:
    if offset < 0 or offset >= len(table):
        return ""
    end = table.find(b"\0", offset)
    if end < 0:
        end = len(table)
    return table[offset:end].decode("utf-8", "replace")


def resolve_section_pointer(pointer: int, size: int, sections: list[tuple], data: bytes):
    """Resolve a PSP pointer only when exactly one nonzero-address section contains it."""
    if pointer == 0:
        return None
    matches = []
    for index, section in enumerate(sections):
        _name, stype, _flags, addr, offset, section_size, _link, _info, _align, _entsize = section
        if addr and addr <= pointer <= addr + section_size and size <= addr + section_size - pointer:
            if stype != SHT_NOBITS:
                matches.append((index, offset + pointer - addr))
    if len(matches) != 1:
        return None
    index, file_offset = matches[0]
    checked_slice(data, file_offset, size, "ponteiro PSP")
    return {"section_index": index, "file_offset": file_offset,
            "section_end_offset": sections[index][4] + sections[index][5]}


def read_section_c_string(data: bytes, location: dict | None) -> str | None:
    """Read a NUL-terminated string without crossing its containing ELF section."""
    if location is None:
        return None
    start = location["file_offset"]
    end = location["section_end_offset"]
    terminator = data.find(b"\0", start, end)
    if terminator < 0:
        return None
    return data[start:terminator].decode("utf-8", "replace")


def inspect_import_stub_table(data: bytes, location: dict | None,
                             stub_pointer: int, function_count: int) -> list[dict]:
    """Inventory import stub instructions; only label exact jr-ra/syscall pairs."""
    if location is None or function_count <= 0:
        return []
    entries = []
    for index in range(function_count):
        offset = location["file_offset"] + index * 8
        first, second = struct.unpack_from("<II", data, offset)
        is_jr_ra = first == 0x03E00008
        is_syscall = (second & 0xFC00003F) == 0x0000000C
        entries.append({
            "index": index,
            "stub_address": hex(stub_pointer + index * 8),
            "instruction_words": [hex(first), hex(second)],
            "jr_ra_syscall_pair": is_jr_ra and is_syscall,
            "syscall_code": hex((second >> 6) & 0xFFFFF) if is_jr_ra and is_syscall else None,
            "encoding_note": "Exact MIPS jr $ra; syscall pair" if is_jr_ra and is_syscall
                             else "Unrecognized import stub encoding; raw words preserved",
        })
    return entries


def summarize_syscall_bindings(imports: list[dict]) -> dict:
    """Build a conservative syscall-code inventory keyed by module/library and NID."""
    bindings = []
    by_code: dict[str, list[dict]] = {}
    for library in imports:
        library_name = library.get("library_name")
        nids = library.get("nids", [])
        for stub in library.get("function_stubs", []):
            index = stub.get("index", -1)
            if not stub.get("jr_ra_syscall_pair") or index < 0 or index >= len(nids):
                continue
            if nids[index].get("kind") != "function":
                continue
            item = {
                "library_name": library_name,
                "nid": nids[index]["nid"],
                "stub_address": stub["stub_address"],
                "syscall_code": stub["syscall_code"],
                "library_name_resolved": library_name is not None,
            }
            bindings.append(item)
            by_code.setdefault(item["syscall_code"], []).append(item)
    conflicts = [
        {"syscall_code": code, "bindings": entries,
         "note": "Código de syscall repetido; não resolver automaticamente."}
        for code, entries in sorted(by_code.items()) if len(entries) > 1
    ]
    return {
        "bindings": bindings,
        "binding_count": len(bindings),
        "duplicate_syscall_code_count": len(conflicts),
        "duplicate_syscall_codes": conflicts,
        "automatic_hle_resolution_enabled": False,
    }


def decode_psp_imports(data: bytes, sections: list[tuple], section_names: bytes) -> list[dict]:
    """Decode the 20-byte base SceLibraryStubTable records in .lib.stub."""
    imports = []
    for section_index, section in enumerate(sections):
        name_off, stype, _flags, _addr, offset, size, _link, _info, _align, _entsize = section
        name = c_string(section_names, name_off)
        if name.lower() != ".lib.stub" or stype == SHT_NOBITS:
            continue
        blob = checked_slice(data, offset, size, f"tabela {name}")
        cursor = 0
        while cursor + 20 <= len(blob):
            record = blob[cursor:cursor + 20]
            libname_ptr = struct.unpack_from("<I", record, 0)[0]
            version = [record[4], record[5]]
            attribute = struct.unpack_from("<H", record, 6)[0]
            length_words, variable_count, function_count = struct.unpack_from("<BBH", record, 8)
            if length_words < 5:
                imports.append({"section": name, "record_offset": hex(offset + cursor),
                    "warning": f"comprimento de stub inválido: {length_words} palavras"})
                break
            record_size = length_words * 4
            if record_size > len(blob) - cursor:
                imports.append({"section": name, "record_offset": hex(offset + cursor),
                    "warning": "registro ultrapassa os limites da seção .lib.stub"})
                break
            nid_ptr, stub_ptr = struct.unpack_from("<II", record, 12)
            vstub_ptr = struct.unpack_from("<I", record, 20)[0] if record_size >= 24 else 0
            total_nids = function_count + variable_count
            name_location = resolve_section_pointer(libname_ptr, 1, sections, data)
            nid_location = resolve_section_pointer(nid_ptr, total_nids * 4, sections, data) if total_nids else None
            stub_location = resolve_section_pointer(stub_ptr, function_count * 8, sections, data) if function_count else None
            vstub_location = resolve_section_pointer(vstub_ptr, variable_count * 8, sections, data) if variable_count and vstub_ptr else None
            library_name = read_section_c_string(data, name_location)
            stub_entries = inspect_import_stub_table(data, stub_location, stub_ptr, function_count)
            nids = []
            if nid_location:
                values = struct.unpack_from("<" + "I" * total_nids, data, nid_location["file_offset"])
                for index, nid in enumerate(values):
                    nids.append({"kind": "function" if index < function_count else "variable", "nid": hex(nid)})
            imports.append({
                "section": name, "record_offset": hex(offset + cursor), "record_size": record_size,
                "library_name": library_name, "library_name_pointer": hex(libname_ptr),
                "version": version, "attribute": hex(attribute),
                "function_count": function_count, "variable_count": variable_count,
                "nid_table_pointer": hex(nid_ptr), "stub_table_pointer": hex(stub_ptr),
                "variable_stub_table_pointer": hex(vstub_ptr), "nids": nids,
                "function_stubs": stub_entries,
                "pointers_resolved": {"library_name": name_location is not None,
                    "nid_table": nid_location is not None,
                    "function_stub_table": stub_location is not None,
                    "variable_stub_table": vstub_location is not None if variable_count else None},
                "note": "NIDs são valores brutos; resolução para nomes requer catálogo de NIDs."
            })
            cursor += record_size
    return imports



def decode_psp_exports(data: bytes, sections: list[tuple], section_names: bytes) -> list[dict]:
    """Decode 16-byte and extended SceLibraryEntryTable records in .lib.ent."""
    exports = []
    for section_index, section in enumerate(sections):
        name_off, stype, _flags, _addr, offset, size, _link, _info, _align, _entsize = section
        name = c_string(section_names, name_off)
        if name.lower() != ".lib.ent" or stype == SHT_NOBITS:
            continue
        blob = checked_slice(data, offset, size, f"tabela {name}")
        cursor = 0
        while cursor + 16 <= len(blob):
            record = blob[cursor:cursor + 16]
            libname_ptr = struct.unpack_from("<I", record, 0)[0]
            version = [record[4], record[5]]
            attribute = struct.unpack_from("<H", record, 6)[0]
            length_words, variable_count, function_count = struct.unpack_from("<BBH", record, 8)
            if length_words < 4:
                exports.append({"section": name, "record_offset": hex(offset + cursor),
                    "warning": f"comprimento de export inválido: {length_words} palavras"})
                break
            record_size = length_words * 4
            if record_size > len(blob) - cursor:
                exports.append({"section": name, "record_offset": hex(offset + cursor),
                    "warning": "registro ultrapassa os limites da seção .lib.ent"})
                break
            entry_ptr = struct.unpack_from("<I", record, 12)[0]
            total = function_count + variable_count
            name_location = resolve_section_pointer(libname_ptr, 1, sections, data)
            entry_location = resolve_section_pointer(entry_ptr, total * 8, sections, data) if total else None
            library_name = read_section_c_string(data, name_location)
            entries = []
            if entry_location:
                values = struct.unpack_from("<" + "I" * (total * 2), data, entry_location["file_offset"])
                nids, addresses = values[:total], values[total:]
                for index, (nid, address) in enumerate(zip(nids, addresses)):
                    entries.append({"kind": "function" if index < function_count else "variable",
                        "nid": hex(nid), "address": hex(address)})
            exports.append({
                "section": name, "record_offset": hex(offset + cursor), "record_size": record_size,
                "library_name": library_name, "library_name_pointer": hex(libname_ptr),
                "version": version, "attribute": hex(attribute),
                "function_count": function_count, "variable_count": variable_count,
                "entry_table_pointer": hex(entry_ptr), "entries": entries,
                "pointers_resolved": {"library_name": name_location is not None,
                    "entry_table": entry_location is not None},
                "note": "NIDs e endereços exportados são valores brutos; nomes exigem catálogo PSP."
            })
            cursor += record_size
    return exports


def inspect_elf(data: bytes) -> dict:
    if len(data) < 16 or data[:4] != ELF_MAGIC:
        raise ParseError("assinatura ELF ausente")
    elf_class, encoding = data[4], data[5]
    if elf_class not in (1, 2):
        raise ParseError(f"classe ELF inválida: {elf_class}")
    if elf_class == 2:
        return {"format": "ELF", "class": elf_class, "endianness_id": encoding,
                "supported": False, "reason": "Este analisador inicial suporta somente ELF32."}
    if encoding not in (1, 2):
        raise ParseError(f"identificador de endianness ELF inválido: {encoding}")
    endian = "<" if encoding == 1 else ">"
    if len(data) < 52:
        raise ParseError("cabeçalho ELF32 truncado")
    (etype, machine, version, entry, phoff, shoff, flags, ehsize,
     phentsize, phnum, shentsize, shnum, shstrndx) = struct.unpack_from(endian + "HHIIIIIHHHHHH", data, 16)
    if ehsize < 52:
        raise ParseError(f"e_ehsize inválido: {ehsize}")

    segments = []
    if phnum:
        if phentsize < 32:
            raise ParseError(f"e_phentsize inválido: {phentsize}")
        for index in range(phnum):
            off = phoff + index * phentsize
            raw = checked_slice(data, off, 32, f"program header {index}")
            p_type, p_offset, vaddr, paddr, filesz, memsz, p_flags, align = struct.unpack(endian + "IIIIIIII", raw)
            checked_slice(data, p_offset, filesz, f"segmento {index}")
            segments.append({"index": index, "type": hex(p_type), "offset": hex(p_offset),
                "vaddr": hex(vaddr), "paddr": hex(paddr), "file_size": filesz,
                "memory_size": memsz, "flags": hex(p_flags), "alignment": hex(align)})

    raw_sections = []
    if shnum:
        if shentsize < 40:
            raise ParseError(f"e_shentsize inválido: {shentsize}")
        for index in range(shnum):
            off = shoff + index * shentsize
            raw = checked_slice(data, off, 40, f"section header {index}")
            fields = struct.unpack(endian + "IIIIIIIIII", raw)
            if fields[1] != SHT_NOBITS:
                checked_slice(data, fields[4], fields[5], f"seção {index}")
            raw_sections.append(fields)

    names = b""
    if raw_sections and shstrndx < len(raw_sections):
        sh = raw_sections[shstrndx]
        names = checked_slice(data, sh[4], sh[5], "section-name string table")
    elif raw_sections and shstrndx != 0:
        raise ParseError("e_shstrndx aponta para seção inexistente")

    sections, relocations, symbol_tables, import_candidates = [], [], [], []
    for index, sh in enumerate(raw_sections):
        name_off, stype, sflags, addr, offset, size, link, info, align, entsize = sh
        name = c_string(names, name_off)
        sections.append({"index": index, "name": name, "type": SECTION_TYPE_NAMES.get(stype, hex(stype)),
            "flags": hex(sflags), "address": hex(addr), "offset": hex(offset), "size": size,
            "link": link, "info": info, "alignment": align, "entry_size": entsize})

        if stype in (SHT_SYMTAB, SHT_DYNSYM):
            minimum = 16
            if entsize and entsize < minimum:
                raise ParseError(f"tamanho de entrada de símbolos inválido na seção {name or index}")
            stride = entsize or minimum
            if size % stride:
                sections[-1]["warning"] = "tamanho da tabela não é múltiplo do entry_size"
            symbol_tables.append({"section": name, "count": size // stride, "entry_size": stride,
                                  "linked_string_table_section": link})

        if stype in (SHT_REL, SHT_RELA, SHT_PSP_REL):
            minimum = 12 if stype == SHT_RELA else 8
            if entsize and entsize < minimum:
                raise ParseError(f"entry_size de relocation inválido na seção {name or index}")
            stride = entsize or minimum
            if size % stride:
                raise ParseError(f"tabela de relocation {name or index} tem tamanho inconsistente")
            counts, samples = Counter(), []
            raw = checked_slice(data, offset, size, f"relocations {name or index}")
            psp_entries = []
            for pos in range(0, size, stride):
                if stype == SHT_RELA:
                    r_offset, r_info, addend = struct.unpack_from(endian + "IIi", raw, pos)
                    r_type, sym_index = r_info & 0xFF, r_info >> 8
                else:
                    r_offset, r_info = struct.unpack_from(endian + "II", raw, pos)
                    addend = None
                    if stype == SHT_PSP_REL:
                        # Low nibble is the MIPS type; upper bytes carry segment fields.
                        r_type, sym_index = r_info & 0x0F, None
                        psp_entries.append({
                            "index": pos // stride, "offset": r_offset, "raw_info": r_info,
                            "type": r_type, "target_segment": (r_info >> 8) & 0xFF,
                            "relative_segment": (r_info >> 16) & 0xFF,
                            "reserved": (r_info >> 24) & 0xFF,
                        })
                    else:
                        r_type, sym_index = r_info & 0xFF, r_info >> 8
                counts[str(r_type)] += 1
                if len(samples) < 8:
                    sample = {"offset": hex(r_offset), "type": r_type, "addend": addend,
                              "raw_info": hex(r_info)}
                    if stype == SHT_PSP_REL:
                        sample.update({"type_name": PSP_RELOCATION_NAMES.get(r_type, "UNKNOWN"),
                                       "target_segment": (r_info >> 8) & 0xFF,
                                       "relative_segment": (r_info >> 16) & 0xFF})
                    if sym_index is not None:
                        sample["symbol_index"] = sym_index
                    samples.append(sample)
            table = {"section": name, "kind": "PSP_REL" if stype == SHT_PSP_REL else ("REL" if stype == SHT_REL else "RELA"),
                "format_assumption": ("PSP PRX SHT_PSP_REL: 8-byte r_offset/r_info records; low nibble is the MIPS type, bits 8..15 and 16..23 are segment fields when present."
                                      if stype == SHT_PSP_REL else "ELF32 REL/RELA encoding."),
                "target_section_index": info, "symbol_table_section_index": link,
                "entry_count": size // stride,
                "relocation_type_counts": dict(sorted(counts.items(), key=lambda item: int(item[0]))),
                "samples": samples}
            if stype == SHT_PSP_REL:
                table["psp_relocation_analysis"] = analyze_psp_relocations(psp_entries)
            relocations.append(table)

        if "lib.stub" in name.lower() or "lib.ent" in name.lower():
            blob = checked_slice(data, offset, size, f"import/export candidate {name}")
            import_candidates.append({"section": name, "size": size, "preview_hex": blob[:96].hex(),
                "note": "Bytes preservados; .lib.stub e .lib.ent também são analisados estruturalmente."})

    psp_imports = decode_psp_imports(data, raw_sections, names)
    psp_syscalls = summarize_syscall_bindings(psp_imports)
    psp_exports = decode_psp_exports(data, raw_sections, names)
    return {"format": "ELF32", "supported": True,
        "endianness": "little" if encoding == 1 else "big", "type": hex(etype),
        "machine_id": machine, "machine_name": MACHINE_NAMES.get(machine, "unknown"),
        "version": version, "entry_point": hex(entry), "flags": hex(flags),
        "program_header_count": phnum, "section_header_count": shnum, "segments": segments,
        "sections": sections, "symbol_tables": symbol_tables, "relocation_tables": relocations,
        "relocation_total": sum(x["entry_count"] for x in relocations),
        "psp_import_export_candidates": import_candidates,
        "psp_imports": psp_imports,
        "psp_import_library_count": len(psp_imports),
        "psp_syscall_bindings": psp_syscalls,
        "psp_exports": psp_exports,
        "psp_export_library_count": len(psp_exports),
        "limitations": [
            "Não descriptografa EBOOT.BIN ou módulos PRX.",
            "Não resolve NIDs para nomes; as tabelas .lib.stub/.lib.ent foram exercitadas no BOOT.BIN fornecido, mas a semântica das relocations ainda não é aplicada.",
            "Relocations PSP são inventariadas por tipo e campos de segmento; pares HI16/LO16 são candidatos estruturais, não uma aplicação.",
            "Não aplica relocations nem desassembla instruções; os bytes originais permanecem intactos.",
        ]}


def inspect_file(path: Path) -> dict:
    data = path.read_bytes()
    result = {"file": str(path), "size_bytes": len(data), "sha256": sha256_bytes(data)}
    if data.startswith(ELF_MAGIC):
        result["container"] = "ELF"
        result["elf"] = inspect_elf(data)
    elif data.startswith(b"~PSP"):
        result["container"] = "PSP_SCE_PRX"
        result["note"] = "Contêiner PSP reconhecido pela assinatura; cabeçalho e payload não são descriptografados."
    else:
        result["container"] = "unknown"
        result["first_16_bytes_hex"] = data[:16].hex()
    return result


def compare_files(left: Path, right: Path) -> dict:
    a, b = left.read_bytes(), right.read_bytes()
    common = min(len(a), len(b))
    first = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), None)
    different = sum(x != y for x, y in zip(a, b))
    return {"left": str(left), "right": str(right), "left_size": len(a), "right_size": len(b),
        "size_delta_right_minus_left": len(b) - len(a),
        "common_prefix_length": first if first is not None else common,
        "first_difference_offset": first, "different_bytes_in_common_length": different,
        "left_sha256": sha256_bytes(a), "right_sha256": sha256_bytes(b), "same_content": a == b}


def main() -> int:
    parser = argparse.ArgumentParser(description="Inspeciona ELF32/PRX PSP sem modificar os arquivos.")
    parser.add_argument("files", nargs="+", help="Um ou mais arquivos PSP/ELF.")
    parser.add_argument("--compare", nargs=2, metavar=("LEFT", "RIGHT"), help="Compara dois arquivos byte a byte.")
    parser.add_argument("--json", dest="json_path", help="Grava o relatório JSON neste caminho.")
    args = parser.parse_args()
    try:
        reports = [inspect_file(Path(name)) for name in args.files]
        comparison = compare_files(*(Path(x) for x in args.compare)) if args.compare else None
        output = {"files": reports, "comparison": comparison}
    except (OSError, ParseError, struct.error) as exc:
        print(f"erro: {exc}", file=sys.stderr)
        return 2
    rendered = json.dumps(output, indent=2, ensure_ascii=False)
    if args.json_path:
        Path(args.json_path).write_text(rendered + "\n", encoding="utf-8")
    print(rendered)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
