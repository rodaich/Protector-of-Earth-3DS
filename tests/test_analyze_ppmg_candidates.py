import json
import struct
import tempfile
import unittest
from pathlib import Path

from tools.analyze_ppmg_candidates import analyze_ppmg, analyze_directory


def make_ppmg(path, vertices, triangles):
    data = bytearray(b"PPMG" + struct.pack("<HHII", 1, 0, len(vertices), len(triangles)))
    for vertex in vertices:
        data.extend(struct.pack("<8f", *vertex))
    for triangle in triangles:
        data.extend(struct.pack("<3H", *triangle))
    path.write_bytes(data)


class PPMGGeometryDiagnosticsTests(unittest.TestCase):
    def test_reports_bounds_uvs_and_degenerate_geometry(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "sample.ppmg"
            vertices = [
                (0, 0, 0, 0, 0, 1, 0, 0),
                (1, 0, 0, 0, 0, 1, 1, 0),
                (0, 1, 0, 0, 0, 1, 0, 1),
                (2, 2, 2, 0, 0, 0, 1, 1),
            ]
            make_ppmg(path, vertices, [(0, 1, 2), (0, 0, 3)])
            result = analyze_ppmg(path)
            self.assertEqual(result["vertices"], 4)
            self.assertEqual(result["triangles"], 2)
            self.assertEqual(result["extents"], [2.0, 2.0, 2.0])
            self.assertEqual(result["uv_min"], [0.0, 0.0])
            self.assertEqual(result["uv_max"], [1.0, 1.0])
            self.assertEqual(result["zero_normals"], 1)
            self.assertEqual(result["unreferenced_vertices"], 0)
            self.assertEqual(result["triangles_repeated_indices"], 1)
            self.assertEqual(result["candidate_role"], "UNKNOWN_REQUIRES_VISUAL_INSPECTION")

    def test_rejects_invalid_index_and_trailing_data(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "bad.ppmg"
            vertices = [(0, 0, 0, 0, 0, 1, 0, 0)] * 3
            make_ppmg(path, vertices, [(0, 1, 9)])
            with self.assertRaises(ValueError):
                analyze_ppmg(path)
            make_ppmg(path, vertices, [(0, 1, 2)])
            path.write_bytes(path.read_bytes() + b"x")
            with self.assertRaises(ValueError):
                analyze_ppmg(path)

    def test_writes_machine_and_spreadsheet_reports(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            source, output = root / "src", root / "out"
            source.mkdir()
            make_ppmg(source / "one.ppmg",
                      [(0, 0, 0, 0, 0, 1, 0, 0),
                       (1, 0, 0, 0, 0, 1, 1, 0),
                       (0, 1, 0, 0, 0, 1, 0, 1)], [(0, 1, 2)])
            report = analyze_directory(source, output)
            self.assertEqual(report["analyzed_count"], 1)
            self.assertTrue((output / "ppmg_geometry_report.json").is_file())
            self.assertTrue((output / "ppmg_geometry_report.csv").is_file())
            self.assertTrue((output / "ppmg_wireframe_contact_sheet.svg").is_file())
            saved = json.loads((output / "ppmg_geometry_report.json").read_text())
            self.assertEqual(saved["role_assignments"], 0)


if __name__ == "__main__":
    unittest.main()
