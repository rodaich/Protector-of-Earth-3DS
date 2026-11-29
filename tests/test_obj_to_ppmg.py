import pathlib
import struct
import tempfile
import unittest

from tools.obj_to_ppmg import convert_obj, ObjError


class ObjToPpmgTests(unittest.TestCase):
    def test_quad_is_triangulated_and_centered(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            src = root / "quad.obj"
            out = root / "quad.ppmg"
            src.write_text(
                "v 0 0 0\nv 2 0 0\nv 2 2 0\nv 0 2 0\n"
                "vt 0 0\nvt 1 0\nvt 1 1\nvt 0 1\n"
                "f 1/1 2/2 3/3 4/4\n", encoding="utf-8")
            report = convert_obj(src, out)
            data = out.read_bytes()
            self.assertEqual(report["triangles"], 2)
            self.assertEqual(report["vertices"], 4)
            self.assertEqual(struct.unpack_from("<4sHHII", data), (b"PPMG", 1, 0, 4, 2))
            coords = [struct.unpack_from("<8f", data, 16+i*32)[:3] for i in range(4)]
            self.assertEqual(min(v[0] for v in coords), -1.0)
            self.assertEqual(max(v[0] for v in coords), 1.0)
            self.assertEqual(len(data), 16 + 4*32 + 2*6)

    def test_rejects_zero_index(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            src = root / "bad.obj"
            src.write_text("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 0 2 3\n", encoding="utf-8")
            with self.assertRaises(ObjError):
                convert_obj(src, root / "bad.ppmg")

    def test_rejects_existing_output(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            src = root / "triangle.obj"
            src.write_text("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n", encoding="utf-8")
            out = root / "mesh.ppmg"
            out.write_bytes(b"keep")
            with self.assertRaises(ObjError):
                convert_obj(src, out)


if __name__ == "__main__":
    unittest.main()
