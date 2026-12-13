from pathlib import Path
from playwright.sync_api import sync_playwright
r=Path(__file__).resolve().parents[1]; out=r/'previews';out.mkdir(exist_ok=True)
with sync_playwright() as pw:
 b=pw.chromium.launch(executable_path='/usr/bin/chromium',args=['--no-sandbox','--disable-gpu']); p=b.new_page(viewport={'width':1600,'height':1000});errors=[];p.on('pageerror',lambda e:errors.append(str(e)));p.on('dialog',lambda d:d.accept());html=(r/'desktop/web/index.html').read_text();
 for js in ['data.js','studio.js','editor.js','desktop.js']: html=html.replace(f'<script src="{js}"></script>','<script>'+ (r/'desktop/web'/js).read_text().replace('</script>','<\\/script>')+'</script>');
 p.set_content(html);p.wait_for_selector('#stage .entry');assert p.locator('#pages button').count()==44; p.locator('#pages button').nth(41).click()
 for key,name in [('iv','liberty'),('rdr','frontier'),('v','los-santos')]:
  p.locator('#preset').select_option(key);p.locator('#apply-preset').click();p.locator('#stage').screenshot(path=str(out/f'preset-{name}.png'))
 p.locator('#pages button').nth(3).click();assert '[slider]' in p.locator('#slots').inner_text();p.locator('summary').filter(has_text='Live native text').click();p.screenshot(path=str(out/'editor-audio.png'));p.locator('#pages button').nth(5).click();assert p.locator('.map-widget').count()==1;h=p.locator('.map-handle').bounding_box();p.mouse.move(h['x']+8,h['y']+8);p.mouse.down();p.mouse.move(h['x']-75,h['y']-35,steps=6);p.mouse.up();assert p.evaluate('q().map_widget.w')<86;p.screenshot(path=str(out/'editor-map.png'));assert not errors,errors;b.close()
print('Chromium local editor: 44 pages, 3 presets, native widget classification, map resize, no JS exceptions. HTTP integration not exercised by this test.')
