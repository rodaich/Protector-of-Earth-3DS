import pathlib
import subprocess
import tempfile
import unittest
class PicaTextureRuntimeTests(unittest.TestCase):
    def test_p2tx_reader_bounds_and_metadata(self):
        root = pathlib.Path(__file__).resolve().parents[1]
        with tempfile.TemporaryDirectory() as tmp:
            exe = pathlib.Path(tmp) / "pica-texture-test"
            subprocess.run([
                "gcc", "-std=c11", "-Wall", "-Wextra", "-Werror",
                "-I", str(root / "3ds-test" / "source"),
                str(root / "tests" / "pica_texture_runtime_test.c"),
                str(root / "3ds-test" / "source" / "poe_texture.c"),
                "-o", str(exe)
            ], check=True)
            subprocess.run([str(exe)], check=True)
if __name__ == "__main__":
    unittest.main()
