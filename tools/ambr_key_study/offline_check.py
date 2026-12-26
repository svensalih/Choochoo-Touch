"""Optional offline study check. Needs Python Playwright, Node and local Chromium."""
import os
import shutil
import subprocess
from pathlib import Path
from playwright.sync_api import sync_playwright

base = Path(__file__).resolve().parent
def signal(bits, ch):
    cmd = f"process.stdout.write(require('./probe.cjs').fixture({bits},{ch}))"
    return dict(name="test.wav", mimeType="audio/wav",
                buffer=subprocess.check_output(["node", "-e", cmd], cwd=base))

with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which("chromium"), headless=True,
        args=["--disable-application-cache","--disable-dev-shm-usage","--disable-gpu",
              "--disable-background-networking", "--disk-cache-size=1","--disable-extensions"])
    ctx=browser.new_context(offline=True, has_touch=True, is_mobile=True,
                            viewport={"width":360,"height":780})
    page=ctx.new_page()
    page.set_default_timeout(12000)
    unwanted=[]
    page.on('pageerror', lambda e: unwanted.append(str(e)))
    page.on("request", lambda r: None if r.url.startswith("file:") else unwanted.append(r.url))
    page.set_content((base/"model.html").read_text(encoding="utf-8"))
    def check(label):
        page.wait_for_function("s=>document.querySelector('#state').textContent===s && !document.querySelector('#result').hidden",arg=label)
    def width_ok():
        return page.evaluate("document.documentElement.scrollWidth<=window.innerWidth")
    for bits, ch in [(16,1),(24,2)]:
        page.set_input_files("#file",signal(bits,ch))
        check("Osäkert tonartsförslag")
        assert page.locator('#keys button').all_text_contents()[:2]==['F Major','D Minor']
        page.get_by_text("D Minor",exact=True).tap()
        assert page.inner_text('#notes').split()==['D','E','F','G','A','A#','C']
        for w in [320,360,412,591]:
            page.set_viewport_size({"width":w,"height":750})
            assert width_ok()
        if 'STUDY_SCREEN' in os.environ:
            page.set_viewport_size({"width":360,"height":820})
            page.screenshot(path=os.environ['STUDY_SCREEN'],full_page=True)
        page.fill('#end','1.2'); page.tap('#analyze'); check('För kort utsnitt')
        assert page.locator('#keys button').count()==0
        page.fill('#start','3');page.tap('#analyze')
        assert 'Kontrollera' in page.inner_text('#status')
        page.fill('#start','0');page.fill('#end','4')
        page.evaluate("document.querySelector('#analyze').click();document.querySelector('#clear').click()")
        page.wait_for_timeout(200)
        assert page.is_hidden('#result') and page.is_hidden('#cut')
    page.set_input_files('#file',dict(name='bad.wav',mimeType='audio/wav',buffer=b'badfile'))
    page.wait_for_function("document.querySelector('#status').textContent.includes('Ofullständig')")
    assert page.is_hidden('#result') and not unwanted, unwanted
    print("Offline Chromium OK: 16/24-bit, anti-phase stereo, change key, bounds, abort, invalid file, 320-591 px, no external requests")
    browser.close()
