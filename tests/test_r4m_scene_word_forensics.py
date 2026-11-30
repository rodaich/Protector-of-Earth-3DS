import json
import tempfile
import unittest
from pathlib import Path

from tools.analyze_r4m_scene_word_forensics import analyze


class R4MSceneWordForensicsTests(unittest.TestCase):
    def test_profiles_all_words_without_assigning_semantics(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            scene = root / "scene_instances.json"
            scene.write_text(json.dumps({
                "file_info_bytes": 4096,
                "instance_record_bytes": 0x30,
                "instances": [
                    {"name": "A", "instance_record_words": [
                        "0x00000000", "0x3F800000", "0xFFFFFFFF",
                        "0x00000100", "0x00000004", "0x00000008",
                        "0x0000000C", "0x00000010", "0x00000014",
                        "0x00000018", "0x0000001C", "0x00000020"]},
                    {"name": "B", "instance_record_words": [
                        "0x00000000", "0x40000000", "0x00000001",
                        "0x00000104", "0x00000004", "0x00000008",
                        "0x0000000C", "0x00000010", "0x00000014",
                        "0x00000018", "0x0000001C", "0x00000024"]},
                ],
            }), encoding="utf-8")
            report = analyze(scene, root / "out")
            self.assertEqual(report["profiled_instance_count"], 2)
            self.assertEqual(len(report["word_profiles"]), 12)
            self.assertEqual(report["word_profiles"][0]["uint32_zero_count"], 2)
            self.assertEqual(report["word_profiles"][1]["float_finite_count"], 2)
            self.assertIn("not a decoded semantic field",
                          report["word_profiles"][1]["float_interpretation_note"])
            self.assertTrue((root / "out" / "scene_instance_word_forensics.json").is_file())

    def test_rejects_malformed_records(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            scene = root / "scene.json"
            scene.write_text(json.dumps({"instances": [{"instance_record_words": ["bad"]}]}),
                             encoding="utf-8")
            report = analyze(scene, root / "out")
            self.assertEqual(report["profiled_instance_count"], 0)
            self.assertEqual(report["rejected_instance_count"], 1)


if __name__ == "__main__":
    unittest.main()
