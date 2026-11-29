import pathlib
import struct
import tempfile
import unittest
from tools.split_r4m_candidate_obj import split_and_convert

class R4MObjToPPMGTests(unittest.TestCase):
    def test_splits_and_converts_each_obj_object(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=pathlib.Path(tmp)
            source=root/"candidate.obj"
            source.write_text(
                "mtllib candidate.mtl\n"
                "o first\n"
                "v 0 0 0\nv 1 0 0\nv 0 1 0\n"
                "vt 0 0\nvt 1 0\nvt 0 1\n"
                "f 1/1 2/2 3/3\n"
                "o second\n"
                "v 2 0 0\nv 3 0 0\nv 2 1 0\n"
                "vt 0 0\nvt 1 0\nvt 0 1\n"
                "f 4/4 5/5 6/6\n",
                encoding="utf-8")
            report=split_and_convert(source,root/"out")
            self.assertEqual(report["object_count"],2)
            self.assertEqual(report["converted_count"],2)
            for item in report["objects"]:
                path=root/"out"/item["ppmg"]
                data=path.read_bytes()
                self.assertEqual(data[:4],b"PPMG")
                nv,nt=struct.unpack_from("<II",data,8)
                self.assertGreaterEqual(nv,3)
                self.assertEqual(nt,1)
                self.assertEqual(len(data),16+32*nv+6*nt)

if __name__=="__main__": unittest.main()
