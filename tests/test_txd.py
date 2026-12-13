import sys,unittest,tempfile,struct,hashlib
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
from txd import Texture,encode,decode,chunk,NATIVE
from assets import copy_original
from stock_txd import images
class TxdTests(unittest.TestCase):
 def test_roundtrip(self):
  ts=[Texture('one',3,2,bytes(range(24))),Texture('two',1,1,b'\x01\x02\x03\x04')];b=encode(ts);self.assertEqual(decode(b),ts);self.assertEqual(encode(decode(b)),b)
  self.assertEqual(dict(images(b))['one'].tobytes('raw','BGRA'),ts[0].bgra)
 def test_corrupt(self):
  b=encode([Texture('surface',1,1,b'1234')]);
  for bad in (b[:-1],b+b'0',b[:4]+b'\xff'*4+b[8:]):
   with self.assertRaises(ValueError):decode(bad)
 def test_duplicate(self):
  with self.assertRaises(ValueError):encode([Texture('a',1,1,b'1234'),Texture('A',1,1,b'1234')])
 def test_dxt1(self):
  # 4x4 all-red block, hand-built rather than encoded by our writer.
  pixel=struct.pack('<HHI',0xf800,0,0);header=NATIVE.pack(9,0x1102,b'test',b'',0x200,int.from_bytes(b'DXT1','little'),4,4,16,1,4,8)
  txd=chunk(0x16,chunk(1,struct.pack('<HH',1,2))+chunk(0x15,chunk(1,header+struct.pack('<I',8)+pixel)+chunk(3,b''))+chunk(3,b''))
  self.assertEqual(list(images(txd))[0][1].getpixel((0,0)),(255,0,0,255))
 def test_source_untouched(self):
  with tempfile.TemporaryDirectory() as t:
   p=Path(t);(p/'game/models').mkdir(parents=True);source=p/'game/models/FRONTEN1.TXD';blob=b'original';source.write_bytes(blob);records=copy_original(p/'game',p/'copied');self.assertEqual(source.read_bytes(),blob);self.assertEqual((p/'copied/FRONTEN1.TXD').read_bytes(),blob);self.assertEqual(records[0]['sha256'],hashlib.sha256(blob).hexdigest())
   with self.assertRaises(ValueError):copy_original(p/'game',p/'game/output')
if __name__=='__main__':unittest.main()
