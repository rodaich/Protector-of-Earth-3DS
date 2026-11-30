import sys, tempfile, unittest, struct
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from pipeline import validate_ppmg

class PpmgValidationTests(unittest.TestCase):
    def test_valid_ppmg(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/"mesh.ppmg"
            header=b"PPMG"+struct.pack("<HHII",1,0,3,1)
            vertices=struct.pack("<24f", *([0.0,0.0,0.0, 0.0,0.0,1.0, 0.0,0.0]*3))
            triangles=struct.pack("<3H",0,1,2)
            p.write_bytes(header+vertices+triangles)
            result=validate_ppmg(p)
            self.assertEqual(result["vertices"],3)
            self.assertEqual(result["triangles"],1)
    def test_rejects_out_of_range_index(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/"bad.ppmg"
            header=b"PPMG"+struct.pack("<HHII",1,0,3,1)
            vertices=struct.pack("<24f", *([0.0]*24))
            p.write_bytes(header+vertices+struct.pack("<3H",0,1,3))
            with self.assertRaises(ValueError): validate_ppmg(p)
    def test_rejects_trailing_bytes(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/"trailing.ppmg"
            header=b"PPMG"+struct.pack("<HHII",1,0,3,1)
            vertices=struct.pack("<24f", *([0.0]*24))
            p.write_bytes(header+vertices+struct.pack("<3H",0,1,2)+b"x")
            with self.assertRaises(ValueError): validate_ppmg(p)

if __name__=="__main__":unittest.main()
