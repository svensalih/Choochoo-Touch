"""Check the local model in Chromium with the C++ --catalog output."""
from pathlib import Path
import io
import os
import sys
import wave
from playwright.sync_api import sync_playwright

html = Path(__file__).with_name("model.html").read_text()
cases = [list(map(int, row.replace(",", " ").split())) for row in Path(sys.argv[1]).read_text().splitlines()]
assert len(cases) == 4096
with io.BytesIO() as raw:
    with wave.open(raw, "wb") as w:
        w.setparams((1, 2, 8000, 0, "NONE", "NONE"))
        w.writeframes(b"\x20\x01" * 800)
    data = raw.getvalue()

def check(page, width):
    issues = []
    page.on("pageerror", lambda e: issues.append(str(e)))
    page.on("request", lambda r: issues.append(r.url))
    page.set_default_timeout(5000)
    page.set_content(html)
    js, tap = page.evaluate, page.tap
    if width == 320:
        assert js("""rows=>rows.every(([code,seed,...rest])=>{
          const p=choose(Array.from({length:16},(_,i)=>(code>>>(2*i))&3),seed);
          return p.ranks.every((v,i)=>rest[i*3]===v && rest[i*3+1]===p.from[i]+1 && rest[i*3+2]===p.chosen[i]+1)
        })""", cases)
        print("Ranks, Repeat and Existing match the C++ study on 4096 patterns.")
    assert js("document.documentElement.scrollWidth<=innerWidth")
    assert js("steps.every(b=>b.offsetWidth>=48 && b.offsetHeight>=48)")
    assert js("steps.filter(b=>b.classList.contains('extra')).map(b=>b.innerText.slice(-1)).join('')") == "BCAB"
    if os.getenv("SHOT") and width in (320,390):
        page.screenshot(path=f"{os.environ['SHOT']}-{width}.png", full_page=True)
    tap("#grid button:nth-child(3)")
    assert js("$('hint').textContent.includes('B från 05') && steps[4].classList.contains('linked')")
    tap("#ghost")
    assert js("level(2)===100")
    tap("#mode button:nth-child(2)")
    assert js("steps.filter(b=>b.classList.contains('extra')).map(b=>b.innerText.slice(-1)).join('')") == "ABCA"
    tap("#mode button:first-child")
    assert js("!document.querySelector('#grid .extra') && $('amount').disabled")
    tap("#grid button:nth-child(2)")
    assert js("keys[1]===1")
    tap("#base")
    js("""()=>{ $('amount').value=12; $('amount').dispatchEvent(new Event('input')) }""")
    assert js("document.querySelectorAll('#grid .extra').length===12")
    tap("#play")
    page.wait_for_function("document.querySelector('#grid .cursor')!==null")
    tap("#play")
    assert js("!running && !voices.length")
    tap("#base")
    tap("#sounds summary")
    files = page.locator("input[type=file]")
    for i in range(3):
        files.nth(i).set_input_files({"name":f"test-{i}.wav","mimeType":"audio/wav","buffer":data})
        page.wait_for_function("loading===0")
    assert js("ready()")
    files.first.set_input_files({"name":"bad.wav","mimeType":"audio/wav","buffer":bytes(128)})
    page.wait_for_function("loading===0")
    assert js("ready() && $('status').textContent.includes('2 MB')")
    files.first.set_input_files({"name":"big.wav","mimeType":"audio/wav","buffer":bytes(2097153)})
    page.wait_for_function("loading===0")
    assert js("ready() && $('status').textContent.includes('2 MB')")
    tap("#play")
    page.wait_for_function("voices.length===8")
    assert js("voices.map(n=>clips.indexOf(n.buffer)).join('')==='12233112'")
    tap("#mode button:nth-child(2)")
    assert js("!running && !voices.length")
    tap("#play")
    page.wait_for_function("voices.length===8")
    assert js("voices.map(n=>clips.indexOf(n.buffer)).join('')==='11223311'")
    tap("#play")
    if width==390:
        tap("#base")
        tap("#move")
        page.wait_for_function("$('status').textContent.includes('Recovery')",timeout=5500)
        page.wait_for_function("!running",timeout=5000)
    assert js("document.documentElement.scrollWidth<=innerWidth")
    assert not issues, issues
    print(width, "OK")
with sync_playwright() as pw:
    with pw.chromium.launch(executable_path=os.getenv("CHROMIUM","/usr/bin/chromium"),
                            args=["--disable-gpu","--mute-audio"]) as b:
        for w in [320,360,390,591]:
            p=b.new_page(offline=True,has_touch=True,viewport={"width":w,"height":int(w*2.12)})
            check(p,w)
            p.close()
