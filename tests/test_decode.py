import sys, struct, tempfile, unittest, json
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from catalog import *
from decode_table import decode,export
class Test(unittest.TestCase):
    def fixture(self):
        raw=bytearray(len(PAGES)*PAGE_SIZE)
        struct.pack_into('<8sbb',raw,34*PAGE_SIZE,b'FEM_TIT',-1,2)
        struct.pack_into('<B8sbbxhhH',raw,34*PAGE_SIZE+10+11*ITEM_SIZE,5,b'FEM_STA',11,1,640,480,3)
        return raw
    def test_counts(self):
        self.assertEqual((len(PAGES),len(ACTIONS),len(SPRITES),len(FUNCS)),(44,66,25,61))
        self.assertEqual(len({x[0] for x in FUNCS}),61)
    def test_decode(self):
        pages=decode(self.fixture());p=pages[34];e=p['entries'][11]
        self.assertEqual((p['parent_page'],p['start_entry'],p['title_gxt_key']),(-1,2,'FEM_TIT'))
        self.assertEqual((e['action_id'],e['gxt_key'],e['target_page'],e['x'],e['y'],e['align']),(5,'FEM_STA',1,640,480,3))
    def test_reject(self):
        with self.assertRaises(ValueError):decode(b'bad')
    def test_export(self):
        with tempfile.TemporaryDirectory() as d:
            export(self.fixture(),d);self.assertEqual(len(list(Path(d).glob('*/native.json'))),44)
            self.assertEqual(len(json.loads((Path(d)/'index.json').read_text())['pages']),44)
if __name__=='__main__':unittest.main()
