"""Optional integration suite: Chromium + portable C++ loader. Run directly."""
import sys,subprocess,tempfile,shutil,json
from pathlib import Path
from PIL import Image
from playwright.sync_api import sync_playwright
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
from render_theme import bake
from theme import compile_theme
from roundtrip import load_folder

def main():
 with tempfile.TemporaryDirectory() as td:
  d=Path(td);raw=(ROOT/'extracted/menu_table.bin').read_bytes();theme=ROOT/'example-theme'
  assert len(bake(theme,d/'rendered',640,360,list(range(44)),previews=True))==44
  exe=d/'surface-test';subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-fsanitize=undefined',str(ROOT/'renderer/test_txd.cpp'),'-o',str(exe)],check=True)
  for i in range(44):
   p=d/'rendered'/f'{i:02}';pixels=subprocess.check_output([str(exe),str(p),str(i)]);assert pixels==Image.open(d/'rendered'/'previews'/f'{i:02}.png').convert('RGBA').tobytes('raw','BGRA')
  p=ROOT/'editor';html=(p/'index.html').read_text();html=html.replace('<script src="data.js"></script>','<script>'+(p/'data.js').read_text()+'</script>').replace('<script src="editor.js"></script>','<script>'+(p/'editor.js').read_text()+'</script>')
  with sync_playwright() as pw:
   b=pw.chromium.launch(executable_path=shutil.which('chromium') or None);page=b.new_page(viewport={'width':1440,'height':900});errors=[];page.on('pageerror',lambda e:errors.append(str(e)));page.set_content(html);assert page.locator('#pages button').count()==44;assert page.locator('#stage .entry').count()==3
   if '--screenshots' in sys.argv:page.screenshot(path=str(ROOT/'previews/editor.png'))
   page.locator('#props input').first.fill('Begin Journey');page.locator('#props input').first.press('Tab');assert page.locator('#stage .entry').first.inner_text()=='Begin Journey'
   with page.expect_download() as dl:page.locator('#export').click()
   dl.value.save_as(str(d/'theme.json'));t=json.loads((d/'theme.json').read_text());assert t['pages']['34']['entries']['0']['label']=='Begin Journey';compile_theme(t,d/'edited',raw);assert load_folder(d/'edited',raw,True)==(raw,169)
   page.locator('#undo').click();assert page.locator('#stage .entry').first.inner_text()=='Start Game';page.locator('#pages button').nth(41).click();assert page.locator('#stage .entry').count()==7;assert not errors,errors;b.close()
 print('44 exact pixel comparisons + corrupt data, native hit tests, editor navigation, edit, undo and exported theme import passed')
if __name__=='__main__':main()
