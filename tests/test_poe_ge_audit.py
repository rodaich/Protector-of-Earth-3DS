import pathlib
import subprocess
import tempfile
import unittest
class PoeGeAuditTests(unittest.TestCase):
 def test_bounded_command_stream_audit(self):
  root=pathlib.Path(__file__).resolve().parents[1]
  with tempfile.TemporaryDirectory() as tmp:
   exe=pathlib.Path(tmp)/"poe-ge-audit-test"
   subprocess.run(["gcc","-std=c11","-Wall","-Wextra","-Werror","-I",str(root/"3ds-test"/"source"),str(root/"tests"/"poe_ge_audit_test.c"),str(root/"3ds-test"/"source"/"poe_ge.c"),"-o",str(exe)],check=True)
   subprocess.run([str(exe)],check=True)
if __name__=="__main__": unittest.main()
