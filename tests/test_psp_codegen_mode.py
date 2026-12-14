import sys
import tempfile
import unittest
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]/"tools"))
from psp_codegen_mode import codegen_options,audit_generated

class TestProductionMode(unittest.TestCase):
    def test_arguments(self):
        self.assertEqual(codegen_options(36),[])
        self.assertEqual(codegen_options(37),["--no-transfer-records"])
        self.assertEqual(codegen_options(37,True),[])
    def test_audit(self):
        with tempfile.TemporaryDirectory() as path:
            p=Path(path)/"generated_unit_0000.cpp"
            p.write_text("void test(){ rt.record_transfer(1,2,3); rt . record_transfer (4,5,6); }")
            self.assertEqual(audit_generated(path,False)["transfer_record_calls"],2)
            with self.assertRaises(ValueError):audit_generated(path,True)
            p.write_text("void test(){ /* no diagnostic calls */ }")
            a=audit_generated(path,True)
            self.assertEqual(a["transfer_record_calls"],0)
            self.assertEqual(a["generated_cpp_bytes"],p.stat().st_size)
            self.assertEqual(a["translation_units"],1)
            self.assertTrue(a["transfer_recording_omitted"])
            p.unlink()
            with self.assertRaises(ValueError):audit_generated(path,True)

if __name__=="__main__":unittest.main()
