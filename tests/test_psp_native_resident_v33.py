import pathlib
import subprocess
import tempfile
import unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class ResidentTextureTest(unittest.TestCase):
    def test_full_partial_zero_and_corrupt(self):
        with tempfile.TemporaryDirectory() as d:
            d=pathlib.Path(d);exe=d/"test"
            subprocess.run(["g++","-std=c++17","-O2","-Wall","-Wextra","-Werror","-fsanitize=undefined",
                            str(ROOT/"tests/psp_native_texture_v33_test.cpp"),"-o",str(exe)],check=True)
            subprocess.run([str(exe),str(d/"synthetic.bin")],check=True)
if __name__=="__main__":unittest.main()
