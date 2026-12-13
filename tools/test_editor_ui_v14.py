from pathlib import Path
from playwright.sync_api import sync_playwright
r=Path(__file__).resolve().parents[1];out=r/'previews';out.mkdir(exist_ok=True)
with sync_playwright() as pw:
 b=pw.chromium.launch(executable_path='/usr/bin/chromium',args=['--no-sandbox','--disable-gpu']);p=b.new_page(viewport={'width':1600,'height':1000});errors=[];p.on('pageerror',lambda e:errors.append(str(e)));html=(r/'desktop/web/index.html').read_text()
 for js in ['data.js','studio.js','editor.js','desktop.js']:html=html.replace(f'<script src="{js}"></script>','<script>'+ (r/'desktop/web'/js).read_text().replace('</script>','<\\/script>')+'</script>')
 p.set_content(html);p.wait_for_selector('#stage .entry');assert p.locator('#pages button').count()==44
 for page,prop,name in [(5,'map_widget','map'),(38,'content_widget','keybindings'),(2,'content_widget','brief')]:
  p.locator('#pages button').nth(page).click();assert p.locator('#stage .map-widget').count()==1
  h=p.locator('.map-handle').bounding_box();p.mouse.move(h['x']+6,h['y']+6);p.mouse.down();p.mouse.move(h['x']-20,h['y']-10,steps=6);p.mouse.up();assert p.evaluate(f'!!q().{prop}');p.screenshot(path=str(out/f'v14-editor-{name}.png'))
 assert not errors,errors;b.close()
print('Map, key bindings and brief widgets loaded and resized; no JS errors')
