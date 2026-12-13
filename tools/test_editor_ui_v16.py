from pathlib import Path
from playwright.sync_api import sync_playwright
from PIL import Image
import io,re
r=Path(__file__).resolve().parents[1]; w=r/'desktop/web'; html=re.sub(r'<script src="([\w.]+)"></script>',lambda m:'<script>'+ (w/m[1]).read_text().replace('</script>','<\\/script>')+'</script>',(w/'index.html').read_text())
with sync_playwright() as p:
 br=p.chromium.launch(executable_path='/usr/bin/chromium',args=['--no-sandbox']); page=br.new_page(viewport={'width':1600,'height':1000});errors=[];page.on('pageerror',lambda e:errors.append(str(e)));page.set_content(html);page.locator('#pages button').nth(2).click();assert page.locator('.brief-block').count()==4
 page.locator('#text-page-props label').filter(has_text='Message font').locator('select').first.select_option('serif');assert page.evaluate('q().brief_blocks[0].font')=='serif'
 page.locator('#text-page-props label').filter(has_text='Message alignment').locator('select').first.select_option('center');assert page.evaluate('q().brief_blocks[0].align')=='center'
 page.locator('#text-page-props label').filter(has_text='Override current message').locator('input').first.fill('Live message replacement');page.locator('#text-page-props label').filter(has_text='Override current message').locator('input').first.press('Tab');assert page.evaluate('q().brief_blocks[0].text')=='Live message replacement'
 page.locator('#text-page-props button').filter(has_text='Message 2').click();buf=io.BytesIO();Image.new('RGBA',(128,64),(160,60,40,255)).save(buf,'PNG');page.locator('#text-page-props input[data-image-field="image"]').set_input_files({'name':'block.png','mimeType':'image/png','buffer':buf.getvalue()});page.wait_for_function('q().brief_blocks[1].image.startsWith("data:image/png")');assert page.locator('.brief-block img').count()==1
 page.screenshot(path=str(r/'previews/v16-editor-brief.png'))
 for pid,count in [(0,2),(5,2),(38,4)]:
  page.locator('#pages button').nth(pid).click();assert page.evaluate('q().content_roles.length')==count
  d=page.locator('#text-page-props details').filter(has_text='Native content text roles').first;d.locator('details').first.locator('summary').click();d.locator('details').first.locator('select').first.select_option('mono');assert page.evaluate('q().content_roles[0].font')=='mono'
 assert not errors,errors;br.close();print('Four brief blocks, font, alignment, text/image substitution and three page role editors passed')
