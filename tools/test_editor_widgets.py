"""Exercise the real embedded page-05 inspector with Chromium."""
from pathlib import Path
import os
from io import BytesIO
from PIL import Image
import subprocess
from playwright.sync_api import sync_playwright

root = Path(__file__).resolve().parents[1]
chrome = os.getenv("MENUFORGE_BROWSER", "/usr/bin/chromium")
proc = subprocess.Popen([root / "dist/MenuForgeEditor-linux", "--serve-only", "--browser", chrome],
                        stdout=subprocess.PIPE, text=True)
try:
    url = proc.stdout.readline().strip()
    assert url.startswith("http://127.0.0.1:")
    with sync_playwright() as p:
        browser = p.chromium.launch(executable_path=chrome, args=["--no-sandbox"])
        page = browser.new_page(viewport={"width": 1600, "height": 960})
        page.set_default_timeout(4000)
        errors = []
        page.on("pageerror", lambda e: errors.append(str(e)))
        page.goto(url)
        page.locator("#edit-art").click()
        tools=page.locator("#art-tools")
        tools.get_by_text("+ Vital signs",exact=True).click()
        assert page.evaluate("hierarchyOK(q().layers)")
        old=page.evaluate("q().layers.slice(-3).map(l=>l.x)")
        box=page.locator("#stage .art-box").last
        box.scroll_into_view_if_needed()
        r=box.bounding_box()
        x,y=r["x"]+r["width"]/2,r["y"]+r["height"]/2
        page.mouse.move(x,y)
        page.mouse.down()
        page.mouse.move(x-25,y+5,steps=4)
        page.mouse.up()
        new=page.evaluate("q().layers.slice(-3).map(l=>l.x)")
        assert new[0]<old[0] and all(abs(new[i]-old[i]-new[0]+old[0])<.02 for i in range(3)),(old,new)
        page.locator("#layer-list").select_option(index=len(page.locator("#layer-list option").all())-2)
        assert tools.get_by_label("Bind to").input_value()=="11"
        tools.get_by_label("Response").select_option("5")
        tools.locator("input[type=range]").last.evaluate("(s)=>{s.value=42;s.dispatchEvent(new Event('input'))}")
        tools.get_by_text("Preview widgets",exact=True).click()
        page.wait_for_function("document.querySelectorAll('#stage .motion-group').length===2")
        assert page.evaluate("Array.from(document.querySelectorAll('#stage .motion-group .art')).some(el=>el.style.clipPath.startsWith('inset(58%'))")
        if os.getenv("WIDGET_SCREEN"):
            page.locator("#stage").screenshot(path=os.getenv("WIDGET_SCREEN"))
        page.locator("#edit-art").click()
        page.locator("#layer-list").select_option(index=len(page.locator("#layer-list option").all())-2)
        tools.get_by_label("Click action").select_option("2")
        tools.get_by_label("Response").select_option("8")
        assert page.evaluate("q().layers.at(-2).animation.click_slot===2")
        tools.get_by_text("Preview widgets",exact=True).click()
        page.locator("#stage .bound-number").filter(has_text="42%").wait_for()
        page.locator("#edit-art").click()
        page.locator("#layer-list").select_option(index=len(page.locator("#layer-list option").all())-2)
        tools.get_by_label("Response").select_option("9")
        tools.get_by_text("Preview widgets",exact=True).click()
        page.locator("#stage .bound-number").filter(has_text="10:04").wait_for()
        page.locator("#edit-art").click()
        page.locator("#layer-list").select_option(index=len(page.locator("#layer-list option").all())-2)
        field=tools.get_by_label("Text template")
        field.fill("{bogus}")
        assert not field.evaluate("x=>x.checkValidity()")
        field.fill("CJ · {health}%  ")
        field.press("End")
        tools.get_by_label("Insert live value").select_option("page")
        assert field.input_value()=="CJ · {health}%  {page}"
        field.fill("a\nb\nc\nd\ne")
        assert not field.evaluate("x=>x.checkValidity()")
        field.fill("CJ · {health}%\nPage {page}")
        field.evaluate("(el)=>el.setSelectionRange(5,14)")
        tools.locator(".caption-toolbar").get_by_text("Accent",exact=True).click()
        assert "{accent}{health}%{reset}" in field.input_value()
        field.fill("{italic}{dim}{health}{reset}")
        assert tools.locator(".caption-editor output span span").first.evaluate("e=>e.style.fontStyle==='italic' && !!e.style.filter")
        field.fill("CJ · {accent}{italic}{health}%{reset}\nPage {dim}{page}")
        tools.get_by_label("Focus order · keyboard / controller").select_option("13")
        assert page.evaluate("q().layers.at(-2).animation.focus_order===13")
        tools.get_by_label("Focus order · keyboard / controller").select_option("2")
        assert page.evaluate("q().layers.at(-2).animation.focus_order===2")
        tools.get_by_label("Text alignment",exact=True).select_option("right")
        tools.locator(".caption-style input[type=color]").first.fill("#8ee3c8")
        tools.locator(".caption-style input[type=color]").last.fill("#ffc464")
        assert page.evaluate("q().layers.at(-2).animation.caption_accent==='#ffc464'")
        assert page.evaluate("q().layers.at(-2).animation.caption_color==='#8ee3c8'")
        assert page.evaluate("q().layers.at(-2).animation.caption_align==='right'")
        if os.getenv("TEMPLATE_SCREEN"):
            card=tools.locator(".caption-editor")
            card.evaluate("el=>el.scrollIntoView({block:'center'})")
            card.screenshot(path=os.getenv("TEMPLATE_SCREEN"))
        tools.get_by_text("Preview widgets",exact=True).click()
        page.locator("#stage .bound-number").filter(has_text="CJ · 42% Page 34").wait_for()
        page.locator("#edit-art").click()
        page.locator("#layer-list").select_option(index=len(page.locator("#layer-list option").all())-3)
        tools.get_by_text("Delete",exact=True).click()
        assert page.evaluate("q().layers.slice(-2).every(l=>!l.animation.parent)")
        tools.get_by_text("+ Live label",exact=True).click()
        assert tools.get_by_label("Text template").input_value()=="HP {health}%   {clock}"
        tools.get_by_text("Preview widgets",exact=True).click()
        page.locator("#stage .bound-number").filter(has_text="HP 42% 17:59").wait_for()
        assert not errors,errors
        print("PASS group drag, simulated health, preview, parent deletion and child detachment")
        browser.close()
finally:
    proc.terminate()
    proc.wait(timeout=10)
