import unittest,sys,json,hashlib,tempfile
from html.parser import HTMLParser
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
from decode_table import decode
from export_static import export_site
class Tags(HTMLParser):
    def __init__(self): super().__init__();self.entries=[];self.links=[]
    def handle_starttag(self,tag,attrs):
        a=dict(attrs)
        if 'data-slot' in a:self.entries.append(a)
        if 'href' in a:self.links.append(a['href'])
class Test(unittest.TestCase):
    def test_actual_table(self):
        raw=(ROOT/'extracted/menu_table.bin').read_bytes();pages=decode(raw)
        self.assertEqual(hashlib.sha256(raw).hexdigest(),'2fdfcddd505ac2a9b92de3d9735faf6b1d7479933123b938fc868e2a646ef680')
        self.assertEqual(len(pages),44);self.assertEqual(sum(e['action_id']!=0 for p in pages for e in p['entries']),169)
        self.assertEqual([(e['action_id'],e['target_page']) for e in pages[34]['entries'][:3]],[(5,1),(5,33),(5,35)])
        self.assertEqual(pages[41]['entries'][0]['action_id'],54)
    def test_static_round_trip(self):
        raw=(ROOT/'extracted/menu_table.bin').read_bytes()
        with tempfile.TemporaryDirectory() as d:
            export_site(raw,d);out=Path(d);paths=list(out.glob('*/index.html'));self.assertEqual(len(paths),44)
            total=0
            for p in paths:
                tags=Tags();tags.feed(p.read_text());native=json.loads((p.parent/'native.json').read_text());entries=[e for e in native['entries'] if e['action_id']]
                self.assertEqual(len(tags.entries),len(entries));total+=len(entries)
                for a,e in zip(tags.entries,entries):
                    for key in ('slot','action_id','gxt_key','target_page','entry_type','x','y','align'): self.assertEqual(a['data-'+key.replace('_','-')],str(e[key]))
                for link in tags.links:self.assertTrue((p.parent/link).is_file(),link)
            self.assertEqual(total,169)
if __name__=='__main__':unittest.main()
