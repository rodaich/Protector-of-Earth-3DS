import pathlib
import struct
import tempfile
import unittest

from tools.inspect_r4_archive import R4FormatError, decompress_hvs_lz, inspect


class HvsLzTests(unittest.TestCase):
    def test_literal_run(self):
        decoded, stats = decompress_hvs_lz(bytes([3]) + b"ABCD", 4)
        self.assertEqual(decoded, b"ABCD")
        self.assertEqual(stats["literal"], 1)

    def test_run_length(self):
        decoded, stats = decompress_hvs_lz(bytes([0x40, ord("Z")]), 2)
        self.assertEqual(decoded, b"ZZ")
        self.assertEqual(stats["run_length"], 1)

    def test_snapshot_back_reference(self):
        # First emit AB, then copy the preceding two bytes once.
        stream = bytes([1]) + b"AB" + bytes([0xFF, 0xF0])
        decoded, stats = decompress_hvs_lz(stream, 4)
        self.assertEqual(decoded, b"ABAB")
        self.assertEqual(stats["back_reference"], 1)

    def test_rejects_truncated_literal(self):
        with self.assertRaises(R4FormatError):
            decompress_hvs_lz(bytes([3]) + b"AB", 4)


class BigbHeaderTests(unittest.TestCase):
    def test_inspects_synthetic_raw_archive_and_extracts_metadata(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            archive = root / "sample.r4s"
            data_offset = 0x198
            header = bytearray(data_offset + 16)
            header[0:4] = b"BIGB"
            struct.pack_into("<I", header, 4, data_offset)
            struct.pack_into("<I", header, 8, 0xA3)
            struct.pack_into("<I", header, 12, 1)
            header[0x10:0x50] = b"Test archive\0".ljust(0x40, b"\0")
            header[0x50:0x7C] = b"unit-test\0".ljust(0x2C, b"\0")
            # audio sizes are zero; metadata blocks are stored raw (compressed size 0).
            struct.pack_into("<4I", header, 0x7C, 0, 0, 4, 4)
            struct.pack_into("<I", header, data_offset, 0)
            struct.pack_into("<I", header, data_offset + 4, 0)
            struct.pack_into("<I", header, data_offset + 8, 0)
            struct.pack_into("<I", header, data_offset + 12, 1)  # memory begins at 0x800
            archive.write_bytes(bytes(header) + b"geom" + struct.pack("<I", 0x80000001) + bytes(0x800 - (data_offset + 16 + 8)))

            out = root / "extract"
            report = inspect(archive, out)
            self.assertEqual(report["header"]["description"], "Test archive")
            self.assertEqual(report["blocks"]["relocations"]["entry_count"], 1)
            self.assertEqual(report["file_info_fourcc_hits"][0]["fourcc"], "geom")
            self.assertEqual((out / "file_info.bin").read_bytes(), b"geom")
            self.assertEqual((out / "relocations.bin").read_bytes(), struct.pack("<I", 0x80000001))


if __name__ == "__main__":
    unittest.main()
