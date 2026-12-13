"""Decode exactly 44 x 226 bytes of native menu records. No executable patching."""
import argparse, json, struct
from pathlib import Path
from catalog import PAGES, ACTIONS, PAGE_SIZE, ITEM_SIZE, TABLE_VA

def key(raw):
    return raw.split(b'\0',1)[0].decode('ascii', errors='backslashreplace')

def decode(raw):
    if len(raw) != len(PAGES)*PAGE_SIZE:
        raise ValueError(f'Expected {len(PAGES)*PAGE_SIZE} bytes; got {len(raw)}')
    pages=[]
    for i,name in enumerate(PAGES):
        page=raw[i*PAGE_SIZE:(i+1)*PAGE_SIZE]
        title,parent,start=struct.unpack_from('<8sbb',page)
        entries=[]
        for j in range(12):
            a,label,typ,target,pad,x,y,align=struct.unpack_from('<B8sbbBhhH',page,10+j*ITEM_SIZE)
            entries.append(dict(slot=j, action_id=a, action_name='MENU_ACTION_'+ACTIONS[a] if 0<=a<len(ACTIONS) else None, gxt_key=key(label), gxt_key_hex=label.hex(), padding=pad, entry_type=typ, target_page=target,x=x,y=y,align=align,raw_hex=page[10+j*ITEM_SIZE:10+(j+1)*ITEM_SIZE].hex()))
        pages.append(dict(page_id=i,symbol='SCREEN_'+name,title_gxt_key=key(title),title_key_hex=title.hex(),header_hex=page[:10].hex(),parent_page=parent,start_entry=start,entries=entries))
    return pages

def export(raw,out):
    out=Path(out); out.mkdir(parents=True,exist_ok=True)
    pages=decode(raw)
    for page in pages:
        d=out/f"{page['page_id']:02d}-{page['symbol'][7:].lower().replace('_','-')}";d.mkdir(exist_ok=True)
        (d/'native.json').write_text(json.dumps(page,indent=2)+'\n',encoding='utf-8')
    (out/'index.json').write_text(json.dumps({'source_va':hex(TABLE_VA),'pages':pages},indent=2)+'\n',encoding='utf-8')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('raw_table',type=Path);p.add_argument('output',type=Path);a=p.parse_args();export(a.raw_table.read_bytes(),a.output)
