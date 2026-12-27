"""Build the stand-alone Accent study and exercise the UI against the C++ data."""
from io import BytesIO
from pathlib import Path
import json
import re
import subprocess
import sys
import wave
import zipfile

import fitz
from playwright.sync_api import sync_playwright

root = Path(__file__).resolve().parent
destination = Path(sys.argv[2]).resolve()
destination.mkdir(exist_ok=True, parents=True)
name = destination / "AMBR-Preview-41-Accent"
scenes = [[] for _ in range(8)]
reference = {}
for line in Path(sys.argv[1]).read_text().splitlines():
    fields = line.split()
    if fields[0] == "g":
        scene, mode, tick, step = map(int, fields[1:5])
        reference.setdefault((scene, mode, tick), {})[step] = float(fields[5])
    else:
        scene, step, rank, src = map(int, fields[:4])
        scenes[scene].append([step, rank, src, float(fields[4])])
assert len(reference) == 48
document = root.parents[1] / "docs/AMBR_ACCENT_41.md"
body = subprocess.check_output(["pandoc", "-f", "gfm", "-t", "html5", "--wrap=none", document], text=True)
body = re.sub(r'<a href="[^"]+\.md">([^<]+)</a>', r'\1', body)
chapters = re.findall(r'<h2 id="([^"]+)">', body)
assert len(chapters) == 5
nav = '<nav><a href="#lab">Prova Accent</a><a href="#'+chapters[-1]+'">Resultat och nästa prov</a></nav>'
body = body.replace("</h1>", "</h1>"+nav, 1)
assert "<!--LAB-->" in body
chart = '<div class="paper"><b>Åtta jämna anslag · hög stapel betyder betonat slag</b>'
for title,steps in [("Beat",[1,5,9,13]),("Offbeat",[3,7,11,15]),("3+3+2",[1,7,13])]:
    chart += '<div><strong>'+title+'</strong>'+''.join(
        f'<span><i style="height:{24 if n in steps else 12}px"></i>{n:02}</span>'
        for n in range(1,17,2))+'</div>'
body = body.replace("<!--LAB-->", chart+'</div>'+(root/"lab.html").read_text())
doc = f"""<!doctype html>
<html lang="sv"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>AMBR · Förstudie 41 · Accent</title>
<style>{(root/'report.css').read_text()}</style>
<main><header><b>AMBR</b><span>STUDIE 41 / EVOLVE</span></header>{body}</main>
<script>const scenes={json.dumps(scenes)};
{(root/'lab.js').read_text()}</script></html>"""
html = name.with_suffix(".html")
html.write_text(doc)
pdf = name.with_suffix(".pdf")
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path="/usr/bin/chromium",
        args=["--no-sandbox", "--disable-dev-shm-usage", "--disable-gpu",
              "--disk-cache-size=1", "--mute-audio"])
    for width in [320,390,591,1024]:
        page = browser.new_page(viewport={"width":width,"height":800}, has_touch=True)
        page.set_default_timeout(4000)
        errors = []
        page.on("pageerror", lambda e: errors.append(str(e)))
        page.on("request", lambda r: errors.append(r.url) if r.url.startswith("http") else None)
        page.set_content(html.read_text())
        assert not errors,errors
        assert page.evaluate("document.documentElement.scrollWidth") <= width
        assert page.evaluate("Array.from(document.querySelectorAll('nav a')).every(a=>document.getElementById(a.getAttribute('href').slice(1)))")
        assert page.evaluate("Array.from(document.querySelectorAll('button,select')).every(b=>b.offsetHeight>=48 && b.scrollWidth<=b.clientWidth)")
        page.locator('[data-mode="1"]').tap()
        assert "03 · 07 · 11 · 15" in page.inner_text("#status")
        page.select_option("#scene",index=5)
        assert "Ingen nivåskillnad" in page.inner_text("#status")
        page.select_option("#scene",index=1)
        page.locator('[data-mode="0"]').tap()
        assert "01 · 05" in page.inner_text("#status")
        page.locator("#bypass").tap()
        assert "Bypass" in page.inner_text("#status")
        page.locator('[data-mode="2"]').tap()
        assert "01" in page.inner_text("#status")
        assert page.evaluate("document.documentElement.scrollWidth") <= width
        print("Touch layout OK", width)
        if width == 390:
            for (scene,mode,tick),expected in reference.items():
                actual = page.evaluate("([s,m,t])=>frame(s,m,50,t/96).hits", [scene,mode,tick])
                assert [hit["step"] for hit in actual] == list(expected), (scene,mode,tick)
                assert all(abs(expected[h["step"]]-h["gain"])<1e-8 for h in actual)
            print("48 C++ / browser states OK")
            # Silent input exercises decoding and scheduling. No audio in the report.
            def choose(data):
                page.set_input_files("#file", {"name":"test.wav","mimeType":"audio/wav","buffer":data})
            choose(b"not a wav")
            page.wait_for_function("document.querySelector('#message').textContent.includes('Kunde inte')")
            assert page.is_disabled("#play")
            wav = BytesIO()
            with wave.open(wav, "wb") as w:
                w.setparams((1,2,8000,0,"NONE","not compressed"))
                w.writeframes(bytes(3200))
            choose(wav.getvalue())
            page.wait_for_function("!document.querySelector('#play').disabled")
            page.locator("#auto").check()
            page.locator("#play").tap()
            page.wait_for_function("document.querySelector('#progress').valueAsNumber>0 && beat>=3")
            assert page.is_disabled("#progress")
            page.locator("#play").tap()
            assert not page.is_disabled("#progress")
            assert page.inner_text("#play")=="Spela"
            assert page.evaluate("pending.size===0 && timer===null")
            print("Offline WAV, malformed file, automatic phase and Stop OK")
        if width == 1024:
            page.pdf(path=str(pdf),format="A4",prefer_css_page_size=True,print_background=True,
                     display_header_footer=True,header_template="<span></span>",
                     footer_template='<div style="font:10px sans-serif; color:#844708; width:100%;margin:0 17mm;display:flex;justify-content:space-between"><span>AMBR   /   PREVIEW 41    ·    FÖRSTUDIE</span><span class="pageNumber"></span></div>')
        assert not errors, errors
        page.close()
    browser.close()
with fitz.open(pdf) as report:
    pages = [p.get_text().strip() for p in report]
    print("Print pages", [len(p) for p in pages])
    assert len(pages)==6
    for i,page in enumerate(pages[1:],1):
        assert page.startswith(str(i)+"."), page[:50]
    for page in report:
        for x0,y0,x1,y1,*_ in page.get_text("blocks"):
            assert x0>10 and x1<page.rect.width-10
with zipfile.ZipFile(name.with_suffix(".zip"),"w",zipfile.ZIP_DEFLATED) as z:
    for source in [html,pdf]:
        z.write(source,source.name)
with zipfile.ZipFile(name.with_suffix(".zip")) as z:
    assert z.testzip() is None
print("Verified",name)
