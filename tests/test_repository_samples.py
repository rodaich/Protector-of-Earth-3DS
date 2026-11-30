import struct
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from tools.rebuild_repository_samples import (\n    validate_ppmg, run_repository_samples, stage_r4s_audio_workspace\n)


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

    def test_stages_r4s_audio_workspace_for_decoder(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            source = root / "decoded" / "archive.r4s"
            source.mkdir(parents=True)
            (source / "file_info.bin").write_bytes(b"RIFF")
            (source / "audio_stream.bin").write_bytes(b"audio")
            workspace = stage_r4s_audio_workspace(source, root / "decoded")
            self.assertEqual((workspace / "file_info.bin").read_bytes(), b"RIFF")
            self.assertEqual((workspace / "audio_stream.bin").read_bytes(), b"audio")

    def test_rejects_incomplete_r4s_audio_workspace(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            source = root / "blocks"
            source.mkdir()
            (source / "file_info.bin").write_bytes(b"RIFF")
            with self.assertRaisesRegex(FileNotFoundError, "audio_stream.bin"):
                stage_r4s_audio_workspace(source, root / "out")

    def test_reports_missing_repository_samples(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp) / "empty"
            root.mkdir()
            with self.assertRaisesRegex(FileNotFoundError, "Nenhum arquivo R4M/R4S"):
                run_repository_samples(root, Path(tmp) / "out")


if __name__ == "__main__":
    unittest.main()
