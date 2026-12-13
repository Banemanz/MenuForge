"""Strict Hoodlum native records and static-theme import. Never modifies an EXE."""
import argparse, hashlib, json, struct, shutil, re
from pathlib import Path
from html.parser import HTMLParser
from decode_table import decode, key
from catalog import PAGES, TABLE_VA
SIZE=44*226
BASELINE='2fdfcddd505ac2a9b92de3d9735faf6b1d7479933123b938fc868e2a646ef680'
def sha(b): return hashlib.sha256(b).hexdigest()
def require(ok,msg):
    if not ok: raise ValueError(msg)
def read_json(p):
    def no_dups(pairs):
        obj={}
        for k,v in pairs:
            require(k not in obj,f'duplicate JSON key {k}');obj[k]=v
        return obj
    return json.loads(p.read_text(encoding='utf-8'),object_pairs_hook=no_dups)
def intval(v,lo,hi):
    require(type(v) is int and lo<=v<=hi,f'invalid integer {v!r}');return v
def hexbytes(s,n):
    require(isinstance(s,str) and re.fullmatch('[0-9a-fA-F]{'+str(2*n)+'}',s) is not None,'bad hex field')
    return bytes.fromhex(s)
def encode(pages):
    """Reconstruct every byte from fields, then independently cross-check redundant raw fields."""
    require(len(pages)==44,'expected 44 pages'); out=bytearray()
    for i,p in enumerate(pages):
        require(intval(p['page_id'],0,43)==i,f'page ordering {i}')
        title=hexbytes(p['title_key_hex'],8);require(key(title)==p['title_gxt_key'],f'title mismatch {i}')
        header=struct.pack('<8sbb',title,intval(p['parent_page'],-128,127),intval(p['start_entry'],-128,127))
        require(header==hexbytes(p['header_hex'],10),f'header mismatch {i}');out+=header
        require(len(p['entries'])==12,f'slot count {i}')
        for j,e in enumerate(p['entries']):
            require(intval(e['slot'],0,11)==j,f'slot ordering {i}:{j}')
            label=hexbytes(e['gxt_key_hex'],8);require(key(label)==e['gxt_key'],f'label mismatch {i}:{j}')
            entry=struct.pack('<B8sbbBhhH',intval(e['action_id'],0,255),label,intval(e['entry_type'],-128,127),intval(e['target_page'],-128,127),intval(e['padding'],0,255),intval(e['x'],-32768,32767),intval(e['y'],-32768,32767),intval(e['align'],0,65535))
            require(entry==hexbytes(e['raw_hex'],18),f'entry mismatch {i}:{j}');out+=entry
    return bytes(out)
def folder_name(i): return f'{i:02d}-{PAGES[i].lower().replace("_","-")}'
class Bindings(HTMLParser):
    def __init__(self): super().__init__(convert_charrefs=True);self.bindings=[]
    def handle_starttag(self,tag,attrs):
        a=dict(attrs)
        if any(k in a for k in ('data-page','data-slot','data-action-id')):
            require(len(a)==len(attrs),'duplicate HTML attribute');self.bindings.append(a)
    handle_startendtag=handle_starttag
FIELDS=('slot','action_id','gxt_key','target_page','entry_type','x','y','align')
def verify_html(html,page):
    parser=Bindings();parser.feed(html);parser.close();seen=set();pid=page['page_id']
    expected={e['slot']:e for e in page['entries'] if e['action_id']}
    for a in parser.bindings:
        require(a.get('data-page')==str(pid),f'wrong HTML page {pid}')
        slot=a.get('data-slot');require(slot in {str(x) for x in expected},f'unknown HTML slot {pid}:{slot}')
        j=int(slot);require(j not in seen,f'duplicate HTML slot {pid}:{j}');seen.add(j)
        for k in FIELDS: require(a.get('data-'+k.replace('_','-'))==str(expected[j][k]),f'HTML binding changed {pid}:{j}:{k}')
    require(seen==set(expected),f'missing HTML slots {pid}: {set(expected)-seen}')
    return len(seen)
def load_folder(root,baseline=None,html=False):
    root=Path(root);pages=[];count=0
    expected={folder_name(i) for i in range(44)}
    actual={p.parent.name for p in root.glob('*/native.json')}
    require(actual==expected,'page directory set differs')
    for i in range(44):
        d=root/folder_name(i);p=read_json(d/'native.json');pages.append(p)
        if html: count+=verify_html((d/'index.html').read_text(encoding='utf-8'),p)
    raw=encode(pages)
    if (root/'index.json').is_file():
        index=read_json(root/'index.json');require(index['source_va']==hex(TABLE_VA),'index address mismatch');require(encode(index['pages'])==raw,'index and pages differ')
    if baseline is not None: require(raw==baseline,'native records differ from trusted baseline')
    return raw,count

def pe_table(path):
    """Read raw-backed RVA from PE32 with unique section mapping, never write."""
    b=Path(path).read_bytes();require(b[:2]==b'MZ' and len(b)>=64,'not DOS PE')
    pe=struct.unpack_from('<I',b,60)[0];require(pe+24<=len(b) and b[pe:pe+4]==b'PE\0\0','not PE')
    machine,n,_,_,_,opt_size,_=struct.unpack_from('<HHIIIHH',b,pe+4);opt=pe+24
    require(machine==0x14c and opt_size>=96 and opt+opt_size+40*n<=len(b),'not valid i386 PE')
    require(struct.unpack_from('<H',b,opt)[0]==0x10b,'not PE32');base=struct.unpack_from('<I',b,opt+28)[0];require(base==0x400000,'image base mismatch')
    rva=TABLE_VA-base;matches=[]
    for i in range(n):
        vs,va,rs,ptr=struct.unpack_from('<IIII',b,opt+opt_size+40*i+8)
        if va<=rva and rva+SIZE<=va+rs and rva+SIZE<=va+max(vs,rs):
            off=ptr+rva-va;require(off+SIZE<=len(b),'truncated section');matches.append(off)
    require(len(matches)==1,'menu RVA does not map uniquely to file bytes');raw=b[matches[0]:matches[0]+SIZE]
    require(sha(raw)==BASELINE,'not the known Hoodlum menu table (possibly packed or modified)');return raw

def main():
    p=argparse.ArgumentParser(description=__doc__);sub=p.add_subparsers(dest='cmd',required=True)
    a=sub.add_parser('import');a.add_argument('folder',type=Path);a.add_argument('output',type=Path);a.add_argument('--html',action='store_true');a.add_argument('--baseline',type=Path,default=Path(__file__).resolve().parents[1]/'extracted/menu_table.bin')
    a=sub.add_parser('extract-pe');a.add_argument('exe',type=Path);a.add_argument('output',type=Path)
    a=p.parse_args()
    if a.cmd=='import':
        baseline=a.baseline.read_bytes();require(sha(baseline)==BASELINE,'baseline fingerprint mismatch');raw,count=load_folder(a.folder,baseline,a.html)
    else: raw=pe_table(a.exe);count=0
    with a.output.open('xb') as f:f.write(raw)
    print(json.dumps({'bytes':len(raw),'sha256':sha(raw),'verified_html_bindings':count}))
if __name__=='__main__':main()
