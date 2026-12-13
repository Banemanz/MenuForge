from pathlib import Path
from playwright.sync_api import sync_playwright
from PIL import Image, ImageDraw
import io,re,os,json
r=Path(__file__).resolve().parents[1]; w=r/'desktop/web'; html=re.sub(r'<script src="([\w.]+)"></script>',lambda m:'<script>'+ (w/m[1]).read_text().replace('</script>','<\\/script>')+'</script>',(w/'index.html').read_text())
with sync_playwright() as p:
 br=p.chromium.launch(executable_path='/usr/bin/chromium',args=['--no-sandbox']); page=br.new_page(viewport={'width':1600,'height':1000});errors=[];page.on('pageerror',lambda e:errors.append(str(e)));page.set_content(html)
 stock=os.environ.get('HUDIMIZER_STOCK_THEME')
 if stock:
  t=json.loads(Path(stock).read_text());page.evaluate('(t)=>{if(!valid(t))throw Error("invalid stock theme in editor");theme=t;setPage(41)}',t);page.wait_for_function('document.querySelectorAll("#stage .entry canvas").length===7');assert page.evaluate('q().entries["1"].style.no_fill');page.screenshot(path=str(r/'previews/v19-stock-fixture.png'))
 page.locator('#pages button').nth(3).click();buf=io.BytesIO();im=Image.new('RGBA',(48,48));draw=ImageDraw.Draw(im);draw.ellipse((2,2,45,45),fill=(255,180,50,255));draw.polygon([(17,12),(17,35),(35,24)],fill=(30,30,40,255));im.save(buf,'PNG')
 d=page.locator('#text-page-props details').filter(has_text='Individual radio station artwork').first;d.locator('select').select_option('2');d.locator('input[type=file]').set_input_files({'name':'radio.png','mimeType':'image/png','buffer':buf.getvalue()});page.wait_for_function('q().radio_icons?.["2"]?.startsWith("data:image/png")');assert page.evaluate('valid(theme)');page.screenshot(path=str(r/'previews/v19-radio-art.png'));d.get_by_role('button',name='Use text instead',exact=True).click();assert page.evaluate('!q().radio_icons["2"]');
 for slot,name in [('custom2','DejaVuSans.ttf'),('custom3','DejaVuSerif.ttf')]:
  f=Path('/usr/share/fonts/truetype/dejavu')/name
  if f.exists():
   page.locator('#font-slot').select_option(slot);page.locator('#font').set_input_files(str(f));page.wait_for_function('(k)=>!!q().font_files?.[k]',arg=slot)
 assert page.evaluate('valid(theme)');page.evaluate('showInstall("D:/Export/hudimizer")');assert page.get_by_role('dialog').get_by_text('Export complete — install your theme').is_visible();page.screenshot(path=str(r/'previews/v19-install.png'));page.get_by_role('button',name='Done',exact=True).click();assert not errors,errors;br.close();print('Stock font preview, independent font upload, radio artwork, and install dialog passed')
