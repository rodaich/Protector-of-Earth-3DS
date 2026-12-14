import tempfile, unittest, struct
from pathlib import Path
from test_psp_iso_plan import record, SECTOR
from psp_resource_pack import build_pack, pack_metadata_plan
class PackTest(unittest.TestCase):
    def test_roundtrip_and_rejection(self):
        with tempfile.TemporaryDirectory() as d:
            iso=Path(d)/"synthetic.iso"; pack=Path(d)/"resources.pak"
            data=bytearray(50*SECTOR); p=16*SECTOR
            data[p:p+7]=b"\x01CD001\x01"
            r=record(20,SECTOR,b"\0",2); data[p+156:p+156+len(r)]=r
            r=record(30,5,b"TEST;1"); data[20*SECTOR:20*SECTOR+len(r)]=r
            data[30*SECTOR:30*SECTOR+5]=b"hello"; iso.write_bytes(data)
            self.assertEqual(build_pack(iso,pack),1)
            b=pack.read_bytes(); self.assertEqual(b[:8],b"PSPRPK08")
            n,flags,lba,size=struct.unpack_from("<IIII",b,16)
            self.assertEqual((b[32:32+n],flags,size),(b"TEST",0,5))
            self.assertEqual(b[lba*SECTOR:lba*SECTOR+size],b"hello")
            self.assertLess(len(b),len(data))
            old=b; data[20*SECTOR+25]=128; iso.write_bytes(data)
            with self.assertRaises(ValueError): build_pack(iso,pack)
            self.assertEqual(pack.read_bytes(),old)
    def test_loose_tree_and_manifest(self):
        import hashlib, json
        with tempfile.TemporaryDirectory() as d:
            root=Path(d); iso=root/"a.iso"; resources=root/"resources"
            data=bytearray(50*SECTOR)
            p=16*SECTOR; data[p:p+7]=b"\x01CD001\x01"
            r=record(20,SECTOR,b"\0",2); data[p+156:p+156+len(r)]=r
            r=record(21,SECTOR,b"PSP_GAME",2); data[20*SECTOR:20*SECTOR+len(r)]=r
            r=record(30,5,b"TEST;1"); data[21*SECTOR:21*SECTOR+len(r)]=r
            data[30*SECTOR:30*SECTOR+5]=b"hello"; iso.write_bytes(data)
            self.assertEqual(build_pack(iso,resources,loose=True),2)
            self.assertEqual((resources/"PSP_GAME"/"TEST").read_bytes(),b"hello")
            manifest=json.loads((root/"resources-manifest.json").read_text())
            self.assertEqual(manifest["files"],[{"path":"PSP_GAME/TEST","bytes":5,
                "sha256":hashlib.sha256(b"hello").hexdigest(),"format":"original"}])
            self.assertFalse((root/"resources.pak").exists())
            index=(root/"resources.index").read_bytes()
            self.assertEqual(index[:8],b"PSPLS030")
            self.assertEqual(struct.unpack_from("<I",index,8),(2,))
            n,flags,size=struct.unpack_from("<III",index,12)
            self.assertEqual((index[24:24+n],flags,size),(b"PSP_GAME",1,0))
            pos=24+n
            n,flags,size=struct.unpack_from("<III",index,pos)
            self.assertEqual((index[pos+12:pos+12+n],flags,size),(b"PSP_GAME/TEST",0,5))
            # Fresh builds replace the old tree instead of mixing game versions.
            (resources/"stale").write_text("old")
            build_pack(iso,resources,loose=True)
            self.assertFalse((resources/"stale").exists())
            data[21*SECTOR+25]=128; iso.write_bytes(data)
            with self.assertRaises(ValueError): build_pack(iso,resources,loose=True)
            self.assertEqual((resources/"PSP_GAME"/"TEST").read_bytes(),b"hello")
    def test_alias_and_plan(self):
        with tempfile.TemporaryDirectory() as d:
            iso=Path(d)/"a.iso"; pack=Path(d)/"resources.pak"
            data=bytearray(50*SECTOR); p=16*SECTOR
            data[p:p+7]=b"\x01CD001\x01"
            r=record(20,SECTOR,b"\0",2); data[p+156:p+156+len(r)]=r
            r=record(30,5,b"A;1")+record(30,5,b"B;1")
            data[20*SECTOR:20*SECTOR+len(r)]=r
            data[30*SECTOR:30*SECTOR+5]=b"hello"; iso.write_bytes(data)
            self.assertEqual(build_pack(iso,pack,optimize=True),2)
            b=pack.read_bytes()
            n,flags,a,size=struct.unpack_from("<IIII",b,16)
            n,flags,c,size=struct.unpack_from("<IIII",b,32+n)
            self.assertEqual(a,c)
            self.assertEqual(b[a*SECTOR:a*SECTOR+size],b"hello")
            self.assertEqual(len(b),2*SECTOR)
            self.assertEqual(pack_metadata_plan(pack),[0])
    def test_content_dedup(self):
        with tempfile.TemporaryDirectory() as d:
            iso=Path(d)/"a.iso"; pack=Path(d)/"resources.pak"
            data=bytearray(50*SECTOR); p=16*SECTOR
            data[p:p+7]=b"\x01CD001\x01"
            r=record(20,SECTOR,b"\0",2); data[p+156:p+156+len(r)]=r
            r=record(30,5,b"A;1")+record(31,5,b"B;1")+record(32,5,b"C;1")
            data[20*SECTOR:20*SECTOR+len(r)]=r
            data[30*SECTOR:30*SECTOR+5]=b"hello"
            data[31*SECTOR:31*SECTOR+5]=b"hello"
            data[32*SECTOR:32*SECTOR+5]=b"world"
            iso.write_bytes(data)
            build_pack(iso,pack,optimize=True,deduplicate=True)
            b=pack.read_bytes(); pos=16; blocks=[]
            for expected in (b"hello",b"hello",b"world"):
                n,flags,lba,size=struct.unpack_from("<IIII",b,pos)
                blocks.append(lba); pos+=16+n
                self.assertEqual(b[lba*SECTOR:lba*SECTOR+size],expected)
            self.assertEqual(blocks[0],blocks[1])
            self.assertNotEqual(blocks[1],blocks[2])
if __name__=="__main__": unittest.main()
