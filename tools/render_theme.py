"""Bake trusted local HTML/CSS into lossless BGRA surfaces + native slot rectangles."""
import argparse,json,os,shutil,struct,tempfile
from pathlib import Path
from PIL import Image
from io import BytesIO
from playwright.sync_api import sync_playwright
from roundtrip import BASELINE,sha,require,load_folder,folder_name
from decode_table import decode
from txd import encode as encode_txd, Texture
ROOT=Path(__file__).resolve().parents[1]
HEADER=struct.Struct('<4sHHIIII')
RECT=struct.Struct('<Iiiii')
def pack(page,w,h,regions,pixels):
    require(0<=page<44 and 1<=w<=4096 and 1<=h<=4096 and len(pixels)==w*h*4,'surface dimensions')
    require(len(regions)<=12 and len({r[0] for r in regions})==len(regions),'regions')
    for slot,l,t,r,b in regions:require(0<=slot<12 and 0<=l<r<=w and 0<=t<b<=h,'invalid region')
    return HEADER.pack(b'SAFR',1,page,w,h,len(regions),len(pixels))+b''.join(RECT.pack(*r) for r in regions)+pixels

def bake(folder,out,w,h,ids,previews=False):
    folder=folder.resolve();raw=(ROOT/'extracted/menu_table.bin').read_bytes();require(sha(raw)==BASELINE,'baseline changed')
    load_folder(folder,raw,True);pages=decode(raw);require(not out.exists(),'output exists');require(1<=w<=4096 and 1<=h<=4096,'dimensions')
    out.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(dir=out.parent) as td,sync_playwright() as pw:
        dest=Path(td)/'rendered';dest.mkdir();manifest=[]
        if previews:(dest/'previews').mkdir()
        browser=pw.chromium.launch(executable_path=os.environ.get('SA_CHROMIUM') or shutil.which('chromium') or None,headless=True)
        ctx=browser.new_context(viewport={'width':w,'height':h},device_scale_factor=1,java_script_enabled=False,offline=True)
        import re,base64,mimetypes
        ctx.route('**/*',lambda r:r.abort());page=ctx.new_page()
        for i in ids:
            p=pages[i];d=folder/folder_name(i)
            def inline_css(f):
                def url(m):
                    asset=(f.parent/m[1]).resolve();require(asset.is_relative_to(folder) and asset.is_file(),'asset outside theme or missing')
                    mime=mimetypes.guess_type(asset)[0] or 'application/octet-stream'
                    return 'url("data:'+mime+';base64,'+base64.b64encode(asset.read_bytes()).decode()+'")'
                return re.sub(r'url\("([^"]+)"\)',url,f.read_text(encoding='utf-8'))
            html=(d/'index.html').read_text(encoding='utf-8')
            css=inline_css(folder/'style.css')+'\n'+inline_css(d/'style.css')
            html=re.sub(r'<link rel="stylesheet"[^>]*>','',html)
            html=html.replace('</head>','<meta http-equiv="Content-Security-Policy" content="default-src \'none\'; style-src \'unsafe-inline\'; img-src data:; font-src data:"><style>'+css+'\n*,*::before,*::after{animation:none!important;transition:none!important}.note{visibility:hidden!important}</style></head>')
            page.set_content(html,wait_until='load');page.evaluate('document.fonts.ready')
            stage=page.locator('.stage');require(stage.count()==1,'expected compiled theme stage');bounds=stage.bounding_box();require(bounds is not None,'hidden stage')
            png=stage.screenshot(animations='disabled');im=Image.open(BytesIO(png)).convert('RGBA');sw,sh=im.size;regions=[]
            expected={e['slot']:e for e in p['entries'] if e['action_id'] not in (0,1)}
            for el in stage.locator('[data-slot]').all():
                slot=int(el.get_attribute('data-slot'))
                if slot not in expected:continue
                b=el.bounding_box()
                if not b:continue
                l=max(0,round(b['x']-bounds['x']));t=max(0,round(b['y']-bounds['y']));r=min(sw,round(b['x']+b['width']-bounds['x']));bottom=min(sh,round(b['y']+b['height']-bounds['y']))
                if l<r and t<bottom:regions.append((slot,l,t,r,bottom))
            name=f'{i:02d}';pixels=im.tobytes('raw','BGRA');blob=pack(i,sw,sh,regions,pixels)
            # Reuse the validated SAFR region envelope, but store only metadata in SFM1.
            meta=b'SFM1'+blob[4:24+20*len(regions)];txd=encode_txd([Texture('page_'+name,sw,sh,pixels)])
            pd=dest/name;pd.mkdir();(pd/'menu.txd').write_bytes(txd);(pd/'layout.sfm').write_bytes(meta)
            if previews:(dest/'previews'/f'{name}.png').write_bytes(png)
            manifest.append({'page':i,'width':sw,'height':sh,'regions':regions,'txd_sha256':sha(txd),'layout_sha256':sha(meta),'pixel_sha256':sha(pixels)})
        browser.close();(dest/'manifest.json').write_text(json.dumps({'schema':2,'native_sha256':BASELINE,'pages':manifest,'limitations':'Static snapshots; native action availability and dynamic content not represented.'},indent=2));dest.rename(out)
    return manifest
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('theme',type=Path);p.add_argument('output',type=Path);p.add_argument('--width',type=int,default=1280);p.add_argument('--height',type=int,default=720);p.add_argument('--pages',type=int,nargs='+',default=list(range(44)));p.add_argument('--previews',action='store_true');a=p.parse_args();require(len(set(a.pages))==len(a.pages) and all(0<=i<44 for i in a.pages),'pages');print('Baked',len(bake(a.theme,a.output,a.width,a.height,a.pages,a.previews)),'screens')
