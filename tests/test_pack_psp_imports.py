import tempfile
import unittest
from pathlib import Path

from tests.test_psp_prx_inspect import make_elf_with_psp_import
from tools.pack_psp_imports import build_manifest, main


class PackPspImportsTests(unittest.TestCase):
    def test_relocates_function_stubs_and_skips_variables(self):
        manifest, warnings = build_manifest(make_elf_with_psp_import(), 0x08804000)
        self.assertEqual(warnings, [])
        lines = manifest.splitlines()
        self.assertEqual(lines[0], "B10I 1")
        self.assertEqual([line for line in lines if line.startswith("0x")], [
            "0x08808000 sceTest 0x11111111",
            "0x08808008 sceTest 0x22222222",
        ])

    def test_cli_writes_manifest(self):
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp) / "EBOOT.BIN"
            source.write_bytes(make_elf_with_psp_import())
            output = Path(tmp) / "imports.b10i"
            self.assertEqual(main([str(source), "-o", str(output), "--load-base", "0"]), 0)
            self.assertIn("0x00004000 sceTest 0x11111111", output.read_text())


if __name__ == "__main__":
    unittest.main()
