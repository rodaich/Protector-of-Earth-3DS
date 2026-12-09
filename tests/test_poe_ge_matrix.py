import pathlib, subprocess, tempfile, unittest
class PoeGeMatrixTests(unittest.TestCase):
 def test_ge_matrix_state(self):
  root=pathlib.Path(__file__).resolve().parents[1];src=root/"3ds-test"/"source"
  with tempfile.TemporaryDirectory() as tmp:
   exe=pathlib.Path(tmp)/"matrix-test"
   subprocess.run(["gcc","-std=c11","-Wall","-Wextra","-Werror","-I",str(src),str(root/"tests"/"poe_ge_matrix_test.c"),str(src/"poe_ge_matrix.c"),str(src/"poe_ge_float.c"),str(src/"poe_psp_gum.c"),"-lm","-o",str(exe)],check=True)
   subprocess.run([str(exe)],check=True)
if __name__=="__main__":unittest.main()
