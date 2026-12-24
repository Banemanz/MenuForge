"""Real Chromium editor import/paste test; synthetic art only."""
from pathlib import Path
import tempfile,re,os
from PIL import Image,ImageDraw
from playwright.sync_api import sync_playwright
root=Path(__file__).resolve().parents[1]
w=root/'desktop/web'
html=re.sub(r'<script src="([\w.]+)"></script>',lambda m:'<script>'+(w/m[1]).read_text().replace('</script>','<\\/script>')+'</script>',(w/'index.html').read_text())
with tempfile.TemporaryDirectory() as tmp:
 art=Path(tmp)/'authored.png';im=Image.new('RGBA',(512,512));d=ImageDraw.Draw(im)
 d.polygon([(16,24),(220,14),(240,185),(160,240),(30,195)],fill='#526c45');d.polygon([(290,15),(495,45),(484,250),(330,215),(265,100)],fill='#9a896e');d.polygon([(15,300),(180,264),(285,340),(240,495),(20,465)],fill='#58774a');d.polygon([(330,285),(490,270),(495,495),(310,480)],fill='#b2a48d')
 for a,b,c,e in [(30,90,460,430),(40,420,470,105),(105,15,108,495),(16,355,490,365)]:d.line((a,b,c,e),fill='#d5d7ce',width=4)
 im.save(art)
 with sync_playwright() as pw:
  browser=pw.chromium.launch(executable_path=os.environ.get('MENUFORGE_BROWSER','/usr/bin/chromium'),args=['--no-sandbox'])
  page=browser.new_page(viewport={'width':1600,'height':1000});page.set_default_timeout(6000);errors=[]
  page.on('pageerror',lambda e:errors.append(str(e)));page.on('dialog',lambda d:d.accept())
  page.set_content(html);page.evaluate('setPage(41)')
  page.get_by_role('button',name='Live map preview',exact=True).click()
  with page.expect_file_chooser() as f:page.get_by_text('Use custom map PNG in game',exact=True).click()
  f.value.set_files(str(art));page.wait_for_function('!!q().pause_map_widget.art')
  assert page.evaluate('q().pause_map_widget.art.startsWith("data:image/png;base64,")')
  assert page.locator('[data-widget="pause_map_widget"] img').evaluate('(el)=>el.src===q().pause_map_widget.art')
  assert page.evaluate('q().map_effects.viewport')
  page.screenshot(path=str(root/'validation/current/editor-custom-map.png'))
  page.get_by_text('Copy map widget',exact=True).click();page.get_by_text('Restore native map artwork',exact=True).click();assert not page.evaluate('!!q().pause_map_widget.art')
  page.get_by_text('Replace map widget from clipboard',exact=True).click();assert page.evaluate('!!q().pause_map_widget.art')
  # The browser classifier removes a one-pixel channel of shifted blue and preserves isolated blue.
  assert page.evaluate('''()=>{const d=new ImageData(16,8);for(let n=0;n<128;n++)d.data.set([65,120,49,255],n*4);d.data.set([114,140,176,255],4*(3*16+1));for(let x=2;x<12;x++)d.data.set([149,175,211,255],4*(3*16+x));d.data.set([149,175,211,255],4*(6*16+14));cleanReferenceWater(d,{key_water:true,tolerance:8});return d.data[4*(3*16+11)+3]===0&&d.data[4*(6*16+14)+3]===255}''')
  # Sample a uniform reference water color via the actual dialog/canvas.
  import base64,io
  ref=Image.new('RGB',(16,16),'#467e79');buf=io.BytesIO();ref.save(buf,format='PNG');data='data:image/png;base64,'+base64.b64encode(buf.getvalue()).decode()
  page.evaluate('art=>{window.HUDI_MAP_PREVIEW=art;render()}',data)
  page.get_by_text('Sample water from reference',exact=True).click();page.wait_for_function('document.querySelector("dialog canvas")?.width===16')
  page.locator('dialog canvas').click();assert page.evaluate('q().map_effects.water_color==="#467e79" && q().map_effects.key_water')
  assert not errors,errors
  print('PASS: actual PNG file chooser, authored alpha preview, copy/replace, restore and connected water classifier')
  browser.close()
