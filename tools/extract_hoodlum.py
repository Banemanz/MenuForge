"""Recover actual native records and direct callsites from supplied IDA text export."""
import argparse, csv, hashlib, json, re, struct, zipfile
from pathlib import Path
from decode_table import decode,export

def extract_table(text):
    lines=[l for l in text.splitlines() if l.startswith('.data:008CE008')]
    chunks=[]; fields=[]
    for l in lines:
        m=re.match(r'\.data:008CE008 ((?:[0-9A-F]{2} ){0,5}[0-9A-F]{2})(?:[+ ])',l)
        if m: chunks.append(bytes.fromhex(m[1]))
        m=re.search(r'\b(db|dw)\s+([^;]+)\s*;',l)
        if m:
            for v in m[2].strip().split(','):
                v=v.strip()
                if v.startswith("'") and v.endswith("'") and m[1]=='db': fields.append(v[1:-1].encode('ascii'))
                else: fields.append(int(v[:-1],16).to_bytes(1 if m[1]=='db' else 2,'little') if v.endswith('h') else int(v).to_bytes(1 if m[1]=='db' else 2,'little'))
    raw=b''.join(chunks); other=b''.join(fields)
    if len(raw)!=9944 or raw!=other: raise ValueError('Hex bytes and IDA db/dw directives disagree')
    return raw

def read_symbols(path):
    syms={}
    for line in path.read_text(encoding='utf-8',errors='replace').splitlines():
        m=re.match(r'\s*0001:([0-9A-Fa-f]{8})\s+(.+)',line)
        if m: syms[int(m[1],16)+0x401000]=m[2]
    return syms

def calls_in(text, roots, syms):
    current=None; edges=[]; seen=set()
    for l in text.splitlines():
        m=re.match(r'\.text:([0-9A-F]{8})\s+(\S+)\s+proc\s+near',l)
        if m:
            current=int(m[1],16); seen.add(current)
        if ' endp' in l: current=None
        if current not in roots: continue
        # Only complete five-byte E8 rel32, confirmed by IDA mnemonic.
        m=re.match(r'\.text:([0-9A-F]{8}) E8 ((?:[0-9A-F]{2} ){3}[0-9A-F]{2})\s+call\s+([^;]+)',l)
        if m:
            site=int(m[1],16); target=site+5+int.from_bytes(bytes.fromhex(m[2]),'little',signed=True)
            edges.append(dict(caller=f'0x{current:08X}',caller_symbol=syms.get(current,roots[current]),site=f'0x{site:08X}',target=f'0x{target:08X}',target_symbol=syms.get(target,m[3].strip())))
    return edges,seen

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('dump',type=Path);p.add_argument('symbols',type=Path);p.add_argument('output',type=Path);a=p.parse_args()
    out=a.output;out.mkdir(parents=True,exist_ok=True);syms=read_symbols(a.symbols)
    roots={va:n for va,n in syms.items() if re.match(r'CMenuManager(?:::|__)',n) and 0x570000<=va<0x580000}; roots.update({va:n for va,n in syms.items() if n.startswith(('RenderMenus(','FrontendIdle('))})
    with zipfile.ZipFile(a.dump) as z:
        names=z.namelist(); part=lambda i: z.read(next(n for n in names if n.endswith(f'.part{i:02}'))).decode('utf-8',errors='replace')
        raw=extract_table(part(21));edges=[];seen=set()
        for i in [6,7]:
            e,s=calls_in(part(i),roots,syms);edges+=e;seen|=s
        # Root addresses verified by symbol list and/or actual proc header.
        rows=[dict(address=f'0x{va:08X}',symbol=syms.get(va,name),source="Hoodlum symbol list + IDA procedure header",proc_seen=va in seen) for va,name in sorted(roots.items())]
    (out/'menu_table.bin').write_bytes(raw);export(raw,out/'pages')
    for filename,items in [('native_functions.csv',rows),('direct_calls.csv',edges)]:
        with (out/filename).open('w',newline='',encoding='utf-8') as f:
            w=csv.DictWriter(f,fieldnames=list(items[0]));w.writeheader();w.writerows(items)
    # Directly named adjacent subsystem symbols, not necessarily reachable.
    prefixes=('CMenuSystem','CFont','CText','CMessages','CSprite2d','CRadar','CStats','C_PcSave','CGenericGameStorage','CControllerConfigManager','CLoadingScreen','CUserDisplay','CUserRadioTrackManager','CAEUserRadioTrackManager')
    adjacent=[dict(address=f'0x{va:08X}',symbol=n) for va,n in sorted(syms.items()) if any(n.startswith(k+'::') or n.startswith(k+'__') for k in prefixes)]
    with (out/'adjacent_symbols.csv').open('w',newline='',encoding='utf-8') as f:
        w=csv.DictWriter(f,fieldnames=['address','symbol']);w.writeheader();w.writerows(adjacent)
    pages=decode(raw); report=dict(bytes=len(raw),sha256=hashlib.sha256(raw).hexdigest(),pages=len(pages),entries=sum(len(p['entries']) for p in pages),nonzero_actions=sum(e['action_id']!=0 for p in pages for e in p['entries']),root_functions=len(rows),root_proc_seen=sum(r['proc_seen'] for r in rows),direct_calls=len(edges),distinct_targets=len({e['target'] for e in edges}),adjacent_named_symbols=len(adjacent),verification='Independent IDA hex column and field directives match exactly. Code symbol base 0x401000 from IDA header. Direct E8 calls only; indirect/jump edges omitted. Root set derives exclusively from Hoodlum symbols. Public enum names in page JSON are annotations, not primary evidence.')
    (out/'report.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report,indent=2))
if __name__=='__main__':main()
