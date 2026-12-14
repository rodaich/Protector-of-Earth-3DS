import sys,tempfile,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from psp_incremental import generate_cached, record_resources, resources_valid, write_changed
class Cache(unittest.TestCase):
    def test_aot(self):
        with tempfile.TemporaryDirectory() as tmp:
            g=Path(tmp)/'generated'
            calls=[]
            def emit(p):
                calls.append(1)
                for n in ('generated_registry.cpp','generated_units.hpp','generated_unit_0.cpp'):
                    (p/n).write_text(n)
            self.assertFalse(generate_cached(g,{'a':1},emit))
            m=(g/'generated_unit_0.cpp').stat().st_mtime_ns
            self.assertTrue(generate_cached(g,{'a':1},emit))
            self.assertFalse(generate_cached(g,{'a':2},emit))
            self.assertEqual(m,(g/'generated_unit_0.cpp').stat().st_mtime_ns)
            (g/'generated_unit_0.cpp').write_text('broken')
            self.assertFalse(generate_cached(g,{'a':2},emit))
            self.assertEqual(len(calls),3)
    def test_resource_corruption(self):
        with tempfile.TemporaryDirectory() as tmp:
            w=Path(tmp);p=w/'resources.pak';p.write_bytes(b'abc')
            record_resources(w,p,{'iso':'one'},False)
            self.assertTrue(resources_valid(w,p,{'iso':'one'},False))
            p.write_bytes(b'xyz')
            self.assertFalse(resources_valid(w,p,{'iso':'one'},False))
    def test_write(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp)/'x';write_changed(p,'a')
            stamp=p.stat().st_mtime_ns;write_changed(p,'a')
            self.assertEqual(stamp,p.stat().st_mtime_ns)
