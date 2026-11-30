import struct
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from tools.rebuild_repository_samples import validate_ppmg, run_repository_samples


def make_ppmg(path: Path, indices=(0, 1, 2), trailing=b"") -> None:
    header = b"PPMG" + struct.pack("<HHII", 1, 0, 3, 1)
    vertex = struct.pack("<8f", 0, 0, 0, 0, 0, 1, 0, 0)
    path.write_bytes(header + vertex * 3 + struct.pack("<3H", *indices) + trailing)


class RepositorySampleTests(unittest.TestCase):
    def test_validates_generated_ppmg_candidate(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "candidate.ppmg"
            make_ppmg(path)
            result = validate_ppmg(path)
            self.assertEqual(result["status"], "PPMG_V1_STRUCTURE_VALID")
            self.assertEqual(result["vertices"], 3)
            self.assertEqual(result["triangles"], 1)

    def test_rejects_bad_triangle_index(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "bad-index.ppmg"
            make_ppmg(path, (0, 1, 3))
            with self.assertRaisesRegex(ValueError, "índice inválido"):
                validate_ppmg(path)

    def test_rejects_trailing_data(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "trailing.ppmg"
            make_ppmg(path, trailing=b"x")
            with self.assertRaisesRegex(ValueError, "tamanho incorreto"):
                validate_ppmg(path)

    def test_reports_missing_repository_samples(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp) / "empty"
            root.mkdir()
            with self.assertRaisesRegex(FileNotFoundError, "Nenhum arquivo R4M/R4S"):
                run_repository_samples(root, Path(tmp) / "out")


if __name__ == "__main__":
    unittest.main()
