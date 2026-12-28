"""Generate and validate the self-contained Groove study. Uses silent WAV buffers only."""
import sys
import io
from pathlib import Path
import subprocess
import wave
import fitz
from playwright.sync_api import sync_playwright

root = Path(__file__).resolve().parent
dest = Path(sys.argv[1]).resolve()
dest.mkdir(parents=True, exist_ok=True)
page_file = dest / "AMBR-Groove.html"
pdf = page_file.with_suffix(".pdf")
template = (root / "lab.html").read_text()
if "--lab-only" in sys.argv:
    body = ""
else:
    body = subprocess.check_output(["pandoc", "-f", "gfm", "-t", "html5", "--wrap=none",
                                    str(root.parents[1] / "docs/AMBR_GROOVE_STUDY.md")],text=True)
doc = template.replace("__REPORT__", body).replace("__MODEL__", (root/"model.js").read_text())
doc = doc.replace("__PLAYER__", (root/"player.js").read_text())
page_file.write_text(doc)
silent = io.BytesIO()
with wave.open(silent, "wb") as w:
    w.setparams((1,2,44100,0,"NONE","not compressed"))
    w.writeframes(bytes(44100))
with sync_playwright() as pw:
    chrome = "/usr/bin/chromium"
    browser = pw.chromium.launch(executable_path=chrome if Path(chrome).exists() else None,
                                 args=["--mute-audio","--disable-gpu","--disable-dev-shm-usage","--disk-cache-size=1"])
    tab = browser.new_page(viewport={"width":390,"height":844},is_mobile=True,has_touch=True,offline=True)
    errors = []
    tab.on("pageerror", lambda e:errors.append(str(e)))
    tab.set_content(doc)
    if "--inspect" in sys.argv: tab.screenshot(path="phone.png")
    assert tab.locator("#play").is_disabled()
    for width in [320,360,390,430,900]:
        tab.set_viewport_size({"width":width,"height":812})
        assert tab.evaluate("document.documentElement.scrollWidth <= innerWidth"),width
        assert tab.evaluate("Array.from(document.querySelectorAll('#variants button')).every(b=>b.offsetWidth>=48 && b.offsetHeight>=48)")
    tab.set_viewport_size({"width":360,"height":812})
    tab.locator("#settings summary").tap()
    for mode in [0,1]:
        tab.locator("#rel button").nth(mode).tap()
        for ref in [0,1]:
            tab.locator("#ref button").nth(ref).tap()
            assert tab.locator('#variants button').count()==5
            assert tab.evaluate("choices.every(c=>g.count(c.add|g.own)===6)")
    tab.locator("#tempo button").nth(1).tap()
    tab.locator("#settings summary").tap()
    tab.locator("#reveal").tap()
    assert tab.locator(".item").count()==5 and tab.locator("#vote").is_disabled()
    assert tab.evaluate("document.documentElement.scrollWidth<=innerWidth")
    tab.locator("#again").tap()
    if "--quick" not in sys.argv:
        for i in [0,1]:
            tab.locator('input').nth(i).set_input_files(dict(name="silent.wav",mimeType="audio/wav",buffer=silent.getvalue()))
        tab.wait_for_function("!document.getElementById('play').disabled")
        tab.evaluate("""() => {
            window.events=[];
            const start=AudioBufferSourceNode.prototype.start;
            AudioBufferSourceNode.prototype.start=function(t,o,d){
                window.events.push([audio.indexOf(this.buffer),t,d]); return start.call(this,t,o,d);
            }
        }""")
        tab.locator("#play").tap()
        tab.wait_for_function("shownBar===0")
        for i in [1,2,3,4,-1]:
            if i>=0: tab.locator("#variants button").nth(i).tap()
            else: tab.locator("#original").tap()
            tab.wait_for_function(f"shownBar==={i}",timeout=6500)
        tab.wait_for_function("events.length>=56", timeout=6000)
        assert tab.evaluate("heard.size===5 && document.getElementById('vote').disabled")
        events=tab.evaluate("events.slice(0,56)")
        origin=events[0][1]
        for j in range(6):
            parts=events[10*j:10*j+10]
            ref_steps, target=tab.evaluate(f"[g.rows(reference()),g.rows(g.own|({j}===5?0:choices[{j}].add))]")
            for tr,expected in enumerate([ref_steps,target]):
                actual=[(t-origin)*110/15-16*j+1 for track,t,d in parts if tr==track]
                assert len(actual)==len(expected) and all(abs(x-y)<1e-6 for x,y in zip(actual,expected)),(actual,expected)
        tab.locator("#original").tap()
        tab.locator("#vote").tap()
        assert tab.locator(".picked").count()==1 and tab.evaluate("history.length===1 && !playing")
        tab.locator("#again").tap()
        assert tab.evaluate("heard.size===0 && !revealed")
        print("Audio scheduling: 56 source calls verified, 5 variations and original. Vote, reveal and restart passed.")
    if body:
        tab.pdf(path=str(pdf),format="A4",prefer_css_page_size=True,print_background=True)
        with fitz.open(pdf) as book:
            print("PDF pages",len(book), "links",sum(len(p.get_links()) for p in book))
            for p in book:
                print(p.number+1,len(p.get_text()),p.get_text().strip()[:40],round(max(b[3] for b in p.get_text("blocks"))))
                if "--inspect" in sys.argv: p.get_pixmap(matrix=fitz.Matrix(.75,.75)).save(f"study-{p.number+1}.png")
    assert not errors,errors
    browser.close()
    print("Five viewports, controls and preview: OK")
