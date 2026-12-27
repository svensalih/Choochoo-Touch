"""Check the local model in Chromium with the C++ --catalog output."""
from pathlib import Path
import io
import os
import sys
import wave
from playwright.sync_api import sync_playwright

html = Path(__file__).with_name("model.html").read_text()
cases = [row.split() for row in Path(sys.argv[1]).read_text().splitlines()]
assert len(cases) == 12800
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
    if width==320:
        assert js("""cases=>cases.every(([n,k,ret,w,code])=>{
          const notes=getKeys(+n),origin=choose(notes);
          return [2,6,10,14].map((i,j)=>letter(lookup(+n,+k,+ret,+w,j,notes[origin.chosen[i]]))).join('')===code
        })""",cases)
        print("12,800 configurations match C++.")
    assert js("document.documentElement.scrollWidth<=innerWidth")
    assert js("steps.every(b=>b.offsetWidth>=48 && b.offsetHeight>=48)")
    assert js("steps[2].innerText.includes('B') && bar===5")
    assert js("$('frequency').textContent.includes('1 av 3')")
    tap("#next")
    assert js("bar===7 && steps[2].classList.contains('changed') && steps[2].innerText.includes('C')")
    if os.getenv("SHOT") and width in (320,390):
        page.screenshot(path=f"{os.environ['SHOT']}-{width}.png", full_page=True)
    tap("#grid button:nth-child(3)")
    assert js("$('hint').textContent.includes('första ljud B')")
    tap("#still")
    assert js("steps[2].innerText.includes('B') && $('controls').hidden")
    tap("#moving")
    tap("#freeze")
    assert js("held && $('next').disabled")
    tap("#freeze")
    tap("#prev")
    assert js("bar===5")
    tap("#play")
    page.wait_for_function("document.querySelector('.cursor')!==null")
    tap("#play")
    assert js("!running && !voices.length")
    page.select_option("#types","1")
    assert js("$('controls').hidden && $('hint').textContent.includes('Bara ett')")
    page.select_option("#types","2")
    assert js("$('returnwrap').offsetHeight===0")
    page.select_option("#types","3")
    page.select_option("#hits","2")
    page.select_option("#bars","1")
    page.select_option("#back","25")
    tap("#next")
    assert js("bar===6 && steps.filter(b=>b.classList.contains('changed')).length===2")
    page.select_option("#hits","1")
    page.select_option("#bars","2")
    page.select_option("#back","50")
    tap("#ghost")
    assert js("ghost")
    tap("#sounds summary")
    files=page.locator("input[type=file]")
    for i in range(4):
        files.nth(i).set_input_files({"name":f"test-{i}.wav","mimeType":"audio/wav","buffer":data})
        page.wait_for_function("loading===0")
    assert js("ready()")
    for size in (128,2097153):
        files.first.set_input_files({"name":"bad.wav","mimeType":"audio/wav","buffer":bytes(size)})
        page.wait_for_function("loading===0")
        assert js("ready() && $('status').textContent.includes('2 MB')")
    tap("#play")
    page.wait_for_function("voices.length===64")
    assert js("voices.slice(0,8).map(n=>clips.indexOf(n.buffer)).join('')==='12233112'")
    assert js("voices.slice(16,24).map(n=>clips.indexOf(n.buffer)).join('')==='13233112'")
    if width==390:
        page.wait_for_function("bar===7",timeout=9000)
    tap("#freeze")
    page.wait_for_function("held && voices.length===64")
    assert js("voices.every((v,i)=>v.buffer===voices[i%8].buffer)")
    tap("#play")
    tap("#freeze")
    assert js("document.documentElement.scrollWidth<=innerWidth")
    assert not issues, issues
    print(width,"OK")

with sync_playwright() as pw:
    with pw.chromium.launch(executable_path=os.getenv("CHROMIUM","/usr/bin/chromium"),args=["--disable-gpu","--mute-audio"]) as b:
        for w in [320,360,390,591]:
            p=b.new_page(offline=True,has_touch=True,viewport={"width":w,"height":int(w*2.12)})
            check(p,w)
            p.close()
