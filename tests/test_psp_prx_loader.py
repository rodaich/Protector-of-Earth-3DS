import struct
import tempfile
import unittest
from pathlib import Path

from tools.psp_prx_loader import PrxLoadError, relocate_prx, build_load_image


def make_prx(relocation_types=(2, 4, 5, 6)):
    phoff, phentsize, phnum = 52, 32, 2
    shoff, shentsize, shnum = 0x180, 40, 2
    first = bytearray(16)
    struct.pack_into("<I", first, 0, 0x20)          # R_MIPS_32 addend
    struct.pack_into("<I", first, 4, 0x0C000010)   # JAL target
    struct.pack_into("<I", first, 8, 0x3C010001)   # LUI $at, 1
    struct.pack_into("<I", first, 12, 0x24219000)  # ADDIU $at, $at, -0x7000
    second = b"DATA"
    relocs = bytearray()
    for index, kind in enumerate(relocation_types):
        target = 0
        relative = 1
        info = kind | (target << 8) | (relative << 16)
        relocs += struct.pack("<II", index * 4, info)
    total = max(shoff + shentsize * shnum, 0x130 + len(relocs))
    blob = bytearray(total)
    ident = b"\x7fELF" + bytes([1, 1, 1]) + bytes(9)
    header = struct.pack("<16sHHIIIIIHHHHHH", ident, 0xFFA0, 8, 1, 0,
                         phoff, shoff, 0, 52, phentsize, phnum,
                         shentsize, shnum, 0)
    blob[:len(header)] = header
    ph0 = struct.pack("<IIIIIIII", 1, 0x100, 0x0000, 0, len(first), len(first), 5, 4)
    ph1 = struct.pack("<IIIIIIII", 1, 0x120, 0x1000, 0, len(second), len(second), 6, 4)
    blob[phoff:phoff + 32] = ph0
    blob[phoff + 32:phoff + 64] = ph1
    blob[0x100:0x110] = first
    blob[0x120:0x124] = second
    blob[0x130:0x130 + len(relocs)] = relocs
    # Null section, followed by SHT_PSP_REL.
    struct.pack_into("<IIIIIIIIII", blob, shoff + shentsize,
                     0, 0x700000A0, 0, 0, 0x130, len(relocs), 0, 0, 4, 8)
    return bytes(blob)


def make_prx_segment_relocations(relocation_types=(2, 4, 5, 6)):
    blob = bytearray(make_prx(relocation_types))
    # PT_PSPREL1 is the third program header. This fixture intentionally has
    # no section table, as in PSP PRXs using segment-based relocation records.
    struct.pack_into("<I", blob, 32, 0)  # e_shoff
    struct.pack_into("<H", blob, 48, 0)  # e_shnum
    struct.pack_into("<H", blob, 44, 3)  # e_phnum
    reloc_size = len(relocation_types) * 8
    ph = struct.pack("<IIIIIIII", 0x700000A0, 0x130, 0, 0, reloc_size, reloc_size, 0, 4)
    blob[52 + 2 * 32:52 + 3 * 32] = ph
    return bytes(blob)

def make_prx_rel2():
    blob = bytearray(make_prx_segment_relocations())
    # REL2 uses lookup tables and compact 16-bit commands. This fixture
    # establishes target segment 0, then applies R_MIPS_32 using segment 1.
    stream = (bytes([0, 0, 2, 2, 3, 0, 1, 3, 0, 2])
              + struct.pack("<HH", 0x0001, 0x0016))
    blob[0x130:0x130 + len(stream)] = stream
    ph = 52 + 2 * 32
    struct.pack_into("<I", blob, ph, 0x700000A1)
    struct.pack_into("<I", blob, ph + 16, len(stream))
    struct.pack_into("<I", blob, ph + 20, len(stream))
    return bytes(blob)


def make_prx_with_module_info():
    phoff, phentsize, phnum = 52, 32, 2
    shoff, shentsize, shnum = 0x200, 40, 4
    blob = bytearray(0x200 + shentsize * shnum)
    ident = b"\\x7fELF" + bytes([1, 1, 1]) + bytes(9)
    header = struct.pack("<16sHHIIIIIHHHHHH", ident, 0xFFA0, 8, 1, 0,
                         phoff, shoff, 0, 52, phentsize, phnum,
                         shentsize, shnum, 2)
    blob[:len(header)] = header

    # PT_LOAD[0] contains SceModuleInfo at vaddr 0x20.
    ph0 = struct.pack("<IIIIIIII", 1, 0x100, 0x0000, 0, 0x60, 0x60, 5, 4)
    ph1 = struct.pack("<IIIIIIII", 1, 0x160, 0x1000, 0, 4, 4, 6, 4)
    blob[phoff:phoff + 32] = ph0
    blob[phoff + 32:phoff + 64] = ph1

    # Module info: attributes/version, name[28], GP at +0x20, then tables.
    blob[0x124:0x124 + 9] = b"Ben10Test"
    struct.pack_into("<I", blob, 0x140, 0x20)  # original GP value
    # R_MIPS_32 at module-info GP field; relative segment 1.
    struct.pack_into("<II", blob, 0x164, 0x40, 2 | (1 << 16))

    names = b"\\0.shstrtab\\0.rodata.sceModuleInfo\\0"
    blob[0x170:0x170 + len(names)] = names
    # SHT_PSP_REL
    struct.pack_into("<IIIIIIIIII", blob, shoff + shentsize,
                     0, 0x700000A0, 0, 0, 0x164, 8, 0, 0, 4, 8)
    # .shstrtab
    struct.pack_into("<IIIIIIIIII", blob, shoff + 2 * shentsize,
                     1, 3, 0, 0, 0x170, len(names), 0, 0, 1, 0)
    # .rodata.sceModuleInfo
    struct.pack_into("<IIIIIIIIII", blob, shoff + 3 * shentsize,
                     11, 1, 2, 0x20, 0x120, 52, 0, 0, 4, 0)
    return bytes(blob)


class PspPrxLoaderTests(unittest.TestCase):
    def test_extracts_relocated_gp_from_sce_module_info(self):
        report, images = relocate_prx(make_prx_with_module_info(), 0x08804000)
        info = report["module_info"]
        self.assertEqual(info["status"], "located")
        self.assertEqual(info["module_name"], "Ben10Test")
        self.assertEqual(info["gp_original"], "0x00000020")
        self.assertEqual(info["gp_relocated"], "0x08805020")
        self.assertTrue(info["gp_relocation_changed"])
        self.assertEqual(info["gp_status"], "mapped-to-PT_LOAD")
        self.assertEqual(info["gp_segment_index"], 1)

    def test_multiple_hi16_records_share_the_next_lo16_addend(self):
        blob = bytearray(make_prx((5, 5, 6)))
        struct.pack_into("<III", blob, 0x100, 0x3C010001, 0x3C020002, 0x24219000)
        report, images = relocate_prx(bytes(blob), 0x08804000)
        memory = {index: bytearray(data) for index, _address, data in images}
        self.assertEqual(report["relocation_applied"], 3)
        self.assertEqual(struct.unpack_from("<I", memory[0], 0)[0], 0x3C010881)
        self.assertEqual(struct.unpack_from("<I", memory[0], 4)[0], 0x3C020882)
        self.assertEqual(struct.unpack_from("<I", memory[0], 8)[0], 0x2421E000)

    def test_applies_pt_psprel1_program_header_relocations_without_sections(self):
        report, images = relocate_prx(make_prx_segment_relocations(), 0x08804000)
        self.assertEqual(report["relocation_total"], 4)
        self.assertEqual(report["relocation_applied"], 4)
        self.assertEqual(report["relocation_sources"], ["program_header"])
        self.assertEqual(report["relocation_sections"][0]["source_index"], 2)
        memory = {index: bytearray(data) for index, _address, data in images}
        self.assertEqual(struct.unpack_from("<I", memory[0], 0)[0], 0x08805020)
        self.assertEqual(struct.unpack_from("<I", memory[0], 8)[0], 0x3C010881)

    def test_applies_pt_psprel2_compressed_program_header_relocations(self):
        report, images = relocate_prx(make_prx_rel2(), 0x08804000)
        self.assertEqual(report["relocation_total"], 1)
        self.assertEqual(report["relocation_applied"], 1)
        self.assertEqual(report["relocation_sources"], ["program_header_rel2"])
        memory = {index: bytearray(data) for index, _address, data in images}
        self.assertEqual(struct.unpack_from("<I", memory[0], 0)[0], 0x08805020)

    def test_rejects_truncated_pt_psprel2_stream(self):
        blob = bytearray(make_prx_rel2())
        struct.pack_into("<I", blob, 52 + 2 * 32 + 16, 4)
        with self.assertRaisesRegex(PrxLoadError, "PT_PSPREL2 truncated"):
            relocate_prx(bytes(blob), 0x08804000)

    def test_applies_32_26_hi16_and_lo16_relocations(self):
        report, images = relocate_prx(make_prx(), 0x08804000)
        self.assertEqual(report["relocation_total"], 4)
        self.assertEqual(report["relocation_applied"], 4)
        self.assertFalse(report["execution_ready"])
        memory = {index: bytearray(data) for index, _address, data in images}
        self.assertEqual(struct.unpack_from("<I", memory[0], 0)[0], 0x08805020)
        self.assertEqual(struct.unpack_from("<I", memory[0], 4)[0],
                         (0x0C000000 | ((0x10 + (0x08805000 >> 2)) & 0x03FFFFFF)))
        self.assertEqual(struct.unpack_from("<I", memory[0], 8)[0], 0x3C010881)
        self.assertEqual(struct.unpack_from("<I", memory[0], 12)[0], 0x2421E000)
        self.assertEqual(report["entry_point_relocated"], "0x08804000")

    def test_rejects_unknown_relocation_instead_of_emitting_partial_image(self):
        with self.assertRaises(PrxLoadError):
            relocate_prx(make_prx((13,)), 0x08804000)

    def test_rejects_non_prx_elf(self):
        raw = bytearray(make_prx())
        struct.pack_into("<H", raw, 16, 2)
        with self.assertRaises(PrxLoadError):
            relocate_prx(bytes(raw), 0x08804000)

    def test_writes_segment_images_and_report(self):
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp) / "BOOT.BIN"
            source.write_bytes(make_prx())
            out = Path(tmp) / "relocated"
            report = build_load_image(source, out)
            self.assertTrue((out / "relocated-load-image-report.json").is_file())
            self.assertEqual(len(report["output_segments"]), 2)
            self.assertTrue(all((out / item["file"]).is_file()
                                for item in report["output_segments"]))


if __name__ == "__main__":
    unittest.main()
