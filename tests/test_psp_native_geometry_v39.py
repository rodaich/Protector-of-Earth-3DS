import sys
import tempfile
import unittest
from pathlib import Path
import struct
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"tools"))
from psp_native_geometry import build_geometry_pack
from psp_native_textures import checksum
class GeometryBank(unittest.TestCase):
    def test_pack_validation_and_sort(self):
        digest="a"*64
        def record(address,raw,native):
            return struct.pack("<8I",address,1,2,0,len(raw),36,checksum(raw),checksum(native))+raw+native
        one=record(0x8000120,b"abcd",b"A"*72)
        two=record(0x8000100,b"efgh",b"B"*72)
        with tempfile.TemporaryDirectory() as d:
            raw=Path(d)/"raw";out=Path(d)/"native"
            header=b"P3GRAW39"+digest.encode()
            raw.write_bytes(header+one+two+one)
            stats=build_geometry_pack(raw,out,digest)
            self.assertEqual(stats["entries"],2)
            self.assertEqual(struct.unpack_from("<I",out.read_bytes(),72)[0],0x8000100)
            for damaged in (header+one[:-1],header+one[:-1]+b"X",header+one+record(0x8000120,b"abcd",b"C"*72)):
                raw.write_bytes(damaged)
                with self.assertRaises(ValueError):build_geometry_pack(raw,out,digest)
            raw.write_bytes(header+one)
            with self.assertRaises(ValueError):build_geometry_pack(raw,out,"b"*64)
            self.assertEqual(out.read_bytes()[:8],b"P3GNAT39")
if __name__=="__main__":unittest.main()
