#!/usr/bin/env python3
"""Conservative PSP PRX loader for SHT_PSP_REL and PT_PSPREL1 relocations.

This creates a diagnostic, relocated PT_LOAD memory image. It does not execute
MIPS code, resolve imported NIDs, decrypt SCE containers, or claim PSP bootability.
Relocation behavior is cross-checked against PSP PRX conventions and PPSSPP's
ElfReader. PT_PSPREL2 is detected but not yet decoded.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import struct
import sys
from pathlib import Path

ELF_MAGIC = b"\x7fELF"
ET_SCE_PRX = 0xFFA0
EM_MIPS = 8
PT_LOAD = 1
PT_PSPREL1 = 0x700000A0
PT_PSPREL2 = 0x700000A1
SHT_PSP_REL = 0x700000A0

R_MIPS_NONE = 0
R_MIPS_16 = 1
R_MIPS_32 = 2
R_MIPS_26 = 4
R_MIPS_HI16 = 5
R_MIPS_LO16 = 6
R_MIPS_GPREL16 = 7
SUPPORTED = {R_MIPS_NONE, R_MIPS_16, R_MIPS_32, R_MIPS_26,
             R_MIPS_HI16, R_MIPS_LO16, R_MIPS_GPREL16}
NAMES = {0: "R_MIPS_NONE", 1: "R_MIPS_16", 2: "R_MIPS_32",
         4: "R_MIPS_26", 5: "R_MIPS_HI16", 6: "R_MIPS_LO16",
         7: "R_MIPS_GPREL16"}


class PrxLoadError(ValueError):
    pass


def _slice(data: bytes, offset: int, size: int, label: str) -> bytes:
    if offset < 0 or size < 0 or offset > len(data) or size > len(data) - offset:
        raise PrxLoadError(f"{label} is outside the ELF file")
    return data[offset:offset + size]


def _read_u32(buf: bytearray, offset: int) -> int:
    if offset < 0 or offset + 4 > len(buf):
        raise PrxLoadError("relocation read exceeds PT_LOAD memory")
    return struct.unpack_from("<I", buf, offset)[0]


def _write_u32(buf: bytearray, offset: int, value: int) -> None:
    if offset < 0 or offset + 4 > len(buf):
        raise PrxLoadError("relocation write exceeds PT_LOAD memory")
    struct.pack_into("<I", buf, offset, value & 0xFFFFFFFF)


def _sign16(value: int) -> int:
    value &= 0xFFFF
    return value - 0x10000 if value & 0x8000 else value


def _hi_lo(address: int) -> tuple[int, int]:
    low = _sign16(address)
    high = ((address - low) >> 16) & 0xFFFF
    return high, address & 0xFFFF


def _parse_elf(data: bytes):
    if len(data) < 52 or data[:4] != ELF_MAGIC:
        raise PrxLoadError("input is not a complete ELF32 image")
    if data[4] != 1 or data[5] != 1:
        raise PrxLoadError("only ELF32 little-endian is supported")
    e_type, machine, _version, entry, phoff, shoff, _flags, ehsize, phentsize, phnum, shentsize, shnum, shstrndx = struct.unpack_from(
        "<HHIIIIIHHHHHH", data, 16)
    if e_type != ET_SCE_PRX or machine != EM_MIPS:
        raise PrxLoadError(f"expected PSP EM_MIPS ET_SCE_PRX; got type={e_type:#x}, machine={machine}")
    if ehsize < 52 or (phnum and phentsize < 32) or (shnum and shentsize < 40):
        raise PrxLoadError("invalid ELF header entry sizes")
    if phnum > 4096 or shnum > 8192:
        raise PrxLoadError("ELF header count exceeds safety limit")
    phdrs = []
    for index in range(phnum):
        raw = _slice(data, phoff + index * phentsize, 32, f"program header {index}")
        phdrs.append(struct.unpack("<IIIIIIII", raw))
    shdrs = []
    for index in range(shnum):
        raw = _slice(data, shoff + index * shentsize, 40, f"section header {index}")
        shdrs.append(struct.unpack("<IIIIIIIIII", raw))
    return entry, phdrs, shdrs, shstrndx



def _apply_rel2(raw: bytes, relocation_segment: int,
                segment_bases: list[int | None],
                segments: dict[int, bytearray]) -> dict:
    """Apply a bounded PSP compressed REL2 relocation stream.

    The stream layout and state transitions are based on the documented PSP
    REL2 format and cross-checked against PPSSPP's ElfReader::LoadRelocations2.
    """
    if len(raw) < 4:
        raise PrxLoadError("PT_PSPREL2 header is truncated")
    flag_bits, type_bits = raw[2], raw[3]
    seg_bits = 1
    while (1 << seg_bits) < relocation_segment:
        seg_bits += 1
    if flag_bits > 8 or type_bits > 8 or flag_bits + seg_bits + type_bits > 16:
        raise PrxLoadError("PT_PSPREL2 has invalid packed field widths")
    offset_bits = 16 - flag_bits - seg_bits - type_bits
    cursor = 4

    def take(size: int, label: str) -> bytes:
        nonlocal cursor
        if size < 0 or cursor > len(raw) or size > len(raw) - cursor:
            raise PrxLoadError(f"PT_PSPREL2 truncated while reading {label}")
        value = raw[cursor:cursor + size]
        cursor += size
        return value

    flag_table_size = take(1, "flag table size")[0]
    if flag_table_size < 1:
        raise PrxLoadError("PT_PSPREL2 flag lookup table is empty")
    flag_table = bytes([flag_table_size]) + take(flag_table_size - 1, "flag table")
    type_table_size = take(1, "type table size")[0]
    if type_table_size < 1:
        raise PrxLoadError("PT_PSPREL2 type lookup table is empty")
    type_table = bytes([type_table_size]) + take(type_table_size - 1, "type table")

    flag_mask = (1 << flag_bits) - 1 if flag_bits else 0
    seg_mask = (1 << seg_bits) - 1
    type_mask = (1 << type_bits) - 1 if type_bits else 0
    offset_shift = flag_bits + seg_bits + type_bits
    off_segment: int | None = None
    rel_base = 0
    last_type = -1
    low_part = 0
    counts: dict[str, int] = {}
    applied = 0

    while cursor < len(raw):
        command = struct.unpack("<H", take(2, "relocation command"))[0]
        # REL2 packs the flag in the least-significant bits, followed by
        # segment, type, then the variable-width offset.
        flag_index = command & flag_mask if flag_bits else 0
        segment_index = (command >> flag_bits) & seg_mask
        type_index = (command >> (flag_bits + seg_bits)) & type_mask if type_bits else 0
        if flag_index >= len(flag_table) or type_index >= len(type_table):
            raise PrxLoadError("PT_PSPREL2 lookup index is outside its table")
        flag = flag_table[flag_index]
        kind = type_table[type_index]

        if (flag & 1) == 0:
            off_segment = segment_index
            if off_segment >= len(segment_bases) or segment_bases[off_segment] is None:
                raise PrxLoadError("PT_PSPREL2 selects an unloaded target segment")
            size_mode = flag & 0x06
            if size_mode == 0:
                rel_base = command >> (seg_bits + flag_bits)
            elif size_mode == 0x04:
                rel_base = struct.unpack("<I", take(4, "absolute relocation base"))[0]
            else:
                raise PrxLoadError("PT_PSPREL2 uses an invalid base-command size flag")
            continue

        if off_segment is None or off_segment >= len(segment_bases) or segment_bases[off_segment] is None:
            raise PrxLoadError("PT_PSPREL2 relocation has no valid target-segment base")
        if segment_index >= len(segment_bases) or segment_bases[segment_index] is None:
            raise PrxLoadError("PT_PSPREL2 relocation references an unloaded relative segment")
        relative_to = int(segment_bases[segment_index])
        size_mode = flag & 0x06
        if size_mode == 0:
            signed_command = command - 0x10000 if command & 0x8000 else command
            rel_base += signed_command >> offset_shift
        elif size_mode == 0x02:
            signed_command = command - 0x10000 if command & 0x8000 else command
            high = signed_command >> offset_shift
            low = struct.unpack("<H", take(2, "extended relocation offset"))[0]
            rel_base += (high << 16) | low
        elif size_mode == 0x04:
            rel_base = struct.unpack("<I", take(4, "full relocation offset"))[0]
        else:
            raise PrxLoadError("PT_PSPREL2 uses an invalid relocation size flag")

        target_base = int(segment_bases[off_segment])
        patch_address = target_base + rel_base
        patch_offset = patch_address - target_base
        image = segments[off_segment]
        if (patch_address & 3) or patch_offset < 0 or patch_offset + 4 > len(image):
            raise PrxLoadError("PT_PSPREL2 patch address is unaligned or outside PT_LOAD")

        low_mode = flag & 0x38
        if low_mode == 0:
            low_part = 0
        elif low_mode == 0x08:
            low_part = 0 if last_type != 4 else low_part
        elif low_mode == 0x10:
            low_part = struct.unpack("<h", take(2, "HI16 low-part addend"))[0]
        else:
            raise PrxLoadError("PT_PSPREL2 uses an invalid HI16 low-part mode")

        original = _read_u32(image, patch_offset)
        value = original
        if kind == 0:
            pass
        elif kind == 2:
            value = original + relative_to
        elif kind in (3, 6, 7):
            value = (original & 0xFC000000) | (((original & 0x03FFFFFF) + (relative_to >> 2)) & 0x03FFFFFF)
            if kind == 6:
                value = (value & 0x03FFFFFF) | 0x08000000
            elif kind == 7:
                value = (value & 0x03FFFFFF) | 0x0C000000
        elif kind == 4:
            address = (((original & 0xFFFF) << 16) + low_part + relative_to) & 0xFFFFFFFF
            if address & 0x8000:
                address = (address + 0x10000) & 0xFFFFFFFF
            value = (original & 0xFFFF0000) | ((address >> 16) & 0xFFFF)
        elif kind in (1, 5):
            value = (original & 0xFFFF0000) | (((original & 0xFFFF) + relative_to) & 0xFFFF)
        else:
            raise PrxLoadError(f"PT_PSPREL2 contains unsupported relocation type {kind}")
        _write_u32(image, patch_offset, value)
        counts[str(kind)] = counts.get(str(kind), 0) + 1
        applied += 1
        last_type = kind

    return {"source_kind": "program_header_rel2", "source_index": relocation_segment,
            "entry_count": applied, "applied_count": applied, "type_counts": counts,
            "unsupported_count": 0, "invalid_count": 0, "warning_count": 0}

def _find_module_info(data: bytes, shdrs: list[tuple], shstrndx: int,
                      phdrs: list[tuple], segments: dict[int, bytearray]):
    """Locate the PSP module-info structure and its in-memory GP field.

    SceModuleInfo stores the module name at +0x04 and $gp at +0x20.
    The GP value is read again after relocations; no guessed load-base delta
    is applied by this helper.
    """
    if not shdrs or shstrndx == 0:
        return None
    if shstrndx >= len(shdrs):
        raise PrxLoadError("ELF section-name string-table index is out of range")
    _name, sh_type, _flags, _addr, sh_offset, sh_size, _link, _info, _align, _entsize = shdrs[shstrndx]
    if sh_type != 3:
        raise PrxLoadError("ELF section-name table is not SHT_STRTAB")
    names = _slice(data, sh_offset, sh_size, "ELF section-name string table")

    for section_index, section in enumerate(shdrs):
        name_offset, section_type, _flags, section_addr, section_offset, section_size, *_rest = section
        if name_offset >= len(names):
            continue
        end = names.find(b"\0", name_offset)
        if end < 0:
            continue
        section_name = names[name_offset:end].decode("ascii", "replace")
        if section_name != ".rodata.sceModuleInfo":
            continue
        if section_type == 8 or section_size < 52:
            raise PrxLoadError("SceModuleInfo section is not file-backed or is smaller than 52 bytes")
        _slice(data, section_offset, 52, "SceModuleInfo structure")
        segment_index = next((index for index, ph in enumerate(phdrs)
                              if ph[0] == PT_LOAD and index in segments
                              and section_addr >= ph[2]
                              and section_addr - ph[2] <= ph[5]
                              and 52 <= ph[5] - (section_addr - ph[2])), None)
        if segment_index is None:
            return {
                "section_index": section_index, "segment_index": None,
                "section_address": f"0x{section_addr:08X}",
                "status": "not-contained-in-PT_LOAD",
            }
        offset = section_addr - phdrs[segment_index][2]
        image = segments[segment_index]
        if offset + 52 > len(image):
            raise PrxLoadError("SceModuleInfo exceeds its loaded PT_LOAD image")
        raw_name = bytes(image[offset + 4:offset + 32]).split(b"\0", 1)[0]
        return {
            "section_index": section_index,
            "section_address": f"0x{section_addr:08X}",
            "segment_index": segment_index,
            "segment_offset": offset,
            "module_name": raw_name.decode("ascii", "replace"),
            "gp_original": _read_u32(image, offset + 0x20),
            "status": "located",
        }
    return None


def relocate_prx(data: bytes, load_base: int) -> tuple[dict, list[tuple[int, int, bytes]]]:
    """Relocate PSP PRX PT_LOAD segments to load_base; return report and images."""
    entry, phdrs, shdrs, shstrndx = _parse_elf(data)
    if not phdrs:
        raise PrxLoadError("ELF has no program headers")
    segment_bases: list[int | None] = [None] * len(phdrs)
    segments: dict[int, bytearray] = {}
    segment_meta = []
    for index, ph in enumerate(phdrs):
        p_type, p_offset, vaddr, _paddr, filesz, memsz, flags, align = ph
        if filesz > memsz:
            raise PrxLoadError(f"PT_LOAD {index}: p_filesz exceeds p_memsz")
        if p_type != PT_LOAD:
            continue
        if memsz == 0:
            continue
        if load_base + vaddr + memsz > 0x100000000:
            raise PrxLoadError(f"PT_LOAD {index}: address range overflows 32-bit")
        payload = _slice(data, p_offset, filesz, f"PT_LOAD {index}")
        image = bytearray(memsz)
        image[:filesz] = payload
        segment_bases[index] = load_base + vaddr
        segments[index] = image
        segment_meta.append({
            "program_header_index": index, "vaddr": f"0x{vaddr:08X}",
            "load_address": f"0x{load_base + vaddr:08X}",
            "file_size": filesz, "memory_size": memsz, "flags": f"0x{flags:X}",
            "alignment": align, "bss_zero_filled_bytes": memsz - filesz,
        })
    if not segments:
        raise PrxLoadError("ELF has no non-empty PT_LOAD segments")
    entry_address = load_base + entry
    entry_segment = next((i for i, ph in enumerate(phdrs)
                          if i in segments and ph[2] <= entry < ph[2] + ph[5]), None)
    if entry_segment is None:
        raise PrxLoadError(f"entry point {entry:#x} is not inside a loaded PT_LOAD segment")

    module_info = _find_module_info(data, shdrs, shstrndx, phdrs, segments)

    relocation_sources = []
    for section_index, sh in enumerate(shdrs):
        _name, sh_type, _flags, _addr, offset, size, _link, _info, _align, entsize = sh
        if sh_type != SHT_PSP_REL:
            continue
        stride = entsize or 8
        if stride < 8 or size % stride:
            raise PrxLoadError(f"SHT_PSP_REL section {section_index} has invalid entry size")
        relocation_sources.append(("section", section_index, _slice(
            data, offset, size, f"SHT_PSP_REL section {section_index}"), stride))

    # PSP PRX files may omit the ELF section table and carry relocation records
    # in dedicated program headers. Use segment relocations only when sections
    # are absent, matching the PSP loader's PT_PSPREL1 discovery convention.
    if not shdrs:
        for ph_index, ph in enumerate(phdrs):
            p_type, p_offset, _vaddr, _paddr, filesz, _memsz, _flags, _align = ph
            if p_type == PT_PSPREL1:
                if filesz % 8:
                    raise PrxLoadError(f"PT_PSPREL1 program header {ph_index} has a truncated record")
                relocation_sources.append(("program_header", ph_index, _slice(
                    data, p_offset, filesz, f"PT_PSPREL1 program header {ph_index}"), 8))
            elif p_type == PT_PSPREL2:
                relocation_sources.append(("rel2", ph_index, _slice(
                    data, p_offset, filesz, f"PT_PSPREL2 program header {ph_index}"), 0))

    relocation_reports = []
    total = 0
    for source_kind, source_index, raw, stride in relocation_sources:
        if source_kind == "rel2":
            relocation_reports.append(_apply_rel2(raw, source_index, segment_bases, segments))
            total += relocation_reports[-1]["entry_count"]
            continue
        relocs = []
        for pos in range(0, len(raw), stride):
            r_offset, r_info = struct.unpack_from("<II", raw, pos)
            relocs.append({
                "index": pos // stride, "offset": r_offset, "info": r_info,
                "type": r_info & 0x0F,
                "target_segment": (r_info >> 8) & 0xFF,
                "relative_segment": (r_info >> 16) & 0xFF,
            })
        # Snapshot every target word before patching. Multiple HI16 records may
        # intentionally share the next LO16/R_MIPS_16 record.
        originals = []
        for rel in relocs:
            image = segments.get(rel["target_segment"])
            addr_off = rel["offset"]
            if image is None or addr_off + 4 > len(image):
                originals.append(None)
            else:
                originals.append(_read_u32(image, addr_off))

        counts: dict[str, int] = {}
        applied = 0
        unsupported = []
        invalid = []
        warnings = []
        for i, rel in enumerate(relocs):
            kind = rel["type"]
            name = NAMES.get(kind, f"R_MIPS_UNKNOWN_{kind}")
            counts[name] = counts.get(name, 0) + 1
            if kind not in SUPPORTED:
                unsupported.append({"index": i, "type": kind, "offset": f"0x{rel['offset']:X}"})
                continue
            target_seg = rel["target_segment"]
            relative_seg = rel["relative_segment"]
            image = segments.get(target_seg)
            original = originals[i]
            if image is None or original is None:
                invalid.append({"index": i, "reason": "target segment not loaded or patch outside PT_LOAD"})
                continue
            relative_base = segment_bases[relative_seg] if relative_seg < len(segment_bases) else None
            if relative_base is None:
                relative_base = 0
            value = original
            if kind == R_MIPS_32:
                value = original + relative_base
            elif kind == R_MIPS_26:
                opcode = original >> 26
                if opcode not in (2, 3):
                    invalid.append({"index": i, "reason": f"R_MIPS_26 target is not J/JAL (opcode {opcode})"})
                    continue
                value = (original & 0xFC000000) | (((original & 0x03FFFFFF) + (relative_base >> 2)) & 0x03FFFFFF)
            elif kind == R_MIPS_HI16:
                low_index = next((j for j in range(i + 1, len(relocs))
                                  if relocs[j]["type"] in (R_MIPS_LO16, R_MIPS_16)
                                  and relocs[j]["target_segment"] in segments
                                  and originals[j] is not None), None)
                if low_index is None:
                    invalid.append({"index": i, "reason": "HI16 has no later LO16/R_MIPS_16 candidate"})
                    continue
                low_value = originals[low_index]
                assert low_value is not None
                low_rel = relocs[low_index]
                if low_rel["relative_segment"] != relative_seg:
                    warnings.append({"index": i, "reason": "HI16/LO16 relative segment mismatch; HI16 base used"})
                combined = ((original & 0xFFFF) << 16) + _sign16(low_value) + relative_base
                high, _low = _hi_lo(combined & 0xFFFFFFFF)
                value = (original & 0xFFFF0000) | high
            elif kind == R_MIPS_LO16:
                value = (original & 0xFFFF0000) | ((original + relative_base) & 0xFFFF)
            elif kind == R_MIPS_16:
                value = (original & 0xFFFF0000) | (((original & 0xFFFF) + relative_base) & 0xFFFF)
            elif kind in (R_MIPS_NONE, R_MIPS_GPREL16):
                value = original
            _write_u32(image, rel["offset"], value)
            applied += 1
        total += len(relocs)
        relocation_reports.append({
            "source_kind": source_kind, "source_index": source_index,
            "entry_count": len(relocs), "type_counts": counts,
            "applied_count": applied, "unsupported_count": len(unsupported),
            "invalid_count": len(invalid), "warning_count": len(warnings),
            "unsupported_samples": unsupported[:20], "invalid_samples": invalid[:20],
            "warning_samples": warnings[:20],
        })
    if total == 0:
        raise PrxLoadError("no supported PSP relocation entries were found (SHT_PSP_REL, PT_PSPREL1 or PT_PSPREL2)")
    unsupported_total = sum(x["unsupported_count"] for x in relocation_reports)
    invalid_total = sum(x["invalid_count"] for x in relocation_reports)
    if unsupported_total or invalid_total:
        raise PrxLoadError(
            f"relocation pass incomplete: {unsupported_total} unsupported and {invalid_total} invalid entries; "
            "no output image was written"
        )

    if module_info and module_info.get("status") == "located":
        module_image = segments[module_info["segment_index"]]
        gp_offset = module_info["segment_offset"] + 0x20
        gp_relocated = _read_u32(module_image, gp_offset)
        gp_segment = next((index for index, image in segments.items()
                           if segment_bases[index] is not None
                           and int(segment_bases[index]) <= gp_relocated
                           < int(segment_bases[index]) + len(image)), None)
        module_info["gp_relocated"] = f"0x{gp_relocated:08X}"
        module_info["gp_relocation_changed"] = gp_relocated != module_info["gp_original"]
        module_info["gp_segment_index"] = gp_segment
        module_info["gp_status"] = "mapped-to-PT_LOAD" if gp_segment is not None else "not-mapped-to-PT_LOAD"
        module_info["gp_original"] = f"0x{module_info['gp_original']:08X}"

    images = [(index, segment_bases[index] or 0, bytes(image))
              for index, image in sorted(segments.items())]
    report = {
        "schema": "ben10-psp-relocated-load-image-v1",
        "input_sha256": hashlib.sha256(data).hexdigest(),
        "input_size_bytes": len(data),
        "elf_type": "ET_SCE_PRX", "machine": "EM_MIPS",
        "load_base": f"0x{load_base:08X}", "load_base_status": "provisional-not-verified-on-hardware",
        "entry_point_original": f"0x{entry:08X}",
        "entry_point_relocated": f"0x{entry_address:08X}",
        "entry_segment_index": entry_segment,
        "module_info": module_info,
        "segments": segment_meta,
        "relocation_sections": relocation_reports,
        "relocation_sources": sorted({item["source_kind"] for item in relocation_reports}),
        "relocation_total": total,
        "relocation_applied": total - unsupported_total - invalid_total,
        "relocation_unsupported": unsupported_total,
        "relocation_invalid": invalid_total,
        "imports": "not_bound; PSP NID/HLE resolution is a separate required stage",
        "execution_ready": False,
        "limitations": [
            "This is a diagnostic relocated memory image, not a bootable PSP module or ARM11 executable.",
            "The load base is provisional and must be validated against the Ben 10 module loader.",
            "Imported PSP NIDs are not bound to HLE implementations.",
            "The MIPS code is not executed or translated by this tool.",
            "The original ELF is never modified.",
        ],
    }
    return report, images


def build_load_image(input_path: Path, output_dir: Path, load_base: int = 0x08804000) -> dict:
    input_path = Path(input_path)
    output_dir = Path(output_dir)
    data = input_path.read_bytes()
    report, images = relocate_prx(data, load_base)
    output_dir.mkdir(parents=True, exist_ok=True)
    segment_files = []
    for index, address, payload in images:
        name = f"segment-{index:02d}-{address:08X}.bin"
        (output_dir / name).write_bytes(payload)
        segment_files.append({"program_header_index": index, "file": name,
                              "size_bytes": len(payload),
                              "sha256": hashlib.sha256(payload).hexdigest()})
    report["output_segments"] = segment_files
    (output_dir / "relocated-load-image-report.json").write_text(
        json.dumps(report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    return report


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("elf", type=Path)
    parser.add_argument("--load-base", default="0x08804000")
    parser.add_argument("--out", type=Path, default=Path("ben10-relocated-image"))
    args = parser.parse_args()
    try:
        base = int(args.load_base, 0)
        report = build_load_image(args.elf, args.out, base)
    except (OSError, ValueError, struct.error) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2
    print(json.dumps({
        "relocation_total": report["relocation_total"],
        "relocation_applied": report["relocation_applied"],
        "entry_point_relocated": report["entry_point_relocated"],
        "output": str(args.out.resolve()),
        "execution_ready": False,
    }, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
