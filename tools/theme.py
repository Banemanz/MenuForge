"""Compile presentation-only theme edits to editable static folders with native identity intact."""
import argparse, html, json, re, shutil, base64, tempfile
from pathlib import Path
from decode_table import decode
from export_static import export_site
from roundtrip import require,load_folder,sha,BASELINE,read_json,folder_name
ROOT=Path(__file__).resolve().parents[1]
STYLE='''*{box-sizing:border-box}html,body{margin:0;width:100%;height:100%;background:#111;color:#eee;font-family:Arial,sans-serif}body{display:grid;place-items:center;overflow:hidden} .stage{position:relative;width:min(100vw,calc(100vh * 16 / 9));aspect-ratio:16/9;overflow:hidden;background-size:cover;background-position:center;container-type:inline-size}.title,.entry{position:absolute;margin:0;white-space:pre-wrap;overflow-wrap:anywhere}.title{font-family:Arial,sans-serif;line-height:1.2;font-weight:700}.entry{display:block;appearance:none;border:0;border-radius:0;margin:0;text-align:left;cursor:pointer;background:transparent;font:inherit;line-height:1.2;font-weight:400;text-decoration:none}.entry:focus-visible,.entry:hover{outline:2px solid #e4b96d}.entry:disabled{opacity:1;cursor:default}.note{position:absolute;bottom:1%;right:1%;font-size:1.1cqw;color:#ddd;pointer-events:none}'''
FONTS={'sans':'Arial, sans-serif','serif':'Georgia, serif','mono':'monospace','custom':'ThemeCustom, sans-serif'}
COLOR=re.compile(r'#[0-9a-fA-F]{6}\Z')
NUM_FIELDS={'x':(-100,100),'y':(-100,100),'w':(1,200),'size':(0.5,20),'opacity':(0,1)}
def default_theme(pages):
    return {'schema':1,'native_sha256':BASELINE,'pages':{str(p['page_id']):{'background':'#16191d','image':'','font_data':'','title':p['title_gxt_key'],'title_color':'#e2bc75','entries':{str(e['slot']):{'label':e['gxt_key'] or '(dynamic)','x':7,'y':20+i*min(6.3,70/max(1,sum(bool(q['action_id']) for q in p['entries']))),'w':48,'size':3,'color':'#eeeeee','fill':'#25282b','opacity':1,'font':'sans'} for i,e in enumerate([e for e in p['entries'] if e['action_id']])}} for p in pages}}
def asset(s,types):
    require(isinstance(s,str),'asset type');
    if not s:return None
    m=re.fullmatch(r'data:([^;,]+);base64,([A-Za-z0-9+/=]+)',s);require(m is not None and m[1] in types,'unsupported asset type')
    require(len(m[2])<=16_000_000,'asset too large');b=base64.b64decode(m[2],validate=True);require(bool(b),'empty asset');return types[m[1]],b
def validate(t,pages):
    require(type(t) is dict and set(t)=={'schema','native_sha256','pages'} and type(t['schema']) is int and t['schema']==1 and t['native_sha256']==BASELINE,'theme version/fingerprint mismatch')
    require(set(t['pages'])=={str(p['page_id']) for p in pages},'theme page set')
    for p in pages:
        q=t['pages'][str(p['page_id'])];require(set(q)=={'background','image','font_data','title','title_color','entries'},'page fields')
        for k in ('background','title_color'):require(isinstance(q[k],str) and COLOR.fullmatch(q[k]),'invalid color')
        require(isinstance(q['title'],str) and len(q['title'])<=512,'title')
        asset(q['image'],IMAGES);asset(q['font_data'],FONT_TYPES)
        require(set(q['entries'])=={str(e['slot']) for e in p['entries'] if e['action_id']},'theme slot set')
        for e in q['entries'].values():
            require(set(e)==set(NUM_FIELDS)|{'label','color','fill','font'},'entry fields')
            require(isinstance(e['label'],str) and len(e['label'])<=512,'label')
            for k,(lo,hi) in NUM_FIELDS.items():require(type(e[k]) in (int,float) and lo<=e[k]<=hi,'entry numeric range '+k)
            for k in ('color','fill'):require(isinstance(e[k],str) and COLOR.fullmatch(e[k]),'entry color')
            require(e['font'] in FONTS,'font')
            if e['font']=='custom':require(bool(q['font_data']),'custom font missing')
    return t
IMAGES={'image/png':'png','image/jpeg':'jpg','image/webp':'webp','image/gif':'gif'}
FONT_TYPES={'font/ttf':'ttf','font/otf':'otf','font/woff':'woff','font/woff2':'woff2'}
def compile_theme(t,out,raw):
    pages=decode(raw);require(sha(raw)==BASELINE,'source fingerprint');validate(t,pages);out=Path(out);require(not out.exists(),'output already exists')
    out.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(dir=out.parent) as tmp:
        work=Path(tmp)/'theme';export_site(raw,work);(work/'style.css').write_text(STYLE,encoding='utf-8')
        (work/'theme.json').write_text(json.dumps(t,ensure_ascii=False,indent=2)+'\n',encoding='utf-8');esc=lambda x:html.escape(str(x),quote=True)
        for p in pages:
            i=p['page_id'];q=t['pages'][str(i)];d=work/folder_name(i);css=[];image=asset(q['image'],IMAGES);font=asset(q['font_data'],FONT_TYPES)
            if image:
                ext,b=image;(d/f'background.{ext}').write_bytes(b);css.append(f'.stage{{background-image:url("background.{ext}")}}')
            if font:
                ext,b=font;(d/f'custom.{ext}').write_bytes(b);css.append(f'@font-face{{font-family:ThemeCustom;src:url("custom.{ext}")}}')
            css.append(f'.stage{{background-color:{q["background"]}}}.title{{left:7%;top:5%;font-size:4cqw;color:{q["title_color"]}}}')
            items=[]
            for e in p['entries']:
                if not e['action_id']:continue
                s=e['slot'];v=q['entries'][str(s)];attrs=' '.join(f'data-{k.replace("_","-")}="{esc(val)}"' for k,val in {'page':i,**{k:e[k] for k in ('slot','action_id','gxt_key','target_page','entry_type','x','y','align')}}.items())
                css.append(f'#slot-{s}{{left:{v["x"]}%;top:{v["y"]}%;width:{v["w"]}%;font-size:{v["size"]}cqw;color:{v["color"]};background:{v["fill"]};opacity:{v["opacity"]};font-family:{FONTS[v["font"]]};padding:.45cqw 1cqw}}')
                content=esc(v['label']);common=f'id="slot-{s}" class="entry" {attrs}'
                if e['action_id']==5 and 0<=e['target_page']<42 and e['target_page']!=i:items.append(f'<a {common} href="../{folder_name(e["target_page"])}/index.html" style="text-decoration:none">{content}</a>')
                else:items.append(f'<button {common} disabled>{content}</button>')
            (d/'style.css').write_text('\n'.join(css)+'\n',encoding='utf-8')
            (d/'index.html').write_text(f'<!doctype html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><link rel="stylesheet" href="../style.css"><link rel="stylesheet" href="style.css"></head><body><main class="stage"><h1 class="title">{esc(q["title"])}</h1>{"".join(items)}<a class="note" href="../index.html" style="pointer-events:auto">All screens · offline preview</a></main></body></html>',encoding='utf-8')
        imported,count=load_folder(work,raw,True);require(imported==raw and count==169,'compiled theme validation failed');work.rename(out)
    return count

def main():
    p=argparse.ArgumentParser(description=__doc__);s=p.add_subparsers(dest='cmd',required=True);a=s.add_parser('default');a.add_argument('output',type=Path);a=s.add_parser('build');a.add_argument('theme',type=Path);a.add_argument('output',type=Path);a=p.parse_args();raw=(ROOT/'extracted/menu_table.bin').read_bytes()
    if a.cmd=='default':
        with a.output.open('x',encoding='utf-8') as f:json.dump(default_theme(decode(raw)),f,indent=2)
    else:print('Validated bindings:',compile_theme(read_json(a.theme),a.output,raw))
if __name__=='__main__':main()
