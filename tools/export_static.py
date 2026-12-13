"""Generate editable, offline HTML/CSS inventory pages from the native table.
Not an in-game renderer. GXT keys remain literal until local GXT import exists.
"""
import argparse, html, json
from pathlib import Path
from decode_table import decode

def export_site(raw, out):
    pages=decode(raw); out=Path(out); out.mkdir(parents=True,exist_ok=True)
    esc=lambda s: html.escape(str(s),quote=True)
    dirs={p['page_id']:f"{p['page_id']:02d}-{p['symbol'][7:].lower().replace('_','-')}" for p in pages}
    def doc(title,content,css):
        return f'<!doctype html>\n<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>{esc(title)}</title><link rel="stylesheet" href="{css}"></head><body>{content}</body></html>\n'
    (out/'style.css').write_text('''/* Inventory theme, not a recreation of GTA's original visuals. */
:root { color-scheme:dark; font-family:system-ui,sans-serif; background:#141617; color:#eee; }
body { margin:0; padding:clamp(1rem,4vw,3rem); } main { max-width:60rem; margin:auto; }
h1 { font-size:clamp(1.6rem,4vw,2.8rem); } a { color:#e2bc75; } nav { margin-block:1rem; }
.entries { display:grid; gap:.5rem; } .entry { display:block; box-sizing:border-box; width:100%; text-align:left; padding:.8rem 1rem; border:1px solid #555; border-radius:.2rem; background:#25282b; color:inherit; font:inherit; text-decoration:none; }
.entry:focus-visible,.entry:hover { outline:2px solid #e2bc75; } small { display:block; color:#b5b5b5; font-size:.8rem; margin-top:.3rem; } .entry[disabled] { opacity:.7; } .notice { color:#c8c8c8; }
''',encoding='utf-8')
    links=''.join(f'<li><a href="{dirs[p["page_id"]]}/index.html">{p["page_id"]:02d} — {esc(p["symbol"])} ({esc(p["title_gxt_key"])})</a></li>' for p in pages)
    (out/'index.html').write_text(doc('Hoodlum frontend inventory',f'<main><h1>Hoodlum frontend</h1><p class="notice">Offline inventory. GXT keys are not translated. Links preview literal page targets only; no game actions execute.</p><ol>{links}</ol></main>','style.css'),encoding='utf-8')
    for p in pages:
        pid=p['page_id']; d=out/dirs[pid]; d.mkdir(exist_ok=True)
        (d/'native.json').write_text(json.dumps(p,indent=2)+'\n',encoding='utf-8')
        (d/'style.css').write_text('/* Per-page overrides. */\n',encoding='utf-8')
        items=[]
        for e in p['entries']:
            if not e['action_id']: continue
            attrs=' '.join(f'data-{k.replace("_","-")}="{esc(v)}"' for k,v in {'page':pid,'slot':e['slot'],'action_id':e['action_id'],'gxt_key':e['gxt_key'],'target_page':e['target_page'],'entry_type':e['entry_type'],'x':e['x'],'y':e['y'],'align':e['align']}.items())
            label=esc(e['gxt_key'] or '(dynamic/empty label)'); detail=f'<small>Slot {e["slot"]} · action {e["action_id"]} · native X/Y {e["x"]}, {e["y"]}</small>'
            if e['action_id']==5 and e['target_page'] in dirs and e['target_page'] not in (pid,42,43):
                items.append(f'<a class="entry" {attrs} href="../{dirs[e["target_page"]]}/index.html">{label}{detail}</a>')
            elif e['action_id']==1: items.append(f'<div class="entry" {attrs}>{label}{detail}</div>')
            else: items.append(f'<button class="entry" {attrs} disabled>{label}{detail}</button>')
        content=f'<main><nav><a href="../index.html">All screens</a></nav><h1>{esc(p["symbol"])}</h1><p>Page {pid} · title key {esc(p["title_gxt_key"])}</p><p class="notice">Raw native entries, not final draw-time layout. Disabled actions require GTA runtime.</p><div class="entries">'+(''.join(items) or '<p>No nonzero static actions; native code may render dynamic content.</p>')+'</div></main>'
        (d/'index.html').write_text(doc(p['symbol'],content,'../style.css').replace('</head>','<link rel="stylesheet" href="style.css"></head>'),encoding='utf-8')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('table',type=Path);p.add_argument('output',type=Path);a=p.parse_args();export_site(a.table.read_bytes(),a.output)
