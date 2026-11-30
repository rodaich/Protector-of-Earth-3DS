import json
import pathlib
import struct
import tempfile
import unittest
import zlib

from tools.validate_r4m_texture_assets import inspect_png, validate_manifest


def make_png(width=2, height=2):
    def chunk(tag, payload):
        return (struct.pack(">I", len(payload)) + tag + payload +
                struct.pack(">I", zlib.crc32(tag + payload) & 0xFFFFFFFF))
    rows = b"".join(b"\0" + bytes([20, 30, 40, 255]) * width for _ in range(height))
    return (b"\x89PNG\r\n\x1a\n" +
            chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)) +
            chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b""))


class R4MTextureAssetValidationTests(unittest.TestCase):
    def test_accepts_valid_rgba_png(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = pathlib.Path(tmp) / "texture.png"
            path.write_bytes(make_png())
            result = inspect_png(path)
            self.assertEqual(result["status"], "PNG_RGBA8_VALID")
            self.assertEqual((result["width"], result["height"]), (2, 2))

    def test_rejects_crc_corruption(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = pathlib.Path(tmp) / "broken.png"
            raw = bytearray(make_png())
            raw[29] ^= 0x01
            path.write_bytes(raw)
            with self.assertRaisesRegex(ValueError, "CRC mismatch"):
                inspect_png(path)

    def test_manifest_checks_variants_and_dimensions(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            (root / "tex.png").write_bytes(make_png())
            manifest = {"textures": [{"index": 0, "width": 2, "height": 2,
                                      "variants": [{"png": "tex.png"}]}]}
            path = root / "textures_manifest.json"
            path.write_text(json.dumps(manifest), encoding="utf-8")
            self.assertEqual(validate_manifest(path)["png_variant_count"], 1)
            manifest["textures"][0]["width"] = 4
            path.write_text(json.dumps(manifest), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "dimensions disagree"):
                validate_manifest(path)

    def test_manifest_rejects_path_traversal(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            path = root / "textures_manifest.json"
            path.write_text(json.dumps({"textures": [{"width": 1, "height": 1,
                "variants": [{"png": "../outside.png"}]}]}), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "simple filename"):
                validate_manifest(path)


if __name__ == "__main__":
    unittest.main()
