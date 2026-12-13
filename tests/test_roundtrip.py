import unittest,sys,tempfile,copy,json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
from decode_table import decode
from roundtrip import encode,load_folder,verify_html,sha,BASELINE
from theme import compile_theme,default_theme
class RoundTrip(unittest.TestCase):
 def setUp(self):self.raw=(ROOT/'extracted/menu_table.bin').read_bytes();self.pages=decode(self.raw)
 def test_bytes(self):self.assertEqual(encode(self.pages),self.raw);self.assertEqual(sha(self.raw),BASELINE)
 def test_folder(self):self.assertEqual(load_folder(ROOT/'site',self.raw,True),(self.raw,169))
 def test_mutation(self):
  p=copy.deepcopy(self.pages);p[34]['entries'][0]['action_id']=6
  with self.assertRaises(ValueError):encode(p)
 def test_html_tamper(self):
  s=(ROOT/'site/34-main-menu/index.html').read_text().replace('data-action-id="5"','data-action-id="6"',1)
  with self.assertRaises(ValueError):verify_html(s,self.pages[34])
 def test_theme(self):
  t=default_theme(self.pages);t['pages']['34']['entries']['0'].update(label='Begin Journey',x=66,y=33,font='serif');
  with tempfile.TemporaryDirectory() as d:
   out=Path(d)/'theme';self.assertEqual(compile_theme(t,out,self.raw),169);self.assertEqual(load_folder(out,self.raw,True),(self.raw,169));self.assertEqual(json.loads((out/'theme.json').read_text()),t)
   self.assertIn('Begin Journey',(out/'34-main-menu/index.html').read_text())
if __name__=='__main__':unittest.main()
