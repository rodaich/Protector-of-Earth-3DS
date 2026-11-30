import json
import tempfile
import unittest
from pathlib import Path

from tools.analyze_r4m_scene_reference_crosscheck import analyze


class R4MSceneReferenceCrosscheckTests(unittest.TestCase):
    def test_matches_known_offsets_and_separates_self_from_cross_instance(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            scene = root / "scene.json"
            materials = root / "materials.json"
            words_a = ["0"] * 12
            words_a[0] = "0x00000100"
            words_a[1] = "0x00000200"
            words_a[2] = "0x00000300"
            words_a[11] = "0x00000200"
            words_b = ["0"] * 12
            words_b[0] = "0x00000130"
            words_b[1] = "0x00000200"
            words_b[2] = "0x00000100"
            words_b[3] = "0x00000400"
            words_b[11] = "0x00000400"
            scene.write_text(json.dumps({"instance_record_bytes": 0x30, "instances": [
                {"name": "A", "instance_offset": 0x100, "object_offset": 0x200,
                 "instance_record_words": words_a},
                {"name": "B", "instance_offset": 0x130, "object_offset": 0x400,
                 "instance_record_words": words_b},
            ]}), encoding="utf-8")
            materials.write_text(json.dumps({"instances": [
                {"name": "A", "object_offset": 0x200, "mesh_header_offset": 0x300,
                 "material_offset": 0x500, "texture_wrapper_offset": None,
                 "texture_offset": 0x600},
                {"name": "B", "object_offset": 0x400, "mesh_header_offset": 0x410,
                 "material_offset": 0x510, "texture_wrapper_offset": 0x520,
                 "texture_offset": 0x610},
            ]}), encoding="utf-8")
            report = analyze(scene, materials, root / "out")
            self.assertEqual(report["matched_word_occurrence_count"], 9)
            self.assertEqual(report["cross_instance_reference_candidate_count"], 1)
            self.assertEqual(report["field_evidence"][11]["assessment"], "OBJECT_DESCRIPTOR_REFERENCE_CONFIRMED_IN_SAMPLE")
            self.assertEqual(report["field_evidence"][11]["self_object_descriptor_match_count"], 2)
            cross = [r for r in report["matched_occurrences"]
                     if r["instance_index"] == 1 and r["word_index"] == 2][0]
            self.assertIn("instance_record", cross["matched_reference_kinds"])
            self.assertFalse(cross["is_self_instance_offset"])
            self.assertTrue((root / "out" / "scene_instance_reference_crosscheck.json").is_file())

    def test_rejects_missing_instance_arrays(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            scene = root / "scene.json"
            mats = root / "mats.json"
            scene.write_text(json.dumps({"instances": []}), encoding="utf-8")
            mats.write_text(json.dumps({}), encoding="utf-8")
            with self.assertRaises(ValueError):
                analyze(scene, mats, root / "out")


if __name__ == "__main__":
    unittest.main()
