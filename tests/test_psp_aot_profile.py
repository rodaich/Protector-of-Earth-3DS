import sys
import tempfile
import unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
from psp_aot_profile import read_profile, prepare

class ProfileTest(unittest.TestCase):
    def test_exact_profile(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp); f=p/"hot-pc-profile.txt"; sha="a"*64
            f.write_text(f"PSP_HOT_PC_V24\nboot_sha256={sha}\n08801000 12\n08802000 3\n")
            (p/"generated_unit_0.cpp").write_text("case 0x08801000u: break;")
            (p/"generated_unit_1.cpp").write_text("case 0x08802000: break;")
            (p/"generated_unit_2.cpp").write_text("int x=0x08801000;")
            self.assertEqual(prepare(p,f,sha),["generated_unit_0.cpp","generated_unit_1.cpp"])
            self.assertEqual(read_profile(f,"b"*64),{})
            f.write_text(f.read_text()+"bad\n")
            self.assertEqual(prepare(p,f,sha),[])
if __name__ == "__main__": unittest.main()
