from pathlib import Path
from playwright.sync_api import sync_playwright
from PIL import Image, ImageDraw
import io,re
r=Path(__file__).resolve().parents[1]; w=r/'desktop/web'; html=re.sub(r'<script src="([\w.]+)"></script>',lambda m:'<script>'+ (w/m[1]).read_text().replace('</script>','<\\/script>')+'</script>',(w/'index.html').read_text())
with sync_playwright() as p:
 br=p.chromium.launch(executable_path='/usr/bin/chromium',args=['--no-sandbox']); page=br.new_page(viewport={'width':1600,'height':1000});errors=[];page.on('pageerror',lambda e:errors.append(str(e)));page.set_content(html);page.locator('#pages button').nth(38).click()
 page.get_by_role('button',name='Enable individual row overrides').click();d=page.locator('#text-page-props details').filter(has_text='Individual control rows').first
 d.locator('label').filter(has_text='Optional text override').first.locator('input').fill('Fire / shoot');d.locator('label').filter(has_text='Optional text override').first.locator('input').press('Tab');assert page.evaluate('q().key_rows[0].label.text')=='Fire / shoot'
 d.locator('label').filter(has_text='Font').first.locator('select').select_option('serif');assert page.evaluate('q().key_rows[0].label.font')=='serif'
 d.get_by_role('button',name='Vehicle',exact=True).click();d.locator('label').filter(has_text='Font').last.locator('select').select_option('mono');assert page.evaluate('q().key_rows[28].value.font')=='mono'
 d.get_by_role('button',name='Foot',exact=True).click();page.screenshot(path=str(r/'previews/v17-editor-controls.png'))
 buf=io.BytesIO();im=Image.new('RGBA',(32,48),(0,0,0,0));draw=ImageDraw.Draw(im);draw.polygon([(2,2),(2,43),(12,30),(26,29)],fill=(255,208,120,255),outline=(32,32,32,255),width=2);im.save(buf,'PNG')
 cur=page.locator('#text-page-props details').filter(has_text='Global cursor (all menus)').first;cur.locator('summary').click();cur.locator('input[data-cursor-image]').set_input_files({'name':'cursor.png','mimeType':'image/png','buffer':buf.getvalue()});page.wait_for_function('theme.cursor?.image.startsWith("data:image/png")');assert page.evaluate('valid(theme)');cur.locator('label').filter(has_text='Hotspot X').locator('input').fill('10');cur.locator('label').filter(has_text='Hotspot X').locator('input').press('Tab');assert page.evaluate('theme.cursor.hot_x')==10
 page.screenshot(path=str(r/'previews/v17-editor-cursor.png'));cur.get_by_role('button',name='Use original GTA cursor').click();assert page.evaluate('!theme.cursor&&valid(theme)');assert not errors,errors;br.close();print('Control row label/value overrides, foot/vehicle tabs, custom cursor image/hotspot and original cursor restore passed')
