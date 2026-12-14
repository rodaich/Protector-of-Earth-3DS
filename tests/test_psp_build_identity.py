import unittest, struct, sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from psp_build_identity import sfo_title,safe_title,output_name

class BuildIdentity(unittest.TestCase):
    def test_sfo(self):
        title=b'Test Game: Example\0'
        data=struct.pack('<4sIIII',b'\0PSF',0x101,36,42,1)+struct.pack('<HHIII',0,0x0204,len(title),len(title),0)+b'TITLE\0'+title
        self.assertEqual(sfo_title(data),'Test Game: Example')
        self.assertIsNone(sfo_title(data[:-1]))
        self.assertIsNone(sfo_title(b'bad'))
    def test_output(self):
        name=output_name('Test: Game/PSP','V42','fast','12345678abcd','20261214-1234')
        self.assertTrue(name.endswith('V42-fast-12345678-20261214-1234.3dsx'))
        self.assertNotIn(':',name)
        self.assertNotIn('/',name)
        self.assertEqual(safe_title('...'),'PSP-game')
        self.assertEqual(len(safe_title('X'*200)),70)
