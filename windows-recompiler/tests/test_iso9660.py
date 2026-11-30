import sys, tempfile, unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from iso9660 import Iso9660, IsoError, SECTOR

def both16(v): return v.to_bytes(2,"little")+v.to_bytes(2,"big")
def both32(v): return v.to_bytes(4,"little")+v.to_bytes(4,"big")
def record(name,extent,size,flags=0):
    ident=name.encode("ascii")
    length=33+len(ident)+(1 if len(ident)%2==0 else 0)
    b=bytearray(length); b[0]=length; b[1]=0
    b[2:10]=both32(extent); b[10:18]=both32(size); b[25]=flags
    b[28:32]=both16(1); b[32]=len(ident); b[33:33+len(ident)]=ident
    return bytes(b)
def make_iso(path):
    sectors=24; image=bytearray(sectors*SECTOR)
    pvd=memoryview(image)[16*SECTOR:17*SECTOR]
    pvd[0]=1;pvd[1:6]=b"CD001";pvd[6]=1
    pvd[80:88]=both32(sectors);pvd[128:132]=both16(SECTOR)
    root=record("\x00",20,SECTOR,2);pvd[156:156+len(root)]=root
    term=memoryview(image)[17*SECTOR:18*SECTOR];term[0]=255;term[1:6]=b"CD001";term[6]=1
    directory=record("\x00",20,SECTOR,2)+record("\x01",20,SECTOR,2)
    directory+=record("PSP_GAME",21,SECTOR,2)
    image[20*SECTOR:20*SECTOR+len(directory)]=directory
    child=record("\x00",21,SECTOR,2)+record("\x01",20,SECTOR,2)
    child+=record("PARAM.SFO;1",22,5)
    image[21*SECTOR:21*SECTOR+len(child)]=child
    image[22*SECTOR:22*SECTOR+5]=b"PARAM"
    path.write_bytes(image)

class IsoTests(unittest.TestCase):
    def test_walk_and_extract(self):
        with tempfile.TemporaryDirectory() as d:
            iso=Path(d)/"test.iso"; out=Path(d)/"out";make_iso(iso)
            reader=Iso9660(iso)
            try:
                entries=list(reader.walk())
                self.assertEqual([e.path for e in entries],["PSP_GAME","PSP_GAME/PARAM.SFO"])
                files=reader.extract(out)
                self.assertEqual(len(files),1)
                self.assertEqual((out/"PSP_GAME"/"PARAM.SFO").read_bytes(),b"PARAM")
            finally:reader.close()
    def test_reject_non_iso(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/"bad.iso";p.write_bytes(b"x"*(20*SECTOR))
            with self.assertRaises(IsoError):Iso9660(p)
if __name__=="__main__":unittest.main()
