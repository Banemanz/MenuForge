"""Exercise the editor UI in Chromium; source-inline mode for restricted CI."""
from pathlib import Path
import base64, io, subprocess, os, re
from PIL import Image, ImageDraw
from playwright.sync_api import sync_playwright
root=Path(__file__).resolve().parents[1]
# Original synthetic reference, not a GTA asset. Square grid makes cropping obvious.
im=Image.new('RGB',(512,512),'#728cb0'); d=ImageDraw.Draw(im)
for i in range(0,512,32):
 d.line((i,0,i,512),fill='#40596a');d.line((0,i,512,i),fill='#40596a')
d.polygon([(30,20),(220,50),(230,180),(150,240),(40,210)],fill='#56745d');d.polygon([(285,15),(480,30),(490,235),(380,260),(260,170)],fill='#8c8065');d.polygon([(35,285),(195,250),(290,310),(255,480),(50,495)],fill='#617a61');d.polygon([(330,280),(480,270),(485,480),(305,500)],fill='#b1a18b')
for a,b,c,e in [(40,130,450,400),(10,400,490,130),(260,0,260,512),(0,260,512,260)]:d.line((a,b,c,e),fill='#c6c8b9',width=5)
for x,y,name in [(70,70,'NW'),(385,70,'NE'),(100,420,'SW'),(395,425,'SE')]:d.text((x,y),name,fill='white')
buf=io.BytesIO(); im.save(buf,format='PNG'); data='data:image/png;base64,'+base64.b64encode(buf.getvalue()).decode()
proc=subprocess.Popen([str(root/'dist/MenuForgeEditor-linux'),'--serve-only','--browser',os.environ.get('MENUFORGE_BROWSER','/usr/bin/chromium')],stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True)
try:
 url=proc.stdout.readline().strip();assert url.startswith('http://127.0.0.1:'),url
 with sync_playwright() as p:
  browser=p.chromium.launch(executable_path=os.environ.get('MENUFORGE_BROWSER','/usr/bin/chromium'),args=['--no-sandbox'])
  page=browser.new_page(viewport={'width':1650,'height':1050});page.set_default_timeout(5000)
  errors=[];page.on('pageerror',lambda e:errors.append(str(e)));page.on('dialog',lambda d:d.accept())
  w=root/"desktop/web"
  html=re.sub(r'<script src="([\w.]+)"></script>',lambda m:'<script>'+(w/m[1]).read_text().replace("</script>","<\\/script>")+'</script>',(w/"index.html").read_text())
  page.set_content(html);page.evaluate('setPage(34)')
  initial=page.evaluate('JSON.stringify(q().entries)'); assert not page.evaluate('!!q().pause_map_widget')
  page.evaluate('art=>window.HUDI_MAP_PREVIEW=art',data)
  page.locator('#add-element').click()
  page.locator('#add-element-picker').get_by_text('Live map preview (SkyUI style)',exact=True).click()
  assert page.evaluate('q().pause_map_widget.enabled && q().pause_map_widget.blips')
  assert page.evaluate('JSON.stringify(q().entries)')==initial
  page.get_by_text('Make room on left',exact=True).click()
  assert page.evaluate('q().map_effects.viewport')
  page.get_by_text('Fit whole map',exact=True).click()
  assert not page.evaluate('q().map_effects.viewport')
  page.locator('#widget-fields .widget-grid label').filter(has_text='Width %').locator('input').fill('28')
  page.locator('#widget-fields .widget-grid label').filter(has_text='Width %').locator('input').press('Tab')
  page.wait_for_timeout(100)
  assert page.evaluate('q().map_effects.viewport && q().pause_map_widget.w===28')
  assert page.locator('[data-widget="pause_map_widget"] .map-frame').evaluate('(el)=>el.style.width==="100%" && el.style.height==="100%"')
  page.get_by_label('Color-key water',exact=True).check()
  page.locator('#widget-fields label').filter(has_text='Replace matched water color').locator('input[type=color]').fill('#223344')
  page.get_by_label('Water opacity %',exact=True).fill('35')
  page.get_by_label('Water opacity %',exact=True).press('Tab')
  page.get_by_text('All sides fade',exact=True).click()
  page.wait_for_timeout(150)
  assert page.evaluate('q().map_effects.viewport && q().map_effects.key_water && q().map_effects.water_alpha===35 && q().map_effects.replacement_color==="#223344" && q().map_effects.left===15 && q().map_effects.bottom===15')
  assert page.locator('[data-widget="pause_map_widget"] .map-frame').evaluate('(el)=>el.style.width==="100%"')
  assert page.locator('[data-widget="pause_map_widget"] .map-frame').evaluate('(el)=>getComputedStyle(el).maskImage.includes("gradient")')
  assert page.locator('[data-widget="pause_map_widget"] .map-frame img').count()==1
  assert page.locator('[data-widget="pause_map_widget"] .map-frame img').evaluate('(el)=>Math.abs(el.getBoundingClientRect().width/el.getBoundingClientRect().height-1)<.02')
  page.get_by_label('Show waypoint',exact=True).uncheck()
  page.wait_for_timeout(100);assert page.evaluate('!q().pause_map_widget.waypoint')
  page.get_by_text('Clean water speckles',exact=True).click()
  assert page.evaluate('q().map_effects.tolerance>=12')
  page.get_by_text('Strict water key',exact=True).click()
  assert page.evaluate('q().map_effects.tolerance===0')
  page.get_by_text('Clean water speckles',exact=True).click()
  # Compare editor cleanup with strict behavior on a tiny source fixture.
  assert page.evaluate('''()=>{const d=new ImageData(5,5);for(let i=0;i<25;i++)d.data.set([114,140,176,255],i*4);d.data.set([130,156,192,255],48);cleanReferenceWater(d,{key_water:true,tolerance:8});return d.data[51]===0}''')
  page.screenshot(path=str(root/'validation/current/editor-water-cleanup.png'))
  page.get_by_text('Copy map widget',exact=True).click()
  page.evaluate('setPage(41)')
  original=page.evaluate('JSON.stringify(q().entries)')
  page.get_by_role('button',name='Live map preview',exact=True).click()
  page.get_by_text('Replace map widget from clipboard',exact=True).click()
  assert page.evaluate('q().pause_map_widget.w===28 && q().map_effects.tolerance>=12 && q().map_effects.viewport')
  assert page.evaluate('JSON.stringify(q().entries)')==original
  page.evaluate('setPage(34)')
  page.get_by_role('button',name='Live map preview',exact=True).click()
  page.evaluate('window.HUDI_MAP_PREVIEW=null;render()')
  assert page.locator('[data-widget="pause_map_widget"] .map-frame').evaluate('(el)=>getComputedStyle(el).maskImage.includes("gradient") && el.style.width==="100%"')
  page.screenshot(path=str(root/'validation/current/editor-water-cleanup-placeholder.png'))
  page.get_by_text('Remove live map preview',exact=True).click()
  assert not page.evaluate('!!q().pause_map_widget')
  assert page.locator('[data-widget="pause_map_widget"]').count()==0
  assert not errors,errors
  print('PASS: new widgets use viewport by default, fit/resize switches to viewport, recolor, alpha, fades with reference and placeholder, marker toggles, copy/paste, cleanup, remove')
  browser.close()
finally:
 proc.terminate();proc.wait(timeout=10)
