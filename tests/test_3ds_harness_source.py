from pathlib import Path
import re
import unittest


ROOT = Path(__file__).resolve().parents[1]
HARNESS_SOURCE = ROOT / "3ds-test" / "source" / "main.c"


class ThreeDSHarnessSourceTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = HARNESS_SOURCE.read_text(encoding="utf-8")

    def test_diagnostic_cube_vertices_initialize_position_and_uv(self):
        match = re.search(
            r"static const Vertex cube_vertices\[\]\s*=\s*\{(.*?)\n\};",
            self.source,
            re.DOTALL,
        )
        self.assertIsNotNone(match, "cube_vertices initializer not found")
        vertices = re.findall(r"\{([^{}]+)\}", match.group(1))
        self.assertEqual(len(vertices), 36)
        for index, vertex in enumerate(vertices):
            fields = [field.strip() for field in vertex.split(",")]
            self.assertEqual(
                len(fields),
                5,
                f"cube vertex {index} must initialize x, y, z, u and v",
            )

    def test_candidate_path_checks_use_a_single_backslash_character(self):
        valid = "strchr(entry->d_name, '\\\\')"
        invalid = "strchr(entry->d_name, '\\\\\\\\')"
        self.assertEqual(self.source.count(valid), 2)
        self.assertNotIn(invalid, self.source)


if __name__ == "__main__":
    unittest.main()
