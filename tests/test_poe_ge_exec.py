import pathlib
import subprocess
import tempfile
import unittest

class PoeGeExecTests(unittest.TestCase):
    def test_bounded_display_list_control_flow(self):
        root = pathlib.Path(__file__).resolve().parents[1]
        with tempfile.TemporaryDirectory() as tmp:
            exe = pathlib.Path(tmp) / "poe-ge-exec-test"
            subprocess.run([
                "gcc", "-std=c11", "-Wall", "-Wextra", "-Werror",
                "-I", str(root / "3ds-test" / "source"),
                str(root / "tests" / "poe_ge_exec_test.c"),
                str(root / "3ds-test" / "source" / "poe_ge_exec.c"),
                str(root / "3ds-test" / "source" / "poe_ge_address.c"),
                str(root / "3ds-test" / "source" / "poe_ge_state.c"),
                str(root / "3ds-test" / "source" / "poe_ge_vertex.c"),
                str(root / "3ds-test" / "source" / "poe_ge_float.c"),
                str(root / "3ds-test" / "source" / "poe_ge_matrix.c"),
                str(root / "3ds-test" / "source" / "poe_psp_gum.c"),
                str(root / "3ds-test" / "source" / "poe_ge_pipeline.c"),
                str(root / "3ds-test" / "source" / "poe_ge_primitive.c"),
                str(root / "3ds-test" / "source" / "poe_ge_transform.c"), "-lm",
                str(root / "3ds-test" / "source" / "poe_ge_matrix.c"),
                str(root / "3ds-test" / "source" / "poe_psp_gum.c"),
                "-lm",
                "-o", str(exe)
            ], check=True)
            subprocess.run([str(exe)], check=True)

if __name__ == "__main__":
    unittest.main()
