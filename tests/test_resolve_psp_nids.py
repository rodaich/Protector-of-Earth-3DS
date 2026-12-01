import tempfile
import unittest
from pathlib import Path

from tools.resolve_psp_nids import enrich_report, parse_catalog


class NIDResolverTests(unittest.TestCase):
    def test_resolves_names_and_preserves_collisions(self):
        xml = """<FUNCTIONS>
        <FUNCTION><NID>0x00000001</NID><NAME>sceTestA</NAME></FUNCTION>
        <FUNCTION><NID>0x00000002</NID><NAME>sceTestB</NAME></FUNCTION>
        <FUNCTION><NID>0x00000002</NID><NAME>sceTestAlias</NAME></FUNCTION>
        </FUNCTIONS>"""
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "catalog.xml"
            path.write_text(xml, encoding="utf-8")
            catalog = parse_catalog(path)
        report = {"files": [{"elf": {"psp_imports": [
            {"library_name": "sceTest", "nids": [
                {"kind": "function", "nid": "0x1"},
                {"kind": "function", "nid": "0x2"},
                {"kind": "function", "nid": "0x3"},
            ]}], "psp_exports": []}}]}
        result = enrich_report(report, catalog, "fixture")
        nids = result["files"][0]["elf"]["psp_imports"][0]["nids"]
        self.assertEqual(nids[0]["name_candidates"], ["sceTestA"])
        self.assertEqual(nids[0]["resolution"], "matched")
        self.assertEqual(nids[1]["resolution"], "ambiguous")
        self.assertEqual(nids[2]["resolution"], "unresolved")
        self.assertEqual(result["nid_resolution_summary"],
                         {"ambiguous": 1, "matched": 1, "unresolved": 1})

    def test_catalog_counts_unique_ids_and_collisions(self):
        xml = """<FUNCTIONS>
        <FUNCTION><NID>0x10</NID><NAME>one</NAME></FUNCTION>
        <FUNCTION><NID>0x10</NID><NAME>one</NAME></FUNCTION>
        <FUNCTION><NID>0x10</NID><NAME>alias</NAME></FUNCTION>
        </FUNCTIONS>"""
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "catalog.xml"
            path.write_text(xml, encoding="utf-8")
            catalog = parse_catalog(path)
        self.assertEqual(catalog, {16: ["one", "alias"]})

    def test_enriches_syscall_identity_but_never_registers_handlers(self):
        catalog = {1: ["sceKnown"], 2: ["sceAmbiguous", "sceAlias"]}
        report = {"files": [{"elf": {
            "psp_imports": [{"library_name": "sceTest", "nids": [
                {"kind": "function", "nid": "0x1"},
                {"kind": "function", "nid": "0x2"},
            ]}],
            "psp_exports": [],
            "psp_syscall_bindings": {"bindings": [
                {"library_name": "sceTest", "library_name_resolved": True,
                 "nid": "0x1", "syscall_code": "0x12345"},
                {"library_name": "sceTest", "library_name_resolved": True,
                 "nid": "0x2", "syscall_code": "0x12346"},
                {"library_name": "sceTest", "library_name_resolved": True,
                 "nid": "0x1", "syscall_code": "0x12345"},
                {"library_name": None, "library_name_resolved": False,
                 "nid": "0x1", "syscall_code": "0x12347"},
            ], "duplicate_syscall_code_count": 1}
        }}]}
        result = enrich_report(report, catalog, "fixture")
        bindings = result["files"][0]["elf"]["psp_syscall_bindings"]["bindings"]
        self.assertEqual(bindings[0]["identity_status"], "blocked_duplicate_syscall_code")
        self.assertEqual(bindings[1]["identity_status"], "blocked_ambiguous_nid_name")
        self.assertEqual(bindings[2]["identity_status"], "blocked_duplicate_syscall_code")
        self.assertEqual(bindings[3]["identity_status"], "blocked_unresolved_library")
        self.assertTrue(all(not item["dispatch_handler_registered"] for item in bindings))
        self.assertFalse(result["automatic_hle_resolution_enabled"])

    def test_syscall_identity_can_resolve_without_claiming_handler(self):
        report = {"files": [{"elf": {
            "psp_imports": [{"library_name": "sceTest", "nids": [
                {"kind": "function", "nid": "0x1", "name_candidates": ["sceKnown"],
                 "resolution": "matched"}
            ]}],
            "psp_exports": [],
            "psp_syscall_bindings": {"bindings": [
                {"library_name": "sceTest", "library_name_resolved": True,
                 "nid": "0x1", "syscall_code": "0x12345"}
            ]}
        }}]}
        result = enrich_report(report, {1: ["sceKnown"]}, "fixture")
        binding = result["files"][0]["elf"]["psp_syscall_bindings"]["bindings"][0]
        self.assertEqual(binding["identity_status"], "identity_resolved_handler_unregistered")
        self.assertFalse(binding["dispatch_handler_registered"])


if __name__ == "__main__":
    unittest.main()
