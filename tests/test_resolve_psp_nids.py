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


if __name__ == "__main__":
    unittest.main()
