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

    def test_imports_only_explicit_console_confirmations_and_last_row_wins(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            ppmg = root / "ppmg_manifest.json"
            catalog = root / "catalog.json"
            assignments = root / "visual_texture_assignments.tsv"
            out = root / "map.json"
            ppmg.write_text(json.dumps({
                "objects": [
                    {"name": "hero", "ppmg": "hero.ppmg", "material": "mat_00000200"},
                    {"name": "tree", "ppmg": "tree.ppmg", "material": "mat_00000300"},
                ]
            }), encoding="utf-8")
            catalog.write_text(json.dumps({"entries": []}), encoding="utf-8")
            assignments.write_text(
                "mesh_file\ttexture_file\tstatus\n"
                "hero.ppmg\ttex_old.pica_tex\tVISUAL_MATCH_CONFIRMED_BY_USER\n"
                "hero.ppmg\ttex_final.pica_tex\tVISUAL_MATCH_CONFIRMED_BY_USER\n",
                encoding="utf-8",
            )

            report = build(ppmg, catalog, out, assignments)
            self.assertEqual(report["objects_with_user_visual_confirmation"], 1)
            self.assertEqual(report["objects"][0]["visual_confirmation"]["texture_file"],
                             "tex_final.pica_tex")
            self.assertNotIn("visual_confirmation", report["objects"][1])
            self.assertEqual(report["visual_assignments"][0]["mesh_file"], "hero.ppmg")

    def test_rejects_paths_and_unknown_meshes_in_assignment_file(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            ppmg = root / "ppmg.json"
            catalog = root / "catalog.json"
            assignments = root / "assignments.tsv"
            ppmg.write_text(json.dumps({"objects": [
                {"name": "hero", "ppmg": "hero.ppmg", "material": "mat_00000200"}
            ]}), encoding="utf-8")
            catalog.write_text(json.dumps({"entries": []}), encoding="utf-8")
            assignments.write_text(
                "mesh_file\ttexture_file\tstatus\n"
                "../hero.ppmg\ttex.pica_tex\tVISUAL_MATCH_CONFIRMED_BY_USER\n",
                encoding="utf-8",
            )
            with self.assertRaises(ValueError):
                build(ppmg, catalog, root / "out.json", assignments)


if __name__ == "__main__":
    unittest.main()
