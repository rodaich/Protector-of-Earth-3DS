import pathlib
import subprocess
import tempfile
import unittest
class PoeGeVertexTests(unittest.TestCase):
 def test_vtype_layout_and_bounded_decode(self):
  root=pathlib.Path(__file__).resolve().parents[1]
  with tempfile.TemporaryDirectory() as tmp:
   exe=pathlib.Path(tmp)/"poe-ge-vertex-test"
   subprocess.run(["gcc","-std=c11","-Wall","-Wextra","-Werror","-I",str(root/"3ds-test"/"source"),str(root/"tests"/"poe_ge_vertex_test.c"),str(root/"3ds-test"/"source"/"poe_ge_vertex.c"),"-o",str(exe)],check=True)
   subprocess.run([str(exe)],check=True)
if __name__=="__main__":unittest.main()
