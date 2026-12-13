"""Hoodlum range scan: keep candidate callsites even after failed IDA function boundary."""
import argparse,csv,re,zipfile
from pathlib import Path
from extract_hoodlum import read_symbols
RANGES=[('DrawStandardMenus known extent',0x5794a0,0x5798ee),('Unattributed continuation candidate',0x5798ee,0x57b440),('DrawBackground',0x57b750,0x57c290),('DrawFrontEnd',0x57c290,0x57c490),('FrontendIdle',0x53e770,0x53e900)]
def main():
 p=argparse.ArgumentParser();p.add_argument('dump',type=Path);p.add_argument('symbols',type=Path);p.add_argument('out',type=Path);a=p.parse_args();syms=read_symbols(a.symbols);rows=[]
 with zipfile.ZipFile(a.dump) as z:
  for n in z.namelist():
   if not n.endswith(('.part06','.part07')):continue
   for line in z.read(n).decode(errors='replace').splitlines():
    m=re.match(r'\.text:([0-9A-F]{8}) E8 ((?:[0-9A-F]{2} ){3}[0-9A-F]{2})\s+call\s+([^;]+)',line)
    if not m:continue
    va=int(m[1],16);r=next((r for r in RANGES if r[1]<=va<r[2]),None)
    if not r:continue
    t=va+5+int.from_bytes(bytes.fromhex(m[2]),'little',signed=True);rows.append({'range':r[0],'site':hex(va),'bytes':'E8 '+m[2],'target':hex(t),'symbol':syms.get(t,m[3].strip())})
 with a.out.open('w',newline='') as f:w=csv.DictWriter(f,fieldnames=list(rows[0]));w.writeheader();w.writerows(rows)
 from collections import Counter
 print(Counter(r['range'] for r in rows))
if __name__=='__main__':main()
