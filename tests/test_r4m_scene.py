import pathlib
import struct
import tempfile
import unittest
from tools.extract_r4m_scene import extract

class R4MSceneTests(unittest.TestCase):
    def test_extracts_named_scene_instance(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=pathlib.Path(tmp)
            fi=bytearray(0x200)
            node,obj=0x20,0x100
            # Node record stores candidate signed-16 XYZ and object pointer at +0x2c.
            struct.pack_into("<12I",fi,node,*([0]*8+[100,0xfffffff0,200,obj]))
            struct.pack_into("<12I",fi,obj,*([0]*4+[0]*4+[0x120,0x140,0x160,0x20]))
            fi[obj+0x10:obj+0x18]=b"Plane44\\0"
            (root/"fi.bin").write_bytes(fi)
            (root/"rel.bin").write_bytes(struct.pack("<2I",0x80000008,node))
            report=extract(root/"fi.bin",root/"rel.bin",root/"out")
            self.assertEqual(report["instance_count"],1)
            item=report["instances"][0]
            self.assertEqual(item["name"],"Plane44")
            self.assertEqual(item["position_s16_candidate"],[100,-16,200])
            self.assertTrue(item["position_words_sign_extended_s16"])
            self.assertTrue((root/"out"/"scene_instances.csv").exists())

if __name__=="__main__": unittest.main()
