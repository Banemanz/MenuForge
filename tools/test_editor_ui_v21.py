from pathlib import Path
from playwright.sync_api import sync_playwright
from PIL import Image, ImageDraw
import io,re
r=Path(__file__).resolve().parents[1]; w=r/'desktop/web'; html=re.sub(r'<script src="([\w.]+)"></script>',lambda m:'<script>'+ (w/m[1]).read_text().replace('</script>','<\\/script>')+'</script>',(w/'index.html').read_text())
import os
with sync_playwright() as p:
 br=p.chromium.launch(executable_path=os.environ.get('HUDIMIZER_BROWSER','/usr/bin/chromium'),args=['--no-sandbox'])
 page=br.new_page(viewport={'width':1650,'height':1050})
 page.set_default_timeout(3000)
 errors=[]
 page.on('pageerror',lambda e:errors.append(str(e)))
 page.on('dialog',lambda d:d.accept())
 page.set_content(html)
 assert not errors,errors
 for mode in ['metro','range','signal']:
  page.select_option('#composition',mode)
  page.click('#compose')
  assert page.evaluate('pid===41&&valid(theme)')
  assert page.locator('#stage .entry').count()==7
  page.locator('#stage').screenshot(path=str(r/f'previews/v21-{mode}.png'))
  page.click("#skin-pages")
  assert page.evaluate("pid===33&&valid(theme)")
  page.locator("#stage").screenshot(path=str(r/f"previews/v21-{mode}-options.png"))
  if os.getenv('HUDIMIZER_TEST_DIR'):
   (Path(os.environ['HUDIMIZER_TEST_DIR'])/(mode+'.json')).write_text(page.evaluate('JSON.stringify(theme)'))
 page.evaluate("setPage(41);theme.shared_layers=[]")
 page.click('#edit-art')
 page.get_by_role('button',name='+ text',exact=True).click()
 page.get_by_label('Caption',exact=True).fill('Custom heading')
 page.get_by_label('Caption',exact=True).press('Tab')
 assert page.evaluate('q().layers.at(-1).text')=='Custom heading'
 page.locator('.art-box').drag_to(page.locator('#stage'),target_position={'x':400,'y':200})
 assert page.evaluate('q().layers.at(-1).x')!=15
 page.get_by_role('button',name='Copy layer',exact=True).click()
 page.evaluate('setPage(34)')
 page.get_by_role('button',name='Paste layer',exact=True).click()
 assert page.evaluate('q().layers.at(-1).text')=='Custom heading'
 page.click('#undo')
 assert page.evaluate('!q().layers?.length')
 assert not errors,errors
 page.get_by_role("button",name="Shared layers",exact=True).click()
 page.get_by_role("button",name="+ panel",exact=True).click()
 ids=page.get_by_label("Page IDs (empty for all)")
 ids.fill("34, 41");ids.press("Tab")
 assert page.evaluate("theme.shared_layers[0].pages.join()")=="34,41"
 page.evaluate("setPage(1)")
 assert not page.locator("#stage .art").count()
 page.evaluate("setPage(41)")
 assert page.evaluate("valid(theme)") and not errors,errors
 br.close()
