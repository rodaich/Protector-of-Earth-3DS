import pathlib
import shutil
import subprocess
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]


class PoeAnimationRuntimeTests(unittest.TestCase):
    def test_skeleton_hierarchy_and_keyframe_interpolation(self):
        cc = shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")
        if not cc:
            self.skipTest("host C compiler unavailable")
        with tempfile.TemporaryDirectory() as tmp:
            exe = pathlib.Path(tmp) / "poe-anim-test"
            subprocess.run([
                cc, "-std=c11", "-Wall", "-Wextra", "-Werror",
                "-I", str(ROOT / "3ds-test" / "source"),
                str(ROOT / "tests" / "poe_anim_test.c"),
                str(ROOT / "3ds-test" / "source" / "poe_anim.c"),
                "-lm", "-o", str(exe)
            ], check=True, capture_output=True, text=True)
            subprocess.run([str(exe)], check=True, capture_output=True, text=True)


if __name__ == "__main__":
    unittest.main()
