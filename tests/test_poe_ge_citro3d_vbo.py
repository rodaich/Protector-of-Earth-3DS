import pathlib, shutil, subprocess, tempfile, unittest

class PoeGeCitro3dVboTests(unittest.TestCase):
    """Host-side deferred-read GPU mock; does not validate actual New 3DS hardware.\n    Also checks that FrameEnd flushes only the command list after explicit VBO cache publication."""
    def _run(self, synthetic, orientation):
        root = pathlib.Path(__file__).resolve().parents[1]
        src, mock = root / "3ds-test" / "source", root / "tests" / "mock3ds"
        with tempfile.TemporaryDirectory() as tmp:
            tmp = pathlib.Path(tmp)
            for f in ("poe_ge_citro3d.c", "poe_ge_citro3d.h", "poe_psp_gum.c", "poe_psp_gum.h", "poe_ge_float.c", "poe_ge_float.h"):
                shutil.copy(src / f, tmp / f)
            for f in mock.iterdir():
                shutil.copy(f, tmp / f.name)
            shutil.copy(root / "tests" / "poe_ge_citro3d_vbo_test.c", tmp / "vbo_test.c")
            exe = tmp / "t"
            subprocess.run(["gcc", "-std=c11", "-Wall", "-Wextra", "-Wno-unused-function",
                            "-DPOE_GE_DIAGNOSTIC_SOLID_MAGENTA=0",
                            f"-DPOE_GE_DIAGNOSTIC_SYNTHETIC_TRIANGLE={synthetic}",
                            f"-DPOE_GE_DIAGNOSTIC_ORIENTATION={orientation}", "-I", str(tmp),
                            str(tmp / "vbo_test.c"), str(tmp / "poe_ge_citro3d.c"),
                            str(tmp / "mock_citro3d.c"), str(tmp / "poe_psp_gum.c"),
                            str(tmp / "poe_ge_float.c"), "-lm", "-o", str(exe)], check=True)
            subprocess.run([str(exe)], check=True)
    def test_plain(self): self._run(0, 0)
    def test_synthetic_triangle(self): self._run(1, 0)
    def test_orientation_pattern(self): self._run(0, 1)

if __name__ == "__main__":
    unittest.main()
