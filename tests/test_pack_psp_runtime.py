import hashlib
import json
import tempfile
import unittest
from pathlib import Path

from tools.pack_psp_runtime import build_package


class PackPspRuntimeTests(unittest.TestCase):
    def test_packs_verified_segments_and_rejects_bad_gp_or_hash(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            payload = b"\x2a\x00\x02\x24" + bytes(12)
            (root / "segment.bin").write_bytes(payload)
            report = {
                "schema": "ben10-psp-relocated-load-image-v1",
                "relocation_total": 1, "relocation_applied": 1,
                "relocation_unsupported": 0, "relocation_invalid": 0,
                "entry_point_relocated": "0x08804000",
                "module_info": {"gp_status": "mapped-to-PT_LOAD", "gp_relocated": "0x08805000"},
                "segments": [{
                    "program_header_index": 0, "load_address": "0x08804000",
                    "file_size": 4, "memory_size": 16, "flags": "0x5"
                }],
                "output_segments": [{
                    "program_header_index": 0, "file": "segment.bin",
                    "size_bytes": 16, "sha256": hashlib.sha256(payload).hexdigest()
                }]
            }
            report_path = root / "report.json"
            report_path.write_text(json.dumps(report), encoding="utf-8")
            out = root / "module.b10p"
            result = build_package(report_path, out)
            self.assertFalse(result["execution_ready"])
            packed = out.read_bytes()
            self.assertEqual(packed[:4], b"B10P")
            self.assertEqual(len(packed), 20 + 20 + 4)

            report["module_info"]["gp_status"] = "not-mapped-to-PT_LOAD"
            report_path.write_text(json.dumps(report), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "GP is not mapped"):
                build_package(report_path, out)

            report["module_info"]["gp_status"] = "mapped-to-PT_LOAD"
            report["output_segments"][0]["sha256"] = "0" * 64
            report_path.write_text(json.dumps(report), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "SHA-256 mismatch"):
                build_package(report_path, out)


if __name__ == "__main__":
    unittest.main()
