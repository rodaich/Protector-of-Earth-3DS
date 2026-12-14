import pathlib
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest

ROOT=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"tools"))
from psp_native_textures import build_native_pack,read_capture

class NativeTextureTest(unittest.TestCase):
    def test_cross_language_roundtrip(self):
        with tempfile.TemporaryDirectory() as d:
            d=pathlib.Path(d);exe=d/"native-tex";raw=d/"raw";bank=d/"native.bin"
            subprocess.run(["g++","-std=c++17","-O2","-Wall","-Wextra","-Werror","-fsanitize=undefined",
                            str(ROOT/"tests/psp_native_texture_v32_test.cpp"),"-o",str(exe)],check=True)
            subprocess.run([str(exe),"capture",str(raw)],check=True)
            result=build_native_pack(raw,bank)
            self.assertEqual(result["entries"],4)
            subprocess.run([str(exe),"verify",str(bank)],check=True)
            original=bank.read_bytes()
            corrupted=bytearray(original);corrupted[-1]^=1;bank.write_bytes(corrupted)
            subprocess.run([str(exe),"corrupt",str(bank)],check=True)
            bank.write_bytes(original[:-1])
            subprocess.run([str(exe),"invalid",str(bank)],check=True)
            broken=bytearray(original);struct.pack_into("<I",broken,8,0xffffffff);bank.write_bytes(broken)
            subprocess.run([str(exe),"invalid",str(bank)],check=True)
            raw.write_bytes(raw.read_bytes()[:-1])
            with self.assertRaises(ValueError):read_capture(raw)
    def test_bad_capture_never_overwrites_bank(self):
        with tempfile.TemporaryDirectory() as d:
            d=pathlib.Path(d);raw=d/"r";bank=d/"b"
            raw.write_bytes(b"P3NTRAW1");bank.write_bytes(b"existing")
            with self.assertRaises(ValueError):build_native_pack(raw,bank)
            self.assertEqual(bank.read_bytes(),b"existing")

if __name__=="__main__":unittest.main()
