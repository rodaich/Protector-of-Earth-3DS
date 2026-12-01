import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from tools.audit_ben10_hle_coverage import _read_hle_bindings, audit


class Ben10HleCoverageTests(unittest.TestCase):
    def test_collects_direct_and_helper_registrations_and_separates_profile_specific(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            hle = root / "core" / "src" / "hle"
            hle.mkdir(parents=True)
            (hle / "threadman.cpp").write_text(
                'runtime.register_hle("sceCtrl", 0x12345678u, handler);\n'
                'const auto reg = [&runtime](std::uint32_t nid, HleFunction fn) { '
                'runtime.register_hle("ThreadManForUser", nid, std::move(fn)); };\n'
                'reg(0xABCDEF01u, fn);\n'
                'for (const auto nid : {0x11111111u, 0x22222222u}) { reg(nid, fn); }\n',
                encoding="utf-8",
            )
            (hle / "utils.cpp").write_text(
                'for (const auto nid : {0x617F3FE6u, 0xD97F94D8u}) { runtime.register_hle("sceDmac", nid, handler); }\n',
                encoding="utf-8",
            )
            (hle / "display.cpp").write_text(
                'const struct { std::uint32_t nid; bool callbacks; } waits[] = {{0x984C27E7u, false}};\n'
                'for (const auto wait : waits) { runtime.register_hle("sceDisplay", wait.nid, handler); }\n',
                encoding="utf-8",
            )
            (hle / "modulemgr.cpp").write_text(
                'runtime.register_hle("ModuleMgrForUser", 0xD8B73127u, handler);\n',
                encoding="utf-8",
            )
            (hle / "hle_modules.cpp").write_text(
                'runtime.register_hle("sceImpose", 0x36AA6E91u, handler);\n',
                encoding="utf-8",
            )
            runtime_root = root / "ben10-runtime"
            runtime_root.mkdir()
            (runtime_root / "ben10_hle_services.cpp").write_text(
                'runtime.register_hle("SysMemUserForUser", 0xF919F628u, handler);\n',
                encoding="utf-8",
            )
            reusable, profile, native, _counts = _read_hle_bindings(root, runtime_root)
            self.assertIn(("sceCtrl", 0x12345678), reusable)
            self.assertIn(("ThreadManForUser", 0xABCDEF01), reusable)
            self.assertIn(("ThreadManForUser", 0x11111111), reusable)
            self.assertIn(("ThreadManForUser", 0x22222222), reusable)
            self.assertIn(("sceDmac", 0x617F3FE6), reusable)
            self.assertIn(("sceDmac", 0xD97F94D8), reusable)
            self.assertIn(("sceDisplay", 0x984C27E7), reusable)
            self.assertIn(("sceImpose", 0x36AA6E91), profile)
            self.assertNotIn(("sceImpose", 0x36AA6E91), reusable)
            self.assertIn(("ModuleMgrForUser", 0xD8B73127), profile)
            self.assertIn(("SysMemUserForUser", 0xF919F628), native)

    def test_audit_distinguishes_same_library_match_from_cross_library_match(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            hle = root / "core" / "src" / "hle"
            hle.mkdir(parents=True)
            (hle / "ctrl.cpp").write_text(
                'runtime.register_hle("sceCtrl", 0x12345678u, handler);\n',
                encoding="utf-8",
            )
            (hle / "hle_modules.cpp").write_text(
                'runtime.register_hle("sceImpose", 0x36AA6E91u, handler);\n',
                encoding="utf-8",
            )
            runtime_root = root / "ben10-runtime"
            runtime_root.mkdir()
            (runtime_root / "ben10_hle_services.cpp").write_text(
                'runtime.register_hle("SysMemUserForUser", 0xF919F628u, handler);\n',
                encoding="utf-8",
            )
            boot = root / "BOOT.BIN"
            boot.write_bytes(b"synthetic")
            catalog = root / "ppsspp_niddb.xml"
            catalog.write_text(
                "<FUNCTIONS>"
                "<FUNCTION><NID>0x12345678</NID><NAME>sceCtrlCandidateA</NAME></FUNCTION>"
                "<FUNCTION><NID>0x12345678</NID><NAME>sceOtherCandidateB</NAME></FUNCTION>"
                "<FUNCTION><NID>0x36AA6E91</NID><NAME>sceImposeSetLanguageMode</NAME></FUNCTION>"
                "</FUNCTIONS>",
                encoding="utf-8",
            )
            fake_report = {
                "container": "ELF",
                "sha256": "a" * 64,
                "size_bytes": 9,
                "elf": {
                    "machine_id": 8,
                    "type": "0xffa0",
                    "psp_imports": [
                        {"library_name": "sceCtrl", "nids": [{"nid": "0x12345678"}]},
                        {"library_name": "sceDisplay", "nids": [{"nid": "0x12345678"}]},
                        {"library_name": "sceImpose", "nids": [{"nid": "0x36AA6E91"}]},
                        {"library_name": "scePower", "nids": [{"nid": "0xDEADBEEF"}]},
                        {"library_name": "SysMemUserForUser", "nids": [{"nid": "0xF919F628"}]},
                    ],
                },
            }
            with patch("tools.audit_ben10_hle_coverage.inspect_file", return_value=fake_report):
                result = audit(boot, root, catalog, runtime_root)
            statuses = [item["status"] for item in result["imports"]]
            self.assertEqual(statuses[0], "UPSTREAM_HLE_MATCH_REQUIRES_BEN10_VALIDATION")
            self.assertEqual(statuses[1], "NID_EXISTS_IN_DIFFERENT_LIBRARY_ONLY")
            self.assertEqual(statuses[2], "P3P3DS_PROFILE_SPECIFIC_MATCH_DO_NOT_REUSE_BLINDLY")
            self.assertEqual(statuses[3], "NO_UPSTREAM_HLE_MATCH")
            self.assertEqual(statuses[4], "BEN10_NATIVE_HLE_IMPLEMENTATION")
            self.assertEqual(result["imports"][0]["name_resolution"], "ambiguous")
            self.assertEqual(result["imports"][0]["name_candidates"], ["sceCtrlCandidateA", "sceOtherCandidateB"])
            self.assertEqual(result["imports"][2]["name_resolution"], "single_candidate")
            self.assertEqual(result["nid_catalog"]["unique_nid_count"], 2)
            self.assertEqual(result["gap_backlog"]["unmatched_import_count"], 1)
            self.assertEqual(result["gap_backlog"]["profile_specific_review_count"], 1)
            self.assertEqual(
                result["gap_backlog"]["by_library"]["scePower"]["items"][0]["next_action"],
                "implement_or_source_title_compatible_handler",
            )
            self.assertEqual(
                result["gap_backlog"]["by_library"]["sceImpose"]["items"][0]["next_action"],
                "review_upstream_title_specific_code_before_reuse",
            )


if __name__ == "__main__":
    unittest.main()
