"""Test the real editor with optional starter assets and all pause presets."""
from pathlib import Path
import base64, json, os, re
from playwright.sync_api import sync_playwright
from PIL import Image
from io import BytesIO
root=Path(__file__).resolve().parents[1]; w=root/'desktop/web'
assets={}
for k in ('waterless','watered'):
 p=w/f'starter-{k}.png'
 if p.exists(): b=p.read_bytes()
 else:
  buf=BytesIO();Image.new('RGBA',(32,32),(60,120,70,0 if k=='waterless' else 255)).save(buf,format='PNG');b=buf.getvalue()
 assets[k]='data:image/png;base64,'+base64.b64encode(b).decode()
def inline(m):
 s=(w/m[1]).read_text().replace('</script>','<\\/script>')
 if m[1]=='data.js':s+='\nwindow.HUDI_STARTER_MAPS='+json.dumps(assets)+';window.EXAMPLE.pages["41"].pause_map_widget.art=window.HUDI_STARTER_MAPS.waterless;'
 return '<script>'+s+'</script>'
html=re.sub(r'<script src="([\w.]+)"></script>',inline,(w/'index.html').read_text())
with sync_playwright() as pw:
 browser=pw.chromium.launch(executable_path=os.environ.get('MENUFORGE_BROWSER','/usr/bin/chromium'),args=['--no-sandbox'])
 page=browser.new_page(viewport={'width':1600,'height':1000});page.set_default_timeout(10000);errors=[]
 page.on('pageerror',lambda e:errors.append(str(e)));page.on('dialog',lambda d:d.accept());page.set_content(html,timeout=60000)
 page.evaluate('setPage(41)');page.get_by_role('button',name='Live map preview',exact=True).click()
 assert page.evaluate('q().pause_map_widget.art===window.HUDI_STARTER_MAPS.waterless')
 page.locator('[data-widget="pause_map_widget"] img').evaluate('(el)=>el.decode()')
 page.screenshot(path=str(root/'validation/current/editor-HD-default.png'))
 page.get_by_text('Use HD map with water',exact=True).click();assert page.evaluate('q().pause_map_widget.art===window.HUDI_STARTER_MAPS.watered')
 page.get_by_text('Restore native map artwork',exact=True).click();assert not page.evaluate('!!q().pause_map_widget.art')
 page.get_by_text('Use HD transparent map',exact=True).click();assert page.evaluate('q().pause_map_widget.art===window.HUDI_STARTER_MAPS.waterless')
 page.get_by_label('Disable click to open Map',exact=True).check();assert page.evaluate('q().pause_map_widget.read_only')
 page.get_by_label('Disable click to open Map',exact=True).uncheck()
 for preset in ('iv','rdr','v'):
  page.evaluate('p=>{theme=clone(window.EXAMPLE);setPage(41);applyPreset(p,"page")}',preset)
  assert page.evaluate('q().pause_map_widget.art===window.HUDI_STARTER_MAPS.waterless')
  assert page.evaluate('''()=>{const a=document.querySelector('[data-widget="pause_map_widget"]').getBoundingClientRect();return [...document.querySelectorAll('#stage .entry')].every(e=>{const b=e.getBoundingClientRect();return !(a.left<b.right&&b.left<a.right&&a.top<b.bottom&&b.top<a.bottom)})}'''),preset
  page.locator('[data-widget="pause_map_widget"] img').evaluate('(el)=>el.decode()')
  page.screenshot(path=str(root/f'validation/current/editor-HD-{preset}.png'))
  if os.environ.get("MENUFORGE_PRESET_MAP_TEST_DIR"):
   target=Path(os.environ["MENUFORGE_PRESET_MAP_TEST_DIR"]);target.mkdir(parents=True,exist_ok=True);(target/f"{preset}.json").write_text(page.evaluate("JSON.stringify(q())"))
 assert not errors,errors
 print('PASS: starter HD art selection, native restore, click toggle and 3 nonoverlapping named preset layouts')
 browser.close()
