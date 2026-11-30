import json
import tempfile
import unittest
from pathlib import Path

from tools.analyze_r4s_audio_manifest import analyze_manifest, classify_format


class R4SAudioForensicsTests(unittest.TestCase):
    def test_known_and_unknown_wave_tags_are_not_conflated(self):
        self.assertEqual(classify_format({"format_tag": 0x0270}), "ATRAC3_WAVE_FORMAT_TAG")
        self.assertEqual(classify_format({"format_tag": 0x0600}), "UNKNOWN_TAG_0x0600_NOT_STANDARD_ATRAC3")
        self.assertEqual(classify_format({"format_tag": 0xFFFE, "extra_data_hex":
                                          "bfaa23e958cb7144a119fffa01e4ce62"}), "ATRAC3PLUS_EXTENSIBLE_GUID")

    def test_groups_metadata_and_does_not_claim_codec_for_0600(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            manifest = root / "audio_manifest.json"
            manifest.write_text(json.dumps({"records": [
                {"name": "hit.wav", "stream_size": 100, "format": {
                    "format_tag": 0x0600, "channels": 1, "sample_rate": 22050,
                    "block_align": 20, "bits_per_sample": 4, "extra_data_hex": ""}},
                {"name": "select.wav", "stream_size": 99, "format": {
                    "format_tag": 0x0600, "channels": 1, "sample_rate": 22050,
                    "block_align": 20, "bits_per_sample": 4, "extra_data_hex": ""}},
            ]}), encoding="utf-8")
            report = analyze_manifest(manifest, root / "out")
            group = report["groups_by_wave_format_tag"]["1536"]
            self.assertEqual(group["record_count"], 2)
            self.assertEqual(group["payloads_divisible_by_block_align"], 1)
            self.assertEqual(report["assessment"]["status"], "CODEC_NOT_IDENTIFIED")
            self.assertTrue((root / "out" / "audio_codec_forensics.json").is_file())


if __name__ == "__main__":
    unittest.main()
