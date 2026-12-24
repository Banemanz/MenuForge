from pathlib import Path
from playwright.sync_api import sync_playwright
from PIL import Image, ImageDraw
import io,re
r=Path(__file__).resolve().parents[1]; w=r/'desktop/web'; html=re.sub(r'<script src="([\w.]+)"></script>',lambda m:'<script>'+ (w/m[1]).read_text().replace('</script>','<\\/script>')+'</script>',(w/'index.html').read_text())
import os
with sync_playwright() as p:
 br=p.chromium.launch(executable_path=os.environ.get('MENUFORGE_BROWSER','/usr/bin/chromium'),args=['--no-sandbox'])
 page=br.new_page(viewport={'width':1650,'height':1050})
 page.set_default_timeout(3000)
 errors=[]
 page.on('pageerror',lambda e:errors.append(str(e)))
 page.on('dialog',lambda d:d.accept())
 page.set_content(html)
 assert not errors,errors
 page.evaluate('setPage(3)')
 page.locator('#widget-list').get_by_text('Radio stations').click()
 page.get_by_text('Right grid',exact=True).click()
 radio=page.locator('[data-widget=radio_widget]')
 assert radio.locator('[data-station]').count()==12
 page.get_by_text('Fit rows to left',exact=True).click()
 assert page.evaluate('Object.values(q().entries).every(t=>t.x+t.w<=73.001)&&valid(theme)')
 assert radio.get_attribute('data-grid')=='3 × 4'
 page.screenshot(path=str(r/'previews/v23-radio.png'))
 radio.locator('[data-station="4"]').dblclick()
 assert page.evaluate('radioArtIndex')==4
 page.evaluate('setPage(5)')
 page.locator('#widget-list').get_by_text('Map viewport').click()
 page.get_by_text('Fit 16:9',exact=True).click()
 page.locator('#widget-fields').get_by_text('−10%').click()
 page.evaluate('window.before=q().map_widget.x')
 page.locator('.map-frame').hover()
 page.mouse.down()
 page.mouse.move(830,615,steps=6)
 page.mouse.up()
 assert page.evaluate('q().map_widget.enabled && q().map_widget.x!==window.before')
 page.screenshot(path=str(r/'previews/v23-map.png'))
 page.evaluate("setSavePath('test');api=async (name,body)=>({backup:name+' '+body.Expected});true")
 page.keyboard.press('Control+s')
 assert page.locator('#status').inner_text()=='Saved. Previous files in save test'
 assert not errors,errors
 br.close()
