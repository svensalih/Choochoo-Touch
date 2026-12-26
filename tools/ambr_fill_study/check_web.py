"""Run from the repository with the generated --catalog JSON as the argument."""
import io
import json
import os
from pathlib import Path
import sys
import wave
from playwright.sync_api import sync_playwright

html = Path(__file__).with_name("model.html").read_text()
catalog = json.loads(Path(sys.argv[1]).read_text())
assert len(catalog) == 65536
with io.BytesIO() as sound:
    with wave.open(sound, "wb") as w:
        w.setparams((1, 2, 8000, 0, "NONE", "NONE"))
        w.writeframes(b"\x80\x01" * 800)
    data = sound.getvalue()


def check(page, width):
    issues = []
    page.on("pageerror", lambda e: issues.append(str(e)))
    page.on("request", lambda r: issues.append(r.url))
    page.set_default_timeout(5000)
    page.set_content(html)
    js, tap = page.evaluate, page.tap
    if width == 320:
        assert js("""ref=>ref.every((v,i)=>order(i).map(x=>x.toString(16)).join('')===v)""", catalog)
        print("All 65,536 browser patterns agree with the C++ study")
    assert js("steps.length===16 && ranks[2]===1 && ranks[10]===2")
    assert js("ranks.map((v,i)=>v?level(i):0).filter(Boolean)") == [38,43,41,42,41,22,25,33,26,41,20,36]
    assert js("document.querySelectorAll('#grid .extra').length===4")
    assert js("steps.every(b=>b.offsetWidth>=48 && b.offsetHeight>=48)")
    if os.getenv("SHOT") and width in (320,390):
        page.screenshot(path=f"{os.environ['SHOT']}-{width}.png", full_page=True)
    tap("#mode button:first-child")
    assert js("!mode && !document.querySelector('#grid .extra')")
    tap("#mode button:nth-child(2)")
    assert js("level(2)===100 && $('levels').hidden")
    tap("#grid button:first-child")
    assert js("!own(0) && ranks.slice(0,4).every(n=>!n)")
    tap("#mode button:last-child")
    tap("#levels summary")
    js("$('lo').value=80; $('lo').oninput()")
    assert js("level(5)===80 && +$('hi').value===80")
    js("$('hi').value=10; $('hi').oninput()")
    assert js("level(7)===10 && +$('lo').value===10")
    assert js("document.documentElement.scrollWidth <= innerWidth")
    tap("#base")
    js("$('amount').value=12; $('amount').oninput()")
    assert js("goal===12 && $('count').textContent==='4 → 16'")
    js("pattern=0;refresh()")
    assert js("$('amount').disabled && $('play').disabled")
    js("pattern=65535;refresh()")
    assert js("!available && $('move').disabled")
    tap("#base")
    tap("#move")
    page.wait_for_selector(".cursor")
    tap("#play")
    assert js("!running && !document.querySelector('.cursor')")

    def load(b):
        page.set_input_files("#file", {"name":"study.wav","mimeType":"audio/wav","buffer":b})
        page.wait_for_function("!loading")

    load(data)
    assert js("clip.duration===.1")
    tap("#play")
    page.wait_for_selector(".cursor")
    assert js("voices.length===8")
    tap("#play")
    assert js("!running && !voices.length")
    tap("#move")
    page.wait_for_selector(".cursor")
    if width == 390:
        page.wait_for_function("$('status').textContent.includes('Recovery')")
        page.wait_for_function("!running")
    else:
        tap("#base")
    assert js("!running && !voices.length")
    load(b"empty")
    assert js("!clip && $('status').textContent.includes('WAV')")
    load(bytes(2097153))
    assert js("!clip && $('status').textContent.includes('2 MB')")
    assert not issues, issues
    print(width, "px: touch, ranges, input, start, stop, errors, offline OK")


with sync_playwright() as pw:
    with pw.chromium.launch(executable_path=os.getenv("CHROMIUM","/usr/bin/chromium"),
                            args=["--mute-audio","--disable-gpu"]) as browser:
        for w,h in [(320,640),(360,760),(390,844),(591,1280)]:
            with browser.new_context(offline=True,has_touch=True,viewport=dict(width=w,height=h)) as context:
                check(context.new_page(), w)
