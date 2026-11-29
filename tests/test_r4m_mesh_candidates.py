import pathlib
import struct
import tempfile
import unittest
from tools.extract_r4m_mesh_candidates import export

class R4MMeshCandidateTests(unittest.TestCase):
    def test_exports_triangle_strip_hypothesis_with_uvs(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=pathlib.Path(tmp); fi=bytearray(0x400)
            node,obj,mesh,vertex_data=0x20,0x100,0x140,0x200
            struct.pack_into("<12I",fi,node,*([0]*8+[1,2,3,obj]))
            struct.pack_into("<12I",fi,obj,*([0]*8+[mesh,0,0,0]))
            fi[obj+0x10:obj+0x17]=b"TestObj"
            struct.pack_into("<I",fi,mesh+0x3c,vertex_data)
            struct.pack_into("<I",fi,mesh+0x40,3)
            verts=[
                ((100,200),(10,20,30,255),(0.0,0.0,0.0)),
                ((300,400),(40,50,60,255),(1.0,0.0,0.0)),
                ((500,600),(70,80,90,255),(0.0,1.0,0.0)),
            ]
            for i,(uv,color,pos) in enumerate(verts):
                off=vertex_data+i*20
                struct.pack_into("<2H",fi,off,*uv)
                fi[off+4:off+8]=bytes(color)
                struct.pack_into("<3f",fi,off+8,*pos)
            (root/"fi.bin").write_bytes(fi)
            (root/"rel.bin").write_bytes(struct.pack("<2I",0x80000008,node))
            report=export(root/"fi.bin",root/"rel.bin",root/"out")
            self.assertEqual(report["object_count"],1)
            self.assertEqual(report["vertex_count"],3)
            self.assertEqual(report["candidate_triangle_count"],1)
            obj_text=(root/"out"/"scene_candidate.obj").read_text()
            self.assertIn("vt 0.0015259",obj_text)
            self.assertIn("f 1/1 2/2 3/3",obj_text)

if __name__=="__main__": unittest.main()
