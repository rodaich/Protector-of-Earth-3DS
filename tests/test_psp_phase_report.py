import tempfile,unittest,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
from psp_phase_report import measure
class PhaseTest(unittest.TestCase):
    def test_separation(self):
        with tempfile.TemporaryDirectory() as tmp:
            r=Path(tmp)/"report"; m=Path(tmp)/"marks"
            r.write_text("".join(f"detail=vblanks={n} interval_ms=1000 gpu_frames={n//2} scanout_frames=0\n" for n in range(10,61,10)))
            m.write_text("1\t10\tmenu\n2\t20\tmenu\n3\t30\tsave\n4\t40\tsave\n5\t50\tunknown\n6\t60\tbattle-candidate\n")
            result=measure(r,m)
            self.assertEqual(result["menu"]["guest_vblanks_per_second"],10)
            self.assertEqual(result["save"]["presentations_per_second"],5)
            self.assertEqual(result["battle-candidate"]["status"],"not-observed")
if __name__=="__main__": unittest.main()
