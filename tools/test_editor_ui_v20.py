from pathlib import Path
from playwright.sync_api import sync_playwright
from PIL import Image, ImageDraw
import io,re
r=Path(__file__).resolve().parents[1]; w=r/'desktop/web'; html=re.sub(r'<script src="([\w.]+)"></script>',lambda m:'<script>'+ (w/m[1]).read_text().replace('</script>','<\\/script>')+'</script>',(w/'index.html').read_text())
with sync_playwright() as p:
 br=p.chromium.launch(executable_path=__import__('os').environ.get('HUDIMIZER_BROWSER','/usr/bin/chromium'),args=['--no-sandbox']); page=br.new_page(viewport={'width':1600,'height':1000});errors=[];page.on('pageerror',lambda e:errors.append(str(e)));page.set_content(html);page.locator('#pages button').nth(38).click()
 page.get_by_role('button',name='Enable individual row overrides').click();d=page.locator('#text-page-props details').filter(has_text='Individual control rows').first
 page.set_default_timeout(3000)
 for vehicle in [False,True]:
  if vehicle:d.get_by_role('button',name='Vehicle',exact=True).click()
  d.get_by_label('Display position').select_option(index=5)
  x=d.get_by_label('Binding 2 X offset')
  x.fill('12');x.press('Tab')
  assert page.evaluate('q().key_rows[keyMode?28:0].columns[1]')==12
  assert page.locator('[data-native-row]').nth(5).get_attribute('data-native-row')=='0'
  assert page.evaluate('valid(theme)')
  d.get_by_label('Display position').scroll_into_view_if_needed()
  page.screenshot(path=str(r/('previews/v20-vehicle.png' if vehicle else 'previews/v20-foot.png')))
  d.get_by_role('button',name='Restore native order').click()
  assert page.locator('[data-native-row]').first.get_attribute('data-native-row')=='0'
 assert not errors,errors
 br.close()
