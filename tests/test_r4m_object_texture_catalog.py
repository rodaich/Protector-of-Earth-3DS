import json
import tempfile
import unittest
from pathlib import Path

from tools.build_r4m_object_texture_catalog import build


class R4MObjectTextureCatalogTests(unittest.TestCase):
    def test_builds_pointer_based_catalog_and_svg_preview(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            texture_dir = root / "textures"
            texture_dir.mkdir()
            (texture_dir / "tex_00.png").write_bytes(b"placeholder")
            materials = {
                "instances": [
                    {"name": "player_candidate", "material_offset": 128,
                     "texture_offset": 512, "texture_linked": True},
                    {"name": "player_candidate", "material_offset": 128,
                     "texture_offset": 512, "texture_linked": True},
                    {"name": "unknown", "material_offset": 256,
                     "texture_offset": None, "texture_linked": False,
                     "status": "unresolved"},
                ]
            }
            textures = {
                "textures": [{
                    "index": 0, "record_offset": 512, "width": 8, "height": 8,
                    "format": "GU_PSM_T8 / CLUT8",
                    "variants": [{"png": "tex_00.png", "layout": "linear"}],
                }]
            }
            pica = {"textures": [{
                "source_png": "tex_00.png", "output": "tex_00.pica_tex"
            }]}
            materials_path = root / "materials.json"
            textures_path = texture_dir / "textures_manifest.json"
            pica_path = root / "pica.json"
            materials_path.write_text(json.dumps(materials), encoding="utf-8")
            textures_path.write_text(json.dumps(textures), encoding="utf-8")
            pica_path.write_text(json.dumps(pica), encoding="utf-8")

            report = build(materials_path, textures_path, pica_path, root / "out")
            self.assertEqual(report["linked_material_texture_pairs"], 1)
            self.assertEqual(report["linked_scene_instances"], 2)
            self.assertEqual(len(report["unresolved_instances"]), 1)
            self.assertEqual(report["entries"][0]["object_names"], ["player_candidate"])
            self.assertEqual(report["entries"][0]["source_variants"][0]["pica_texture"],
                             "tex_00.pica_tex")
            svg = (root / "out" / "r4m_object_texture_catalog.svg").read_text()
            self.assertIn("player_candidate", svg)
            self.assertIn("tex_00.png", svg)


if __name__ == "__main__":
    unittest.main()
