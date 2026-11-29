import json
import pathlib
import tempfile
import unittest

from tools.analyze_r4_assets import scan


class R4MetadataFallbackTests(unittest.TestCase):
    def test_reports_manifest_candidates_without_claiming_raw_fingerprints(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            (root / "asset_summary.json").write_text(json.dumps({
                "extension_counts": {".r4s": 2, ".r4m": 1},
                "asset_candidates": [],
            }), encoding="utf-8")
            (root / "game_manifest.json").write_text(json.dumps({
                "files": [
                    {"relative_path": "USRDIR/a.r4s", "extension": ".r4s", "size_bytes": 100, "sha256": "a"},
                    {"relative_path": "USRDIR/b.r4s", "extension": ".r4s", "size_bytes": 250, "sha256": "b"},
                    {"relative_path": "USRDIR/c.r4m", "extension": ".r4m", "size_bytes": 50, "sha256": "c"},
                ]
            }), encoding="utf-8")

            report = scan(root)
            metadata = report["metadata_inventory"]
            self.assertEqual(report["file_count"], 0)
            self.assertTrue(metadata["metadata_only"])
            self.assertEqual(metadata["raw_files_present"], 0)
            self.assertEqual(metadata["metadata_file_counts"], {".r4s": 2, ".r4m": 1})
            self.assertEqual(metadata["metadata_total_bytes"], {".r4s": 350, ".r4m": 50})
            self.assertEqual(metadata["largest_files_by_extension"][".r4s"][0]["relative_path"], "USRDIR/b.r4s")


if __name__ == "__main__":
    unittest.main()
