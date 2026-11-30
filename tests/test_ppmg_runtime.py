import pathlib
import shutil
import struct
import subprocess
import tempfile
import unittest

from tools.obj_to_ppmg import convert_obj


ROOT = pathlib.Path(__file__).resolve().parents[1]


class PpmgRuntimeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.cc = shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")
        if not cls.cc:
            raise unittest.SkipTest("host C compiler unavailable")

    def test_c_reader_accepts_valid_and_rejects_bad_index(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            obj = root / "triangle.obj"
            mesh = root / "triangle.ppmg"
            exe = root / "ppmg-reader-test"
            obj.write_text("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n", encoding="utf-8")
            convert_obj(obj, mesh)
            subprocess.run([
                self.cc, "-std=c99", "-Wall", "-Wextra", "-Werror",
                "-I", str(ROOT / "3ds-test" / "source"),
                str(ROOT / "tests" / "ppmg_reader_test.c"),
                str(ROOT / "3ds-test" / "source" / "poe_mesh.c"),
                "-lm", "-o", str(exe)
            ], check=True, capture_output=True, text=True)
            subprocess.run([str(exe), str(mesh)], check=True, capture_output=True, text=True)

            data = bytearray(mesh.read_bytes())
            struct.pack_into("<H", data, 16 + 3*32, 0xFFFF)
            bad = root / "bad-index.ppmg"
            bad.write_bytes(data)
            subprocess.run([str(exe), str(bad), "reject"], check=True, capture_output=True, text=True)

            truncated = root / "truncated.ppmg"
            truncated.write_bytes(mesh.read_bytes()[:-1])
            subprocess.run([str(exe), str(truncated), "reject"], check=True,
                           capture_output=True, text=True)

            trailing = root / "trailing.ppmg"
            trailing.write_bytes(mesh.read_bytes() + b"EXTRA")
            subprocess.run([str(exe), str(trailing), "reject"], check=True,
                           capture_output=True, text=True)


if __name__ == "__main__":
    unittest.main()
