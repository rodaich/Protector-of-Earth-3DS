import struct
import tempfile
import unittest
from pathlib import Path

from tools.psp_prx_inspect import (ParseError, analyze_psp_relocations, inspect_elf,
                                   inspect_file, summarize_syscall_bindings)


def make_minimal_elf32(machine=8, with_psp_rel=False):
    names = b"\0.shstrtab\0.text\0.rel.text\0" if with_psp_rel else b"\0.shstrtab\0.text\0"
    phoff, phentsize, phnum = 52, 32, 1
    text_off = 0x100
    rel_off = text_off + 4
    names_off = rel_off + (8 if with_psp_rel else 0)
    shoff = (names_off + len(names) + 3) & ~3
    shentsize, shnum, shstrndx = 40, (4 if with_psp_rel else 3), 1
    header = struct.pack("<16sHHIIIIIHHHHHH",
        b"\x7fELF" + bytes([1, 1, 1]) + bytes(9),
        0xFFA0, machine, 1, 0x1000, phoff, shoff, 0x10A23001,
        52, phentsize, phnum, shentsize, shnum, shstrndx)
    ph = struct.pack("<IIIIIIII", 1, text_off, 0x1000, 0x1000, 4, 4, 5, 4)
    body = bytearray(max(shoff + shentsize * shnum, names_off + len(names)))
    body[:len(header)] = header
    body[phoff:phoff + len(ph)] = ph
    body[text_off:text_off + 4] = b"TEST"
    if with_psp_rel:
        struct.pack_into("<II", body, rel_off, 0x1000, 0x00000002)
    body[names_off:names_off + len(names)] = names
    struct.pack_into("<IIIIIIIIII", body, shoff + shentsize, 1, 3, 0, 0, names_off, len(names), 0, 0, 1, 0)
    struct.pack_into("<IIIIIIIIII", body, shoff + shentsize * 2, 11, 1, 6, 0x1000, text_off, 4, 0, 0, 4, 0)
    if with_psp_rel:
        struct.pack_into("<IIIIIIIIII", body, shoff + shentsize * 3, 17, 0x700000A0, 0, 0, rel_off, 8, 0, 2, 4, 8)
    return bytes(body)


def make_elf_with_psp_import():
    names = b"\0.shstrtab\0.lib.stub\0.rodata\0.sceStub.text\0"
    offsets = {key: names.index(key.encode()) for key in
               (".shstrtab", ".lib.stub", ".rodata", ".sceStub.text")}
    stub_off, ro_off, code_off, names_off, shoff = 0x100, 0x120, 0x140, 0x150, 0x180
    shentsize, shnum = 40, 5
    header = struct.pack("<16sHHIIIIIHHHHHH",
        b"\x7fELF" + bytes([1, 1, 1]) + bytes(9),
        0xFFA0, 8, 1, 0, 0, shoff, 0, 52, 0, 0, shentsize, shnum, 1)
    body = bytearray(shoff + shentsize * shnum)
    body[:len(header)] = header
    body[stub_off:stub_off + 20] = struct.pack("<I2BHBBHII",
        0x3000, 1, 2, 0x0001, 5, 1, 2, 0x3008, 0x4000)
    body[ro_off:ro_off + 8] = b"sceTest\0"
    struct.pack_into("<III", body, ro_off + 8, 0x11111111, 0x22222222, 0x33333333)
    body[code_off:code_off + 16] = bytes(16)
    # First function stub: exact Allegrex jr $ra; syscall 0x12345 pair.
    struct.pack_into("<II", body, code_off, 0x03E00008, (0x12345 << 6) | 0x0C)
    body[names_off:names_off + len(names)] = names
    def put_section(index, name, stype, addr, off, size, align=4):
        struct.pack_into("<IIIIIIIIII", body, shoff + index * shentsize,
            offsets[name], stype, 0, addr, off, size, 0, 0, align, 0)
    put_section(1, ".shstrtab", 3, 0, names_off, len(names), 1)
    put_section(2, ".lib.stub", 1, 0x2000, stub_off, 20)
    put_section(3, ".rodata", 1, 0x3000, ro_off, 20)
    put_section(4, ".sceStub.text", 1, 0x4000, code_off, 16)
    return bytes(body)


def make_elf_with_psp_export():
    names = b"\0.shstrtab\0.lib.ent\0.rodata\0"
    offsets = {key: names.index(key.encode()) for key in (".shstrtab", ".lib.ent", ".rodata")}
    ent_off, ro_off, names_off, shoff = 0x100, 0x120, 0x140, 0x160
    shentsize, shnum = 40, 4
    header = struct.pack("<16sHHIIIIIHHHHHH",
        b"\x7fELF" + bytes([1, 1, 1]) + bytes(9),
        0xFFA0, 8, 1, 0, 0, shoff, 0, 52, 0, 0, shentsize, shnum, 1)
    body = bytearray(shoff + shentsize * shnum)
    body[:len(header)] = header
    body[ent_off:ent_off + 16] = struct.pack("<I2BHBBHI",
        0x3000, 1, 3, 0x0001, 4, 1, 1, 0x3008)
    body[ro_off:ro_off + 8] = b"gameLib\0"
    struct.pack_into("<IIII", body, ro_off + 8,
        0xAAAABBBB, 0xCCCCDDDD, 0x00001234, 0x00005678)
    body[names_off:names_off + len(names)] = names
    def put_section(index, name, stype, addr, off, size, align=4):
        struct.pack_into("<IIIIIIIIII", body, shoff + index * shentsize,
            offsets[name], stype, 0, addr, off, size, 0, 0, align, 0)
    put_section(1, ".shstrtab", 3, 0, names_off, len(names), 1)
    put_section(2, ".lib.ent", 1, 0x2000, ent_off, 16)
    put_section(3, ".rodata", 1, 0x3000, ro_off, 24)
    return bytes(body)


class InspectorTests(unittest.TestCase):
    def test_decodes_psp_import_library_and_nids(self):
        result = inspect_elf(make_elf_with_psp_import())
        self.assertEqual(result["psp_import_library_count"], 1)
        entry = result["psp_imports"][0]
        self.assertEqual(entry["library_name"], "sceTest")
        self.assertEqual(entry["function_count"], 2)
        self.assertEqual(entry["variable_count"], 1)
        self.assertEqual([x["nid"] for x in entry["nids"]],
                         ["0x11111111", "0x22222222", "0x33333333"])
        self.assertEqual([x["kind"] for x in entry["nids"]],
                         ["function", "function", "variable"])
        self.assertTrue(entry["pointers_resolved"]["nid_table"])
        self.assertEqual(entry["function_stubs"][0]["instruction_words"],
                         ["0x3e00008", "0x48d14c"])
        self.assertTrue(entry["function_stubs"][0]["jr_ra_syscall_pair"])
        self.assertEqual(entry["function_stubs"][0]["syscall_code"], "0x12345")
        self.assertFalse(entry["function_stubs"][1]["jr_ra_syscall_pair"])
        self.assertIsNone(entry["function_stubs"][1]["syscall_code"])
        bindings = result["psp_syscall_bindings"]
        self.assertEqual(bindings["binding_count"], 1)
        self.assertEqual(bindings["bindings"][0]["library_name"], "sceTest")
        self.assertEqual(bindings["bindings"][0]["nid"], "0x11111111")
        self.assertEqual(bindings["bindings"][0]["syscall_code"], "0x12345")
        self.assertFalse(bindings["automatic_hle_resolution_enabled"])


    def test_duplicate_syscall_codes_are_reported_not_resolved(self):
        imports = [
            {"library_name": "libA", "nids": [{"kind": "function", "nid": "0x1"}],
             "function_stubs": [{"index": 0, "jr_ra_syscall_pair": True,
                                 "stub_address": "0x1000", "syscall_code": "0x20"}]},
            {"library_name": "libB", "nids": [{"kind": "function", "nid": "0x2"}],
             "function_stubs": [{"index": 0, "jr_ra_syscall_pair": True,
                                 "stub_address": "0x2000", "syscall_code": "0x20"}]},
        ]
        result = summarize_syscall_bindings(imports)
        self.assertEqual(result["binding_count"], 2)
        self.assertEqual(result["duplicate_syscall_code_count"], 1)
        self.assertEqual(result["duplicate_syscall_codes"][0]["syscall_code"], "0x20")
        self.assertFalse(result["automatic_hle_resolution_enabled"])

    def test_library_name_string_must_terminate_inside_its_section(self):
        image = bytearray(make_elf_with_psp_import())
        # The .rodata section starts at 0x120 and contains the name followed by NIDs.
        # Remove the terminator: a zero later in the ELF must not be accepted.
        image[0x127] = ord("X")
        result = inspect_elf(bytes(image))
        entry = result["psp_imports"][0]
        self.assertIsNone(entry["library_name"])
        self.assertTrue(entry["pointers_resolved"]["library_name"])

    def test_decodes_psp_export_library_nids_and_addresses(self):
        result = inspect_elf(make_elf_with_psp_export())
        self.assertEqual(result["psp_export_library_count"], 1)
        entry = result["psp_exports"][0]
        self.assertEqual(entry["library_name"], "gameLib")
        self.assertEqual(entry["function_count"], 1)
        self.assertEqual(entry["variable_count"], 1)
        self.assertEqual(entry["entries"], [
            {"kind": "function", "nid": "0xaaaabbbb", "address": "0x1234"},
            {"kind": "variable", "nid": "0xccccdddd", "address": "0x5678"},
        ])
        self.assertTrue(entry["pointers_resolved"]["entry_table"])

    def test_reads_mips_elf_header_and_sections(self):
        result = inspect_elf(make_minimal_elf32())
        self.assertEqual(result["machine_name"], "MIPS")
        self.assertEqual(result["type"], "0xffa0")
        self.assertEqual(result["section_header_count"], 3)
        self.assertEqual(result["sections"][2]["name"], ".text")

    def test_counts_psp_specific_relocation_entries(self):
        result = inspect_elf(make_minimal_elf32(with_psp_rel=True))
        self.assertEqual(result["relocation_total"], 1)
        self.assertEqual(result["relocation_tables"][0]["kind"], "PSP_REL")
        sample = result["relocation_tables"][0]["samples"][0]
        self.assertEqual(sample["type"], 2)
        self.assertEqual(sample["raw_info"], "0x2")
        self.assertNotIn("symbol_index", sample)

    def test_decodes_psp_relocation_segment_fields_and_hi_lo_pairs(self):
        entries = [
            {"index": 0, "type": 5, "target_segment": 1, "relative_segment": 2},
            {"index": 1, "type": 5, "target_segment": 1, "relative_segment": 2},
            {"index": 2, "type": 6, "target_segment": 1, "relative_segment": 2},
            {"index": 3, "type": 2, "target_segment": 1, "relative_segment": 0},
        ]
        result = analyze_psp_relocations(entries)
        self.assertEqual(result["type_name_counts"], {
            "R_MIPS_32": 1, "R_MIPS_HI16": 2, "R_MIPS_LO16": 1
        })
        self.assertEqual(result["hi16_pair_candidate_count"], 2)
        self.assertEqual(result["hi16_pair_segment_mismatch_count"], 0)
        self.assertEqual([pair["lo16_index"] for pair in result["hi16_pair_samples"]], [2, 2])
        self.assertTrue(all(pair["segment_fields_match"] for pair in result["hi16_pair_samples"]))
        self.assertFalse(result["application_performed"])

    def test_reports_hi16_without_later_lo16(self):
        result = analyze_psp_relocations([
            {"index": 0, "type": 5, "target_segment": 0, "relative_segment": 0}
        ])
        self.assertEqual(result["hi16_without_later_lo16_count"], 1)
        self.assertEqual(result["unpaired_hi16_index_samples"], [0])

    def test_reports_hi16_segment_mismatch(self):
        result = analyze_psp_relocations([
            {"index": 0, "type": 5, "target_segment": 0, "relative_segment": 0},
            {"index": 1, "type": 6, "target_segment": 1, "relative_segment": 0},
        ])
        self.assertEqual(result["hi16_pair_candidate_count"], 1)
        self.assertEqual(result["hi16_pair_segment_mismatch_count"], 1)

    def test_reads_other_machine(self):
        result = inspect_elf(make_minimal_elf32(machine=40))
        self.assertEqual(result["machine_name"], "ARM")

    def test_rejects_truncated_elf(self):
        with self.assertRaises(ParseError):
            inspect_elf(b"\x7fELF" + bytes(20))

    def test_detects_psp_container_signature(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "EBOOT.BIN"
            path.write_bytes(b"~PSP" + bytes(32))
            result = inspect_file(path)
            self.assertEqual(result["container"], "PSP_SCE_PRX")
            self.assertEqual(result["size_bytes"], 36)


if __name__ == "__main__":
    unittest.main()
