import sys
import tempfile
import unittest
from pathlib import Path
import struct
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from psp_iso_plan import build_plan, write_header, BLOCK, SECTOR

def record(lba, size, name, flags=0):
    rec = bytearray(34 + len(name))
    rec[0] = len(rec)
    struct.pack_into("<I", rec, 2, lba)
    struct.pack_into("<I", rec, 10, size)
    rec[25] = flags
    rec[32] = len(name)
    rec[33:33+len(name)] = name
    return rec

class IsoPlanTest(unittest.TestCase):
    def test_metadata_and_trace(self):
        with tempfile.TemporaryDirectory() as d:
            iso = Path(d) / "fixture.iso"
            data = bytearray(128 * SECTOR)
            pvd = 16 * SECTOR
            data[pvd:pvd+6] = b"\x01CD001"
            root = record(20, SECTOR, b"\x00", 2)
            data[pvd+156:pvd+156+len(root)] = root
            # Two little files share one block, one file in another.
            records = b"".join([record(40, 10, b"A;1"), record(41, 40, b"B;1"), record(80, 100, b"C;1"),
                                record(120, 0xffffffff, b"INVALID;1")])
            data[20*SECTOR:20*SECTOR+len(records)] = records
            iso.write_bytes(data)
            digest = "ab" * 32
            blocks, source = build_plan(iso, digest)
            self.assertEqual((blocks,source), ([2,5],"metadata"))
            trace = iso.with_name("iso-read-trace.txt")
            trace.write_text(f"PSP_ISO_TRACE_V6\niso_size={len(data)}\nboot_sha256={digest}\n3 22\n1 44\n900 999\n")
            blocks, source = build_plan(iso, digest)
            self.assertEqual((blocks,source), ([1,3],"trace"))
            self.assertEqual(build_plan(iso, "ff"*32), ([2,5],"metadata"))
            header = Path(d) / "generated_iso_plan.hpp"
            write_header(header, blocks, len(data))
            self.assertIn("kIsoPlanCount=2u", header.read_text())
            trace.write_text("broken trace")
            self.assertEqual(build_plan(iso, digest), ([2,5],"metadata"))

if __name__ == "__main__":
    unittest.main()
