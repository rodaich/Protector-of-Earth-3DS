import pathlib, shutil, subprocess, tempfile, unittest

class PoeGeCitro3dVboTests(unittest.TestCase):
    """Compile the renderer against a deferred-read GPU mock; this is not 3DS hardware validation."""
    def _run(self, synthetic):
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
                            f"-DPOE_GE_DIAGNOSTIC_SYNTHETIC_TRIANGLE={synthetic}", "-I", str(tmp),
                            str(tmp / "vbo_test.c"), str(tmp / "poe_ge_citro3d.c"),
                            str(tmp / "mock_citro3d.c"), str(tmp / "poe_psp_gum.c"),
                            str(tmp / "poe_ge_float.c"), "-lm", "-o", str(exe)], check=True)
            subprocess.run([str(exe)], check=True)
    def test_vbo_slices_without_synthetic_triangle(self): self._run(0)
    def test_vbo_slices_with_synthetic_triangle(self): self._run(1)

if __name__ == "__main__":
    unittest.main()
