import pathlib, subprocess, tempfile, unittest
class PoeGeAddressTests(unittest.TestCase):
 def test_base_offset_origin_addressing(self):
  root=pathlib.Path(__file__).resolve().parents[1]
  with tempfile.TemporaryDirectory() as tmp:
   exe=pathlib.Path(tmp)/"poe-ge-address-test"
   subprocess.run(["gcc","-std=c11","-Wall","-Wextra","-Werror","-I",str(root/"3ds-test"/"source"),str(root/"tests"/"poe_ge_address_test.c"),str(root/"3ds-test"/"source"/"poe_ge_address.c"),"-o",str(exe)],check=True)
   subprocess.run([str(exe)],check=True)
if __name__=="__main__":unittest.main()
