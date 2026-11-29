import struct
import tempfile
import unittest
from pathlib import Path

from tools.psp_prx_inspect import ParseError, inspect_elf, inspect_file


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


class InspectorTests(unittest.TestCase):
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
        sample = result["relocation_tables"][0]["samples"][0]\n        self.assertEqual(sample["type"], 2)\n        self.assertEqual(sample["raw_info"], "0x2")\n        self.assertNotIn("symbol_index", sample)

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
