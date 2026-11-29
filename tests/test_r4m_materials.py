import pathlib
import struct
import tempfile
import unittest
from tools.extract_r4m_materials import extract

class R4MMaterialTests(unittest.TestCase):
    def test_maps_instance_material_to_texture_relocation(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=pathlib.Path(tmp); fi=bytearray(0x300)
            node,obj,mesh,material,texture=0x20,0x80,0x120,0x160,0x200
            struct.pack_into("<12I",fi,node,*([0]*8+[1,2,3,obj]))
            struct.pack_into("<12I",fi,obj,*([0]*8+[mesh,0,0,0]))
            fi[obj+0x10:obj+0x17]=b"Crate01"
            struct.pack_into("<I",fi,mesh,material)
            struct.pack_into("<8I",fi,material,0xffffffff,0,texture,0x01080003,0,0xbfbfbfbf,0x3f400000,0x3e800000)
            struct.pack_into("<9I",fi,texture,0x00623800,64,64,0,0,0x240,4,1,0x280)
            (root/"fi.bin").write_bytes(fi)
            (root/"rel.bin").write_bytes(struct.pack("<4I",0x80000008,node,0x80000001,texture))
            report=extract(root/"fi.bin",root/"rel.bin",root/"out")
            self.assertEqual(report["instance_count"],1)
            self.assertEqual(report["linked_instance_count"],1)
            self.assertEqual(report["unique_linked_texture_count"],1)
            row=report["instances"][0]
            self.assertEqual(row["name"],"Crate01")
            self.assertEqual(row["texture_width"],64)
            self.assertEqual(row["texture_storage_code"],4)


    def test_follows_texture_wrapper_to_relocated_texture(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=pathlib.Path(tmp); fi=bytearray(0x300)
            node,obj,mesh,material,wrapper,texture=0x20,0x80,0x120,0x160,0x1c0,0x200
            struct.pack_into("<12I",fi,node,*([0]*8+[1,2,3,obj]))
            struct.pack_into("<12I",fi,obj,*([0]*8+[mesh,0,0,0]))
            fi[obj+0x10:obj+0x17]=b"SkyObj\\0"
            struct.pack_into("<I",fi,mesh,material)
            struct.pack_into("<8I",fi,material,0xffffffff,0,wrapper,0x01080003,0,0xbfbfbfbf,0x3f400000,0x3e800000)
            struct.pack_into("<I",fi,wrapper,0x0062387c)
            struct.pack_into("<2I",fi,wrapper+4,64,64)
            struct.pack_into("<I",fi,wrapper+0x30,texture)
            struct.pack_into("<9I",fi,texture,0x00623800,64,64,0,0,0x240,4,1,0x280)
            (root/"fi.bin").write_bytes(fi)
            (root/"rel.bin").write_bytes(struct.pack("<4I",0x80000008,node,0x80000001,texture))
            report=extract(root/"fi.bin",root/"rel.bin",root/"out")
            row=report["instances"][0]
            self.assertEqual(report["linked_instance_count"],1)
            self.assertEqual(row["texture_wrapper_offset"],wrapper)
            self.assertEqual(row["texture_offset"],texture)
            self.assertEqual(row["status"],"linked through texture wrapper")

if __name__=="__main__": unittest.main()
