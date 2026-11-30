import json
import pathlib
import struct
import tempfile
import unittest
import zlib

from tools.export_r4m_textures_pica import (
    decode_rgba8_png, export_manifest, morton8, swizzle_rgba8_tiled,
)


def make_png(path, width, height, rgba):
    def chunk(tag, payload):
        return struct.pack(">I", len(payload)) + tag + payload + struct.pack(
            ">I", zlib.crc32(tag + payload) & 0xffffffff)
    rows = b"".join(b"\0" + rgba[y * width * 4:(y + 1) * width * 4]
                    for y in range(height))
    path.write_bytes(
        b"\x89PNG\r\n\x1a\n" +
        chunk(b"IHDR", struct.pack(">2I5B", width, height, 8, 6, 0, 0, 0)) +
        chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b"")
    )


class PicaTextureExportTests(unittest.TestCase):
    def test_morton8_is_permutation(self):
        values = [morton8(x, y) for y in range(8) for x in range(8)]
        self.assertEqual(sorted(values), list(range(64)))
        self.assertEqual(morton8(0, 1), 2)
        self.assertEqual(morton8(1, 0), 1)

    def test_swizzle_places_pixels_and_pads_transparent(self):
        width, height = 3, 2
        rgba = bytes([v for i in range(width * height) for v in (i, 20, 30, 255)])
        blob = swizzle_rgba8_tiled(rgba, width, height)
        self.assertEqual(len(blob), 8 * 8 * 4)
        for y in range(height):
            for x in range(width):
                dst = morton8(x, y) * 4
                src = (y * width + x) * 4
                r, g, b, a = rgba[src:src + 4]
                self.assertEqual(blob[dst:dst + 4], bytes((a, b, g, r)))
        self.assertEqual(blob[morton8(7, 7) * 4:morton8(7, 7) * 4 + 4], b"\0\0\0\0")

    def test_decode_png_and_export_manifest(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            rgba = bytes([255, 0, 0, 255] * 15)
            make_png(root / "sample.png", 5, 3, rgba)
            self.assertEqual(decode_rgba8_png(root / "sample.png"), (5, 3, rgba))
            (root / "textures_manifest.json").write_text(json.dumps({
                "textures": [{"width": 5, "height": 3,
                              "variants": [{"png": "sample.png"}]}]
            }), encoding="utf-8")
            report = export_manifest(root / "textures_manifest.json", root / "out")
            self.assertEqual(report["texture_variants_exported"], 1)
            self.assertEqual((root / "out" / "sample.pica_tex").stat().st_size, 16 + 8 * 8 * 4)
            header = (root / "out" / "sample.pica_tex").read_bytes()[:16]
            self.assertEqual(header[:4], b"P2TX")
            self.assertEqual(struct.unpack("<4sHHHHHH", header), (b"P2TX", 1, 1, 5, 3, 8, 8))

    def test_rejects_manifest_path_traversal(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            (root / "textures_manifest.json").write_text(json.dumps({
                "textures": [{"width": 1, "height": 1,
                              "variants": [{"png": "../escape.png"}]}]
            }), encoding="utf-8")
            with self.assertRaises(ValueError):
                export_manifest(root / "textures_manifest.json", root / "out")


if __name__ == "__main__":
    unittest.main()
