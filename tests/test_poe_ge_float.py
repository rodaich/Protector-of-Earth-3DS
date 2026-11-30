import pathlib, subprocess, tempfile, unittest
class PoeGeFloatTests(unittest.TestCase):
 def test_ge_float24_conversion(self):
  root=pathlib.Path(__file__).resolve().parents[1]
  with tempfile.TemporaryDirectory() as tmp:
   exe=pathlib.Path(tmp)/"poe-ge-float-test"
   subprocess.run(["gcc","-std=c11","-Wall","-Wextra","-Werror","-I",str(root/"3ds-test"/"source"),str(root/"tests"/"poe_ge_float_test.c"),str(root/"3ds-test"/"source"/"poe_ge_float.c"),"-lm","-o",str(exe)],check=True)
   subprocess.run([str(exe)],check=True)
if __name__=="__main__":unittest.main()
