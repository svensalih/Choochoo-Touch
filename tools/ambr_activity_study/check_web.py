"""Run with Playwright, a local Chromium executable and no network or speakers."""
import io
import json
import os
from pathlib import Path
import subprocess
import wave
from playwright.sync_api import sync_playwright

directory = Path(__file__).resolve().parent
html = (directory / "model.html").read_text()
catalog = json.loads(subprocess.check_output([str(directory / "run.sh"), "--catalog"]))

def check(page, width):
    problems = []
    page.on("pageerror", lambda e: problems.append(str(e)))
    page.on("request", lambda r: problems.append(r.url))
    page.set_default_timeout(5000)
    page.set_content(html)
    js, tap = page.evaluate, page.tap
    assert js("orders") == catalog
    assert js("buttons.length===6 && !locks && !build")
    if os.getenv("SHOT") and width in (320,390):
        page.screenshot(path=f"{os.environ['SHOT']}-{width}.png", full_page=True)
    assert js("document.documentElement.scrollWidth <= innerWidth")
    assert js("buttons.every(b=> b.offsetHeight>=48 && Array.from(b.children).every(x=>x.scrollWidth<=x.clientWidth+1))")
    assert js("orders.every(bank=>bank.every(list=>list.length===8 && list.every(x=>x.split('').sort().join('')==='01234567')))")
    assert js("""()=>{for(const bank of orders)for(const mode of bank)for(const order of mode){
      for(const mask of [0,17,95,255])for(const amount of [0,25,50,75,100])for(const grow of [true,false]){
        let a=pattern(order,amount,grow?0:4,grow,mask);
        if(pattern(order,amount,grow?4:0,grow,mask).n!==0)return false;
        if(a.n!==Math.min(7,8-mask.toString(2).split('1').length+1,amount*8/100))return false;
        for(const i of a.rest)if(mask>>i&1)return false;
      }
    }return true;}""")
    tap("#anchors")
    js("el('depth').value=75;el('depth').dispatchEvent(new Event('input'))")
    assert js("buttons.every(b=>b.textContent.endsWith('◆–––◆–––'))")
    tap("#build")
    assert js("el('active').textContent.startsWith('8 av')")
    js("el('time').value=0;el('time').dispatchEvent(new Event('input'))")
    assert js("el('active').textContent.startsWith('2 av')")
    tap("#choose summary")
    tap("#locks label:nth-child(2)")
    assert js("locks===19 && el('active').textContent.startsWith('3 av')")
    tap("#release")
    tap("#thin")
    tap("#guide")
    tap("#levels")
    assert js("!locks && !build && !varied")
    for mode in range(6):
        tap(f"#rows button:nth-child({mode+1})")
        tap("#turn")
        assert js("mode") == mode
    tap("#reset")
    clip=io.BytesIO()
    with wave.open(clip,'wb') as out:
        out.setparams((1,2,8000,0,'NONE',''))
        out.writeframes(b'\x01\x10'*800)
    def load(blob):
        page.set_input_files("#file",dict(name="check.wav",mimeType="audio/wav",buffer=blob))
    load(clip.getvalue())
    page.wait_for_function("!el('play').disabled")
    tap("#rows button:nth-child(6)")
    page.wait_for_function("voices.length===4 && mode===5")
    tap("#play")
    page.wait_for_function("voices.length===4")
    tap("#all")
    page.wait_for_function("voices.length===8")
    tap("#turn")
    assert js("voices.length===0")
    load(b'broken')
    page.wait_for_function("el('status').textContent.includes('Kunde inte')")
    assert js("!clip && el('play').disabled")
    load(bytes(2097153))
    assert js("!clip && el('status').textContent.includes('2 MB')")
    assert not problems, problems
    print(width, "px: six modes, masks, directions, own sample, stop, errors, offline OK")

with sync_playwright() as pw:
    with pw.chromium.launch(executable_path=os.getenv("CHROMIUM","/usr/bin/chromium"),
                            args=["--mute-audio","--disable-gpu"]) as browser:
        for w,h in [(320,640),(360,760),(390,844),(591,1280)]:
            with browser.new_context(offline=True,has_touch=True,viewport=dict(width=w,height=h)) as context:
                check(context.new_page(), w)
