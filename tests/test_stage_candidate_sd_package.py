import json
import tempfile
import unittest
from pathlib import Path

from tools.stage_candidate_sd_package import stage


class CandidateSDPackageTests(unittest.TestCase):

    def test_writes_only_explicit_visual_confirmations_to_assets_tsv(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            mesh_dir = root / "meshes_src"
            pica_dir = root / "pica_src"
            mesh_dir.mkdir()
            pica_dir.mkdir()
            (mesh_dir / "hero.ppmg").write_bytes(b"PPMG test")
            (pica_dir / "tex_01.pica_tex").write_bytes(b"P2TX test")
            (mesh_dir / "ppmg_manifest.json").write_text(json.dumps({
                "objects": [{
                    "name": "hero", "ppmg": "hero.ppmg",
                    "material": "mat_00000010", "status": "converted",
                }]
            }), encoding="utf-8")
            (pica_dir / "pica_textures_manifest.json").write_text(json.dumps({
                "textures": [{"output": "tex_01.pica_tex"}]
            }), encoding="utf-8")
            mapping = root / "map.json"
            mapping.write_text(json.dumps({
                "objects_with_texture_candidates": 1,
                "objects": [{
                    "ppmg": "hero.ppmg",
                    "visual_confirmation": {
                        "texture_file": "tex_01.pica_tex",
                        "status": "VISUAL_MATCH_CONFIRMED_BY_USER",
                    },
                }],
            }), encoding="utf-8")
            out = root / "sd"
            report = stage(mesh_dir, pica_dir, mapping, out)
            self.assertEqual(report["texture_assignments"], 1)
            self.assertEqual(report["user_visual_confirmations"], 1)
            row = (out / "assets.tsv").read_text(encoding="utf-8").splitlines()[1]
            self.assertIn("textures/tex_01.pica_tex", row)
            self.assertIn("VISUAL_MATCH_CONFIRMED_BY_USER", row)

    def test_stages_meshes_and_textures_without_guessing_assignments(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            mesh_dir = root / "meshes_src"
            pica_dir = root / "pica_src"
            mesh_dir.mkdir()
            pica_dir.mkdir()
            (mesh_dir / "hero.ppmg").write_bytes(b"PPMG test")
            (pica_dir / "tex_01.pica_tex").write_bytes(b"P2TX test")
            (mesh_dir / "ppmg_manifest.json").write_text(json.dumps({
                "objects": [
                    {"name": "hero", "ppmg": "hero.ppmg", "material": "mat_00000010",
                     "status": "converted"},
                    {"name": "bad", "ppmg": "bad.ppmg", "status": "skipped"},
                ]
            }), encoding="utf-8")
            (pica_dir / "pica_textures_manifest.json").write_text(json.dumps({
                "textures": [{"output": "tex_01.pica_tex"}]
            }), encoding="utf-8")
            mapping = root / "map.json"
            mapping.write_text(json.dumps({"objects_with_texture_candidates": 1,
                                            "objects_with_user_visual_confirmation": 1}),
                               encoding="utf-8")
            out = root / "sd" / "3ds" / "ben10" / "candidates"
            report = stage(mesh_dir, pica_dir, mapping, out)

            self.assertEqual(report["mesh_count"], 1)
            self.assertEqual(report["texture_count"], 1)
            self.assertEqual(report["texture_assignments"], 0)
            self.assertEqual(report["user_visual_confirmations"], 0)
            self.assertTrue((out / "meshes" / "hero.ppmg").is_file())
            self.assertTrue((out / "textures" / "tex_01.pica_tex").is_file())
            lines = (out / "assets.tsv").read_text(encoding="utf-8").splitlines()
            self.assertEqual(len(lines), 2)
            self.assertIn("meshes/hero.ppmg\t-\tmat_00000010", lines[1])
            self.assertIn("UNASSIGNED_VISUAL_CHECK_REQUIRED", lines[1])


if __name__ == "__main__":
    unittest.main()
