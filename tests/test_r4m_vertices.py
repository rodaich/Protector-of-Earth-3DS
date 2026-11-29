import pathlib
import struct
import tempfile
import unittest
from tools.extract_r4m_vertices import extract

class R4MVertexTests(unittest.TestCase):
    def test_exports_candidate_vertex_points_without_faces(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=pathlib.Path(tmp); fi=bytearray(0x300)
            node,obj,mesh,vdesc,vertex_data=0x20,0x100,0x130,0x180,0x1a0
            struct.pack_into("<12I",fi,node,*([0]*8+[100,0xfffffff0,200,obj]))
            struct.pack_into("<12I",fi,obj,*([0]*8+[mesh,vdesc,vdesc,0x20]))
            fi[obj+0x10:obj+0x17]=b"TestObj"
            struct.pack_into("<I",fi,mesh+0x3c,vertex_data)
            struct.pack_into("<I",fi,mesh+0x40,2)
            fi[vertex_data:vertex_data+20]=bytes([1,2,3,4,10,20,30,255])+struct.pack("<3f",1.0,2.0,3.0)
            fi[vertex_data+20:vertex_data+40]=bytes([5,6,7,8,40,50,60,255])+struct.pack("<3f",4.0,5.0,6.0)
            (root/"fi.bin").write_bytes(fi)
            (root/"rel.bin").write_bytes(struct.pack("<2I",0x80000008,node))
            report=extract(root/"fi.bin",root/"rel.bin",root/"out")
            self.assertEqual(report["instance_streams_exported"],1)
            self.assertEqual(report["total_candidate_vertices"],2)
            ply=(root/"out"/"r4m_scene_points.ply").read_text()
            self.assertIn("element vertex 2",ply)
            self.assertIn("1 2 3 10 20 30 255 513 1027 0",ply)
            self.assertNotIn("element face",ply)

if __name__=="__main__": unittest.main()
