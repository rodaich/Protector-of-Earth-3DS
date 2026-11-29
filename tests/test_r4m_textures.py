import pathlib
import struct
import tempfile
import unittest
import zlib

from tools.extract_r4m_textures import expand_indices, extract, psp_unswizzle

class R4MTextureTests(unittest.TestCase):
    def test_clut8_expands_rgba_palette(self):
        palette = [(i, 255-i, 20, 255) for i in range(256)]
        pixels = expand_indices(bytes([0, 1, 2, 3]), 2, 2, 8, palette)
        self.assertEqual(pixels[:4], bytes(palette[0]))
        self.assertEqual(pixels[4:8], bytes(palette[1]))

    def test_clut4_nibble_orders_are_explicit(self):
        palette = [(i, i, i, 255) for i in range(16)]
        packed = bytes([0x21, 0x43])
        low = expand_indices(packed, 4, 1, 4, palette, True)
        high = expand_indices(packed, 4, 1, 4, palette, False)
        self.assertEqual([low[i] for i in range(0, 16, 4)], [1, 2, 3, 4])
        self.assertEqual([high[i] for i in range(0, 16, 4)], [2, 1, 4, 3])

    def test_psp_unswizzle_roundtrip_for_single_block(self):
        # One 16-byte x 8-row block is already contiguous in PSP swizzled order.
        data = bytes(range(128))
        self.assertEqual(psp_unswizzle(data, 16, 8, 8), data)

    def test_extracts_texture_record_and_writes_png(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            fi = bytearray(0x200)
            record = 0x20
            palette_off = 0x100
            pixel_off = 0x140
            struct.pack_into("<9I", fi, record, 0x00623800, 4, 4, 0, 0,
                             palette_off, 4, 1, pixel_off)
            for i in range(16):
                fi[palette_off+i*4:palette_off+i*4+4] = bytes((i*10, 0, 0, 255))
            fi[pixel_off:pixel_off+8] = bytes([0x10, 0x32, 0x54, 0x76, 0x98, 0xBA, 0xDC, 0xFE])
            rel = struct.pack("<2I", 0x80000001, record)
            fip, rp = root/"file_info.bin", root/"relocations.bin"
            fip.write_bytes(fi); rp.write_bytes(rel)
            out = root/"out"
            report = extract(fip, rp, out)
            self.assertEqual(report["texture_count"], 1)
            self.assertEqual(report["textures"][0]["format"], "GU_PSM_T4 / CLUT4")
            self.assertTrue((out/"tex_00_4x4_clut4_linear_lo.png").exists())
            png = (out/"tex_00_4x4_clut4_linear_lo.png").read_bytes()
            self.assertTrue(png.startswith(b"\\x89PNG\\r\\n\\x1a\\n"))
            self.assertIn(b"IEND", png)

if __name__ == "__main__":
    unittest.main()
