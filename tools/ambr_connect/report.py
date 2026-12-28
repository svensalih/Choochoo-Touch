"""Build the offline comparison, verify the displayed notes, and export the study."""
import io
import json
from pathlib import Path
import subprocess
import sys
import wave
import fitz
from playwright.sync_api import sync_playwright

root = Path(__file__).resolve().parent
rows = []
for line in Path(sys.argv[1]).read_text().splitlines():
    if line.startswith("pair "):
        a,b,seed,near,connect,reason = map(int,line.split()[1:])
        assert len(rows) == 16*a+2*b+seed
        rows.append([near,connect,reason])
assert len(rows) == 128
output = Path(sys.argv[2]).resolve()
output.mkdir(parents=True,exist_ok=True)
name = output/"AMBR-Preview-42-Connect"
html = name.with_suffix(".html")
pdf = name.with_suffix(".pdf")
body = subprocess.check_output(["pandoc","-f","gfm","-t","html5","--wrap=none",
                                root.parents[1]/"docs/AMBR_CONNECT_42.md"],text=True)
assert "<!--LAB-->" in body
body = body.replace("<!--LAB-->",(root/"lab.html").read_text())
body = body.replace("</h1>",'</h1><nav><a href="#lab">Jämför dina toner ↓</a></nav>',1)
style = (root.parent/"ambr_accent/report.css").read_text()
html.write_text(f"""<!doctype html>
<html lang="sv"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>AMBR · Connect · Förstudie 42</title>
<style>{style}
.lab label{{display:grid;gap:4px;margin-top:8px;min-width:0}}
.lab select,.lab button{{width:100%;padding:5px;min-width:0}}
.pair{{display:grid;grid-template-columns:1fr 1fr;gap:8px}}
.lab svg{{display:block;width:100%;max-width:480px;margin:auto}}
#legend div{{display:flex;justify-content:space-between;align-items:center;gap:4px;flex-wrap:wrap;font:600 1rem/2 monospace}}
#legend div:first-child output{{color:#fff1d7}}
#legend div:nth-child(2){{color:var(--amber)}}
#legend p{{min-height:3em;margin:12px 0}}
#legend output{{font-size:clamp(.88rem,3.8vw,1.08rem)}}
#sound input{{max-width:100%}}
#lab,#legend{{scroll-margin-top:12px}}
@media print{{body{{font-size:11pt;line-height:1.4}}h2{{font-size:19pt}} a{{color:var(--body)}}}}
</style>
<main><header><b>AMBR</b><span>STUDIE 42 / EVOLVE</span></header>{body}</main>
<script>const data={json.dumps(rows)};
{(root/'lab.js').read_text()}</script></html>""")

with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path="/usr/bin/chromium",
        args=["--no-sandbox","--disable-dev-shm-usage","--disable-gpu",
              "--disk-cache-size=1","--mute-audio"])
    for width in [320,390,591,1024]:
        page=browser.new_page(viewport={"width":width,"height":820},has_touch=True)
        page.set_default_timeout(5000)
        errors=[]
        page.on("pageerror",lambda e: errors.append(str(e)))
        page.on("request",lambda r: errors.append(r.url) if r.url.startswith("http") else None)
        page.set_content(html.read_text())
        assert page.inner_text("#g")=="A2 → B2 → C3"
        assert page.inner_text("#n")=="A2 → G2 → C3"
        page.select_option("#right","0")
        assert "grannton" in page.inner_text("#reason")
        page.select_option("#right","4")
        assert "första steget" in page.inner_text("#reason")
        page.select_option("#seed","0")
        assert page.inner_text("#g")==page.inner_text("#n")
        page.locator("summary").tap()
        assert page.evaluate("document.documentElement.scrollWidth")<=width
        assert page.evaluate("Array.from(document.querySelectorAll('button,select,summary,#sound')).every(x=>x.offsetHeight>=48 && x.scrollWidth<=x.clientWidth)")
        if width==390:
            messages=page.evaluate("""()=>{
              const lines=[];
              for(let i=0;i<128;i++){
                el("left").value=i>>4;el("right").value=(i>>1)%8;el("seed").value=i%2;draw();
                lines.push([el("n").textContent,el("g").textContent]);
              }
              return lines;
            }""")
            labels=dict(zip([-2,0,2,3,5,7,8,10,12,14],"G2 A2 B2 C3 D3 E3 F3 G3 A3 B3".split()))
            for i,values in enumerate(rows):
                a,b=[0,2,3,5,7,8,10,12][i//16],[0,2,3,5,7,8,10,12][(i//2)%8]
                assert messages[i]==[" → ".join([labels[a],labels[a+v//100],labels[b]]) for v in values[:2]]
            def choose(content):
                page.set_input_files("#file",{"name":"test.wav","mimeType":"audio/wav","buffer":content})
            choose(b"not audio")
            page.wait_for_function("document.querySelector('#message').textContent.includes('Kunde inte')")
            assert page.is_disabled("#near")
            silent=io.BytesIO()
            with wave.open(silent,"wb") as file:
                file.setparams((1,2,8000,0,"NONE","not compressed"))
                file.writeframes(bytes(3200))
            choose(silent.getvalue())
            page.wait_for_function("!document.querySelector('#connect').disabled")
            page.select_option("#left","0")
            page.select_option("#right","2")
            for button,pitch in [("near",-2),("connect",2)]:
                page.locator("#"+button).tap()
                page.wait_for_function("p=>voices.length===3 && Math.abs(voices[1].playbackRate.value-2**(p/12))<1e-6",arg=pitch)
            page.select_option("#right","3")
            assert page.evaluate("voices.length===0")
            print("128 browser comparisons and local audio input checks passed")
        if width==1024:
            page.pdf(path=str(pdf),format="A4",prefer_css_page_size=True,print_background=True,
                     display_header_footer=True,header_template="<span></span>",
                     footer_template='<div style="font:10px sans-serif; color:#844708; width:100%;margin:0 17mm;display:flex;justify-content:space-between"><span>AMBR   /   PREVIEW 42    ·    FÖRSTUDIE</span><span class="pageNumber"></span></div>')
        assert not errors,errors
        print("Touch layout OK",width)
        page.close()
    browser.close()
with fitz.open(pdf) as report:
    pages=[page.get_text().strip() for page in report]
    print([(len(p),p[:38]) for p in pages])
    assert len(pages)==3
    assert "42 av 128" in pages[2] and "B2" in pages[0] and "Toward" in pages[1]
