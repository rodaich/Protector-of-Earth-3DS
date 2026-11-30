import struct
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from tools.inspect_psp_binary import inspect_psp_binary, PspBinaryError


def make_elf32_with_symbol_table(symbol_name=b"entry", symbol_string_terminated=True, elf_type=2):
    ident = b"\x7fELF" + bytes((1, 1, 1)) + bytes(9)
    header_size = 52
    section_header_size = 40
    section_count = 4
    section_table_offset = header_size
    data_offset = header_size + section_header_size * section_count

    section_names = b"\0.shstrtab\0.strtab\0.symtab\0"
    shstr_name = section_names.index(b".shstrtab")
    strtab_name = section_names.index(b".strtab")
    symtab_name = section_names.index(b".symtab")

    symbol_strings = b"\0" + symbol_name + (b"\0" if symbol_string_terminated else b"")
    symbol_table = bytes(16) + struct.pack("<IIIBBH", 1, 0x08804000, 4, 0x12, 0, 1)

    shstr_offset = data_offset
    strtab_offset = shstr_offset + len(section_names)
    symtab_offset = strtab_offset + len(symbol_strings)

    sections = [
        (0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
        (shstr_name, 3, 0, 0, shstr_offset, len(section_names), 0, 0, 1, 0),
        (strtab_name, 3, 0, 0, strtab_offset, len(symbol_strings), 0, 0, 1, 0),
        (symtab_name, 2, 0, 0, symtab_offset, len(symbol_table), 2, 0, 4, 16),
    ]
    section_headers = b"".join(struct.pack("<10I", *row) for row in sections)
    elf_header = struct.pack(
        "<16sHHIIIIIHHHHHH",
        ident, elf_type, 8, 1, 0x08804000, 0, section_table_offset, 0,
        header_size, 32, 0, section_header_size, section_count, 1,
    )
    return elf_header + section_headers + section_names + symbol_strings + symbol_table


class PspElfInspectorTests(unittest.TestCase):
    def inspect_bytes(self, raw):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "test.elf"
            path.write_bytes(raw)
            return inspect_psp_binary(path)

    def test_reads_nul_terminated_symbol_name(self):
        report = self.inspect_bytes(make_elf32_with_symbol_table())
        self.assertEqual(report["architecture"], "MIPS")
        self.assertTrue(report["loadable"] is False)  # fixture has no PT_LOAD segment
        self.assertIn("entry", [symbol["name"] for symbol in report["symbols"]])

    def test_rejects_symbol_name_without_nul_terminator(self):
        with self.assertRaises(PspBinaryError):
            self.inspect_bytes(make_elf32_with_symbol_table(symbol_string_terminated=False))



    def test_recognizes_psp_prx_elf_type_without_claiming_runtime_ready(self):
        report = self.inspect_bytes(make_elf32_with_symbol_table(elf_type=0xFFA0))
        self.assertEqual(report["elf_type_name"], "ET_SCE_PRX")
        self.assertTrue(report["psp_prx_elf"])
        self.assertFalse(report["execution_ready"])

    def test_prx_protection_state_remains_undetermined(self):
        raw = b"\\x7ePSP" + bytes(0x150 - 4)
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "EBOOT.BIN"
            path.write_bytes(raw)
            report = inspect_psp_binary(path)
        self.assertIsNone(report["encrypted"])
        self.assertEqual(report["protection_status"], "undetermined")
        self.assertEqual(report["payload_offset"], 0x150)
        self.assertNotIn("elf_offset", report)

    def test_rejects_pbp_section_offset_inside_header(self):
        raw = bytearray(b"\\x00PBP" + struct.pack("<I", 0x10000) + struct.pack("<8I", *([20] * 8)))
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "EBOOT.PBP"
            path.write_bytes(raw)
            with self.assertRaises(PspBinaryError):
                inspect_psp_binary(path)

    def test_rejects_symbol_table_linked_to_non_string_section(self):
        raw = bytearray(make_elf32_with_symbol_table())
        symtab_header_offset = 52 + 3 * 40
        struct.pack_into("<I", raw, symtab_header_offset + 24, 0)
        with self.assertRaises(PspBinaryError):
            self.inspect_bytes(bytes(raw))


if __name__ == "__main__":
    unittest.main()
