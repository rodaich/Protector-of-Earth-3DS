import json
import tempfile
import unittest
from pathlib import Path

from tools.build_ppmg_material_texture_map import build


class PPMGMaterialTextureMapTests(unittest.TestCase):
    def test_joins_exact_material_ids_and_keeps_unresolved_objects(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            ppmg = root / "ppmg_manifest.json"
            catalog = root / "catalog.json"
            out = root / "map.json"
            ppmg.write_text(json.dumps({
                "objects": [
                    {"name": "hero_000", "ppmg": "hero_000.ppmg",
                     "source_obj": "hero.obj", "material": "mat_00000200"},
                    {"name": "unknown_001", "ppmg": "unknown_001.ppmg",
                     "material": "mat_unmapped"},
                ]
            }), encoding="utf-8")
            catalog.write_text(json.dumps({
                "entries": [{
                    "material_offset": 512, "texture_index": 7,
                    "texture_offset": 4096, "width": 32, "height": 16,
                    "source_variants": [{"png": "tex.png", "pica_texture": "tex.pica_tex"}],
                }]
            }), encoding="utf-8")

            report = build(ppmg, catalog, out)
            self.assertEqual(report["object_count"], 2)
            self.assertEqual(report["objects_with_texture_candidates"], 1)
            self.assertEqual(report["unresolved_object_count"], 1)
            self.assertEqual(report["objects"][0]["material_offset"], 512)
            self.assertEqual(
                report["objects"][0]["texture_candidates"][0]["source_variants"][0]["pica_texture"],
                "tex.pica_tex",
            )
            self.assertTrue(out.is_file())


if __name__ == "__main__":
    unittest.main()
