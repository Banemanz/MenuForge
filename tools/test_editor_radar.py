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
        if os.getenv("HOME_SCREEN"):
            page.locator("#stage").screenshot(path=os.getenv("HOME_SCREEN"))
        page.evaluate("setPage(5)")
        page.get_by_text("Map viewport", exact=True).first.click()
        panel = page.locator("#widget-fields")
        def change(label, value):
            field = panel.get_by_label(label, exact=True)
            field.fill(value)
            field.press("Tab")
        change("Radar sprite opacity %", "45")
        panel.get_by_text("Radar overrides by sprite ID", exact=True).click()
        panel.get_by_label("Radar sprite ID").select_option("41")
        panel.get_by_text("Add radar override", exact=True).click()
        change("Icon scale %", "165")
        png=BytesIO()
        Image.new("RGBA",(16,16),(99,170,250,127)).save(png,"PNG")
        panel.get_by_text("Configure map and preview",exact=True).click()
        dialog=page.locator("dialog[open]")
        dialog.get_by_label("Fullscreen",exact=False).check()
        dialog.get_by_label("GPS",exact=False).check()
        dialog.get_by_label("Radar px",exact=False).fill("4")
        dialog.get_by_label("Hide driving route").check()
        dialog.get_by_label("Dashed line").check()
        dialog.get_by_label("Zoom and distance").check()
        dialog.get_by_label("Width (px)").fill("6")
        for action in ["Player","Waypoint","Recenter","Rose"]:
            dialog.get_by_role("button",name=action,exact=True).click()
        assert dialog.locator("[data-route]").input_value()=="#ff87b6"
        canvas=dialog.locator("canvas")
        canvas.hover()
        page.mouse.wheel(0,-100)
        canvas.click(position={"x":400,"y":130})
        canvas.click(position={"x":310,"y":210},modifiers=["Shift"])
        dialog.get_by_text("Undo bend",exact=True).click()
        dialog.get_by_text("Street example",exact=True).click()
        page.wait_for_timeout(180)
        dialog.get_by_label("Hide driving route").uncheck()
        page.wait_for_timeout(100)
        if os.getenv("MAP_SCREEN"):
            dialog.screenshot(path=os.getenv("MAP_SCREEN"))
        dialog.get_by_label("Hide driving route").check()
        dialog.get_by_text("Apply map settings").click()
        assert page.evaluate("q().style.driving_width===4 && q().style.hide_driving && q().style.map_info && q().style.route_dash && q().style.route_width===6 && q().style.full_map && q().style.gps && q().map_widget.enabled")
        with page.expect_file_chooser() as pick:
            panel.get_by_text("Import world PNG",exact=True).click()
        pick.value.set_files({"name":"world.png","mimeType":"image/png","buffer":png.getvalue()})
        panel.get_by_text("Restore native terrain",exact=True).wait_for()
        assert page.evaluate("q().style.main_art.startsWith('data:image/png;base64,')")
        panel.get_by_text("Restore native terrain",exact=True).click()
        assert not page.evaluate("q().style.main_art")
        panel.locator("fieldset input[type=file]").set_input_files({"name":"icon.png","mimeType":"image/png","buffer":png.getvalue()})
        panel.get_by_text("Restore native sprite",exact=True).wait_for()
        assert page.evaluate("q().style.map_radar_art['41'].startsWith('data:image/png;base64,')")
        panel.get_by_text("Legend panel", exact=True).click()
        panel.get_by_text("Customize legend icons", exact=True).click()
        panel.locator("label").filter(has_text="Icon opacity %").last.locator("input").fill("65")
        page.keyboard.press("Tab")
        change("Whole legend scale %", "140")
        assert page.evaluate("q().style.map_legend_scale") == 140
        change("Hide legend IDs (1–63)", "8, 41")
        style = page.evaluate("q().style")
        assert style["map_radar_icons"]["41"] == {"scale":165,"opacity":45,"tint":"#ffffff"},style
        assert style["map_legend_icon"]["opacity"] == 65
        assert style["map_legend_hidden"] == [8,41]
        change("Hide legend IDs (1–63)", "8, 8")
        assert page.evaluate("q().style.map_legend_hidden") == [8,41]
        page.screenshot(path=os.getenv("MENUFORGE_RADAR_SCREEN", "/tmp/radar.png"))
        panel.get_by_text("Reset map appearance", exact=True).click()
        assert not page.evaluate("q().style?.map_radar_art || q().style?.map_legend_scale || q().style?.map_radar_icons || q().style?.map_legend_hidden || q().style?.map_legend_icon")
        page.evaluate("setPage(1)")
        page.locator("#scene-tools summary").click()
        page.locator("#scene-settings select").select_option("horizontal")
        page.locator("#art-panel summary").click()
        page.locator("#art-tools").get_by_text("+ panel",exact=True).click()
        page.get_by_label("Move with background",exact=True).check()
        assert page.locator("#stage > .art[data-motion]").count() == 1
        page.locator("#art-panel summary").click()
        page.wait_for_selector("#stage .motion-plane .art[data-motion]")
        assert page.locator("#stage .motion-plane .entry").count()==0
        assert page.evaluate("document.querySelector('#stage .motion-plane').getAnimations().length") == 1
        page.locator("#art-panel summary").click()
        page.get_by_text("Animate independently",exact=True).click()
        duration=page.get_by_label("Loop duration (ms)",exact=True)
        duration.fill("1600")
        duration.press("Tab")
        page.locator("#art-tools").get_by_text("Duplicate",exact=True).click()
        page.get_by_text("Edit keyframes",exact=True).click()
        dialog.get_by_text("Insert key",exact=True).click()
        dialog.get_by_label("Time %").nth(1).fill("60")
        dialog.get_by_text("Apply timeline",exact=True).click()
        assert "increase" in dialog.locator('[role=alert]').inner_text()
        dialog.get_by_label("Time %").nth(1).fill("17")
        dialog.get_by_text("Apply timeline",exact=True).click()
        duration.fill("2700")
        duration.press("Tab")
        page.locator("#art-panel summary").click()
        page.wait_for_selector("#stage > .art:nth-of-type(n)")
        assert page.evaluate("[...document.querySelectorAll('#stage > .art')].flatMap(el=>el.getAnimations().map(a=>a.effect.getTiming().duration))") == [1600,2700]
        assert page.evaluate("[...document.querySelectorAll('#stage > .art')].some(el=>el.getAnimations().some(a=>a.effect.getKeyframes().some(f=>f.offset===0.17)))")
        page.locator("#art-panel summary").click()
        page.get_by_label("Play while",exact=True).select_option(index=2)
        page.locator("#art-panel summary").click()
        target=page.locator("#stage > .art[data-trigger]")
        target.wait_for(state="attached")
        entry=page.locator("#stage .entry").first
        assert target.is_hidden()
        entry.hover()
        page.mouse.down()
        assert target.is_visible()
        page.mouse.up()
        assert target.is_hidden()
        page.locator("#art-panel summary").click()
        tools=page.locator("#art-tools")
        tools.get_by_text("+ panel",exact=True).click()
        tools.get_by_text("Animate independently",exact=True).click()
        tools.get_by_label("Parent widget").select_option(index=1)
        tools.get_by_label("Bind to").select_option("6")
        tools.get_by_label("Response",exact=True).select_option("4")
        tools.get_by_label("Play once per activation").check()
        assert page.evaluate("q().layers.at(-1).animation.parent>0 && q().layers.at(-1).animation.once")
        tools.get_by_text("Preview widgets",exact=True).click()
        page.locator("#stage .motion-group").first.wait_for(state="attached")
        assert page.evaluate("document.querySelector('#stage .motion-group .art').style.clipPath.includes('25%')")
        page.locator("#art-panel summary").click()
        tools.get_by_text("+ Vital signs",exact=True).click()
        assert page.evaluate("hierarchyOK(q().layers) && q().layers.at(-2).animation.source===11 && q().layers.at(-1).animation.source===12")
        tools.get_by_text("Preview widgets",exact=True).click()
        page.wait_for_function("document.querySelectorAll('#stage .motion-group').length>=3")
        assert not errors,errors
        browser.close()
        print("PASS: embedded editor radar, legend, map import and preview, keyframes, timings and native-slot press preview")
finally:
    proc.terminate()
    proc.wait(timeout=10)
