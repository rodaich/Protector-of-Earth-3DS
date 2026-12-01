import sys
import tempfile
import unittest
import zipfile
from pathlib import Path
import struct
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
sys.path.insert(0, str(ROOT / "windows-recompiler"))
from ben10_builder import (BuilderError, find_bundled_recompiler,
                             parse_param_sfo, safe_extract_sdk)


def make_sfo():
    entries = []
    keys = b"DISC_ID\0TITLE\0DISC_VERSION\0"
    values = b"ULUS-10307\0Ben 10: Protector of Earth\0" + b"1.01\0"
    key_offsets = [0, 8, 14]
    value_strings = [b"ULUS-10307\0", b"Ben 10: Protector of Earth\0", b"1.01\0"]
    data_offsets = [0, len(value_strings[0]), len(value_strings[0]) + len(value_strings[1])]
    for key_offset, value, data_offset in zip(key_offsets, value_strings, data_offsets):
        entries.append(struct.pack("<HHIII", key_offset, 0x0204, len(value), len(value), data_offset))
    header = b"\0PSF" + struct.pack("<IIII", 0x00000101, 20 + 16 * 3,
                                     20 + 16 * 3 + len(keys), 3)
    return header + b"".join(entries) + keys + values


class Ben10BuilderTests(unittest.TestCase):
    def test_parse_param_sfo_identity(self):
        parsed = parse_param_sfo(make_sfo())
        self.assertEqual(parsed["DISC_ID"], "ULUS-10307")
        self.assertEqual(parsed["TITLE"], "Ben 10: Protector of Earth")
        self.assertEqual(parsed["DISC_VERSION"], "1.01")

    def test_rejects_truncated_sfo(self):
        with self.assertRaises(BuilderError):
            parse_param_sfo(b"\0PSF")

    def test_sdk_import_needs_only_recompiler_and_excludes_persona_patch_list(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            archive = root / "sdk.zip"
            with zipfile.ZipFile(archive, "w") as z:
                prefix = "P3P3DS-Builder-0.3.3/"
                z.writestr(prefix + "sdk/bin/psp_recomp.exe", b"MZ")
                z.writestr(prefix + "sdk/VERSION", b"0.3.3")
                z.writestr(prefix + "sdk/patches.txt", b"Persona-specific patches")
                z.writestr(prefix + "sdk/include/psprecomp/runtime.hpp", b"#pragma once")
            destination = safe_extract_sdk(archive, root / "sdk")
            self.assertTrue((destination / "bin/psp_recomp.exe").is_file())
            self.assertTrue((destination / "include/psprecomp/runtime.hpp").is_file())
            self.assertFalse((destination / "patches.txt").exists())

    def test_finds_bundled_recompiler_beside_standalone_builder(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            executable = root / "Ben10-3DS-Builder.exe"
            executable.write_bytes(b"MZ")
            tool = root / "tools" / "psp_recomp.exe"
            tool.parent.mkdir()
            tool.write_bytes(b"MZ")
            with patch("ben10_builder.sys.executable", str(executable)):
                self.assertEqual(find_bundled_recompiler(), tool.resolve())

    def test_rejects_sdk_archive_without_recompiler(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            archive = root / "sdk.zip"
            with zipfile.ZipFile(archive, "w") as z:
                z.writestr("Builder/sdk/VERSION", "0.3.3")
            with self.assertRaises(BuilderError):
                safe_extract_sdk(archive, root / "out")


if __name__ == "__main__":
    unittest.main()
