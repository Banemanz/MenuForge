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
        page.keyboard.press("Control+k")
        page.locator("#command-input").fill("FEP_OPT")
        page.locator("#command-list").get_by_text("34 / Slot 1",exact=False).click()
        assert page.evaluate("pid===34 && slot===1 && pages[pid].entries[slot].gxt_key==='FEP_OPT'")
        page.keyboard.press("Control+k")
        page.locator("#command-input").fill("05 ")
        page.keyboard.press("Enter")
        assert page.evaluate("pid===5")
        page.locator("#focus-canvas").click()
        assert page.locator("main>aside").first.is_hidden()
        page.keyboard.press("Escape")
        assert page.locator("main>aside").first.is_visible()
        page.evaluate("setPage(1)")
        stage=page.locator("#stage")
        entry=stage.locator(".entry").first
        menu=page.locator("#actions")
        entry.click(button="right")
        assert menu.is_visible() and not menu.get_by_text("Delete layer").count()
        assert page.evaluate("history.length===0")
        page.keyboard.press("End")
        page.keyboard.press("Escape")
        assert not menu.is_visible()
        stage.focus()
        page.keyboard.press("Shift+F10")
        assert menu.is_visible()
        menu.get_by_text("Copy colors and size").click()
        entry.click()
        assert page.evaluate("history.length===0")
        page.locator("#art-panel summary").click()
        page.locator("#art-tools").get_by_text("+ panel",exact=True).click()
        n=page.evaluate("q().layers.length")
        stage.locator(".art-box").click(button="right")
        menu.get_by_text("Duplicate").click()
        assert page.evaluate("q().layers.length")==n+1
        page.locator("#undo").click()
        assert page.evaluate("q().layers.length")==n
        page.evaluate("setPage(5)")
        page.locator("#stage [data-widget=map_widget]").click(button="right")
        menu.get_by_text("Configure map and preview").click()
        page.locator("dialog[open]").get_by_text("Cancel").click()
        assert not errors,errors
        print("PASS canvas actions, keyboard, click history, native protections, layer duplicate/undo, widget menu",flush=True)
        import tempfile
        with tempfile.TemporaryDirectory() as tmp:
            page.locator("#export-workspace").click()
            page.locator("#resolution").select_option("640x360")
            page.locator("#path-value").fill(tmp)
            page.locator("#path-confirm").click()
            job=page.locator("#job")
            job.wait_for()
            assert page.locator("#export-workspace").is_disabled()
            job.locator("progress[value]").wait_for(timeout=30000)
            job.wait_for(state="hidden",timeout=180000)
            print(page.locator("#status").inner_text(),flush=True)
            page.get_by_text("Done",exact=True).click()
            page.on("dialog",lambda d:d.accept())
            page.keyboard.press("Control+s")
            job.wait_for()
            job.locator("progress[value]").wait_for(timeout=30000)
            assert page.locator("#save-workspace").is_disabled()
            job.locator('progress[value]:not([value="0"])').wait_for(timeout=30000)
            if os.getenv("JOB_SCREEN"):
                page.screenshot(path=os.getenv("JOB_SCREEN"))
            job.wait_for(state="hidden",timeout=180000)
            assert page.locator("#status").inner_text().startswith("Saved.")
            assert page.locator("#save-workspace").is_enabled()
            assert len(list(Path(tmp).glob("*/manifest.json")))==2
            page.locator("#export-workspace").click()
            page.locator("#path-value").fill(tmp)
            page.locator("#path-confirm").click()
            job.wait_for(state="hidden",timeout=30000)
            assert page.locator("#save-workspace").is_enabled() and "Error" in page.locator("#status").inner_text()
            assert not errors,errors
            print("PASS 44-page export, Ctrl+S, backup, busy state, progress and error recovery")
        browser.close()
finally:
    proc.terminate()
    proc.wait(timeout=10)
