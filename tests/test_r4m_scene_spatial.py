import json
import tempfile
import unittest
from pathlib import Path

from tools.analyze_r4m_scene_spatial import analyze


class R4MSceneSpatialTests(unittest.TestCase):
    def test_reports_bounds_duplicates_and_nearest_neighbors_without_scale(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            scene = root / "scene_instances.json"
            scene.write_text(json.dumps({
                "instances": [
                    {"name": "Plane44", "instance_offset": 32, "object_offset": 256,
                     "position_s16_candidate": [100, -16, 200],
                     "position_words_sign_extended_s16": True},
                    {"name": "Plane44", "instance_offset": 80, "object_offset": 256,
                     "position_s16_candidate": [100, -16, 200],
                     "position_words_sign_extended_s16": True},
                    {"name": "Rock", "instance_offset": 128, "object_offset": 384,
                     "position_s16_candidate": [103, -16, 204],
                     "position_words_sign_extended_s16": False},
                    {"name": "bad", "position_s16_candidate": [1, 2, 99999]},
                ]
            }), encoding="utf-8")

            report = analyze(scene, root / "out", neighbor_count=2)
            self.assertEqual(report["input_instance_count"], 4)
            self.assertEqual(report["valid_coordinate_count"], 3)
            self.assertEqual(report["rejected_coordinate_count"], 1)
            self.assertEqual(report["unique_position_count"], 2)
            self.assertEqual(report["duplicate_positions"][0]["count"], 2)
            self.assertEqual(report["axis_statistics"]["x"]["min"], 100)
            self.assertEqual(report["axis_statistics"]["y"]["min"], -16)
            self.assertEqual(report["sign_extended_s16_count"], 2)
            self.assertEqual(report["nearest_neighbors"][0]["nearest"][0]["distance_raw_units"], 0.0)
            self.assertIn("raw units only", report["coordinate_interpretation"])
            self.assertTrue((root / "out" / "scene_spatial_diagnostics.json").is_file())

    def test_rejects_invalid_neighbor_count(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            scene = root / "scene.json"
            scene.write_text(json.dumps({"instances": []}), encoding="utf-8")
            with self.assertRaises(ValueError):
                analyze(scene, root / "out", neighbor_count=0)


if __name__ == "__main__":
    unittest.main()
