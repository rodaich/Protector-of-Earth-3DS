import sys, tempfile, unittest, struct
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from tools.inspect_psp_binary import inspect_psp_binary, PspBinaryError

def make_elf(path,machine=8):
    raw=bytearray(52+32+40+4)
    raw[:16]=b"\x7fELF"+bytes([1,1,1])+bytes(9)
    struct.pack_into("<HHIIIIIHHHHHH",raw,16,2,machine,1,0x08804000,52,84,0,52,32,1,40,1,0)
    struct.pack_into("<8I",raw,52,1,124,0x08804000,0x08804000,4,8,5,4)
    struct.pack_into("<10I",raw,84,0,0,0,0,124,4,0,0,1,0)
    raw[124:128]=b"CODE"
    path.write_bytes(raw)

class PspBinaryTests(unittest.TestCase):
    def test_mips_elf(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/"EBOOT.ELF";make_elf(p)
            r=inspect_psp_binary(p)
            self.assertEqual(r["architecture"],"MIPS")
            self.assertTrue(r["loadable"])
            self.assertEqual(r["segments"][0]["filesz"],4)
    def test_rejects_out_of_bounds_segment(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/"bad.elf";make_elf(p)
            b=bytearray(p.read_bytes());struct.pack_into("<I",b,52+16,0xffffffff);p.write_bytes(b)
            with self.assertRaises(PspBinaryError):inspect_psp_binary(p)
    def test_detects_prx(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/"EBOOT.BIN";b=bytearray(0x150);b[:4]=b"\x7ePSP";b[10:17]=b"BEN10\0\0";p.write_bytes(b)
            r=inspect_psp_binary(p)
            self.assertEqual(r["format"],"PSP_PRX")
            self.assertIsNone(r["encrypted"])
            self.assertEqual(r["protection_status"], "undetermined")
if __name__=="__main__":unittest.main()
