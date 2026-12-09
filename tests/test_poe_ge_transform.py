import pathlib, subprocess, tempfile, unittest
class PoeGeTransformTests(unittest.TestCase):
 def test_clip_and_viewport_transform(self):
  root=pathlib.Path(__file__).resolve().parents[1]
  with tempfile.TemporaryDirectory() as tmp:
   exe=pathlib.Path(tmp)/"poe-ge-transform-test"
   subprocess.run(["gcc","-std=c11","-Wall","-Wextra","-Werror","-I",str(root/"3ds-test"/"source"),str(root/"tests"/"poe_ge_transform_test.c"),str(root/"3ds-test"/"source"/"poe_ge_transform.c"),str(root/"3ds-test"/"source"/"poe_psp_gum.c"),str(root/"3ds-test"/"source"/"poe_ge_float.c"),"-lm","-o",str(exe)],check=True)
   subprocess.run([str(exe)],check=True)
if __name__=="__main__": unittest.main()
