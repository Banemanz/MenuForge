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
 root=Path(os.environ['HUDIMIZER_TEST_DIR'])
 page.fill('#find-page','41')
 assert page.locator('#pages button:visible').count()==1
 page.fill('#find-page','')
 for key in ['iv','rdr','v']:
  page.select_option('#preset',key)
  page.click('#apply-preset')
  assert page.locator('#theme-preview').is_visible()
  page.select_option('#preview-page','33')
  assert page.locator('#theme-screen .entry').count()==5
  page.select_option('#preview-page','34')
  assert page.locator('#theme-screen .entry').count()==3
  page.click('#preview-close')
  assert page.evaluate('pid===34')
  page.click('#apply-preset')
  page.click('#confirm-theme')
  page.mouse.move(0,0)
  page.wait_for_timeout(350)
  assert page.evaluate('valid(theme)&&pid===41')
  page.locator('#stage').screenshot(path=str(r/f'previews/v22-{key}.png'))
  if key=='v':page.screenshot(path=str(r/'previews/v22-editor.png'))
  (root/(key+'.json')).write_text(page.evaluate('JSON.stringify(theme)'))
  page.click('#undo')
  assert page.evaluate('!theme.pages[41].image')
  page.click('#redo')
  assert page.evaluate('!!theme.pages[41].image')
  page.click('#undo')
  page.evaluate('setPage(34)')
 page.select_option('#preset-scope','page')
 page.click('#apply-preset')
 page.click('#confirm-theme')
 assert page.evaluate('pid===34&&!!q().image&&!theme.pages[41].image')
 assert not errors,errors
 br.close()
