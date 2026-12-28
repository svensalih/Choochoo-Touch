"""Compare the standalone listening tool with the C++ study. No network or test song."""
import io
import os
from pathlib import Path
import shutil
import sys
import wave
from playwright.sync_api import sync_playwright

vectors = [list(map(int, row.split())) for row in Path(sys.argv[1]).read_text().splitlines()]
assert len(vectors) == 1584
silence = io.BytesIO()
with wave.open(silence, "wb") as w:
    w.setparams((1, 2, 44100, 0, "NONE", "not compressed"))
    w.writeframes(bytes(35280*2))
def sound(name):
    return {"name": name, "mimeType": "audio/wav", "buffer": silence.getvalue()}

with sync_playwright() as pw:
    chrome=pw.chromium.launch(executable_path=shutil.which("chromium"),
        args=["--mute-audio","--disable-dev-shm-usage","--disk-cache-size=1","--disable-gpu"])
    p=chrome.new_page(viewport={"width":360,"height":810},has_touch=True,is_mobile=True,offline=True)
    errors=[]
    p.on("pageerror",lambda e: errors.append(str(e)))
    p.on("request",lambda r: errors.append(r.url) if r.url.startswith("http") else None)
    p.set_content(Path(__file__).with_name("try.html").read_text())
    assert p.evaluate("""a=>a.every(([scene,f,n,k,s,mask,add,...expected])=>{
      const t=target(f,n,k,s),mine=scene?1:0;
      return t===mask && (t&~(mine|(scene===2?64:0)))===add &&
        expected.every((w,m)=>attenuate(m,t,s,47,mine,add)===w);
    })""",vectors)
    def strong():
        return p.evaluate("rows(plan().add & ~plan().quiet).map(i=>i+1)")
    def slider(name,v):
        p.evaluate("([key,v])=>{el(key).value=v;el(key).dispatchEvent(new Event('input'))}",[name,v])
    def choose(i):
        p.tap("#modes button:nth-child("+str(i+1)+")")
    for w in [320,360,390,430,768]:
        p.set_viewport_size({"width":w,"height":810})
        p.evaluate("document.querySelectorAll('details').forEach(x=>x.open=true)")
        for i in range(9):
            p.select_option("#figure",index=i)
            assert p.evaluate("""document.documentElement.scrollWidth<=innerWidth &&
                [...document.querySelectorAll('button,select,.file,summary,input[type=range]')].every(b=>
                !b.offsetHeight || b.offsetHeight>=48 && b.scrollWidth<=b.clientWidth+1)"""),(i,w)
        p.select_option("#figure",index=0)
        if os.environ.get("CHECK_IMAGES"):
            p.screenshot(path=str(Path(os.environ["CHECK_IMAGES"])/f"listen{w}.png"))
    p.set_viewport_size({"width":360,"height":810})
    assert strong()==[1,5,9,13]
    choose(2)
    assert strong()==[3,7,11,15]
    p.tap("#bypass")
    assert len(strong())==8
    p.tap("#bypass")
    assert strong()==[3,7,11,15]
    choose(3)
    assert strong()==[1,7,13]
    choose(4)
    assert strong()==[1,7,13]
    p.tap("#grid button:nth-child(3)")
    assert strong()==[1,7,13]
    p.tap("#own")
    assert strong()==[7,13]
    slider("shift",1)
    assert strong()==[2,8,14]
    p.tap("[data-mode='6']")
    assert "Ingen kontrast" in p.inner_text("#why")
    p.tap("#reset")
    choose(5)
    first=strong()
    p.tap("#shuffle")
    other=strong()
    assert other!=first and len(other)==3
    for level,want in [(0,100),(25,71),(50,50),(75,35),(100,25)]:
        slider("amount",level)
        assert p.evaluate("plan().low")==want
        if level: assert strong()==other
    p.tap("#reset")
    p.tap("#run")
    p.wait_for_function("running && step>0")
    p.tap("#run")
    p.set_input_files("#a0",{"name":"bad.wav","mimeType":"audio/wav","buffer":b"invalid"})
    p.wait_for_function("el('err').textContent.includes('WAV')")
    p.set_input_files("#a0",sound("a"*120+".wav"))
    p.set_input_files("#a1",sound("kick.wav"))
    p.wait_for_function("buffers.every(Boolean)")
    assert p.evaluate("document.documentElement.scrollWidth<=innerWidth")
    assert "kan kapas" in p.inner_text("#warning")
    # Inspect the values routed to Web Audio on the two tracks.
    p.evaluate("""() => {
      const start=AudioBufferSourceNode.prototype.start,set=AudioParam.prototype.setValueAtTime;
      window.events=[];let level;
      AudioParam.prototype.setValueAtTime=function(v,t){level=v;return set.call(this,v,t)};
      AudioBufferSourceNode.prototype.start=function(t,o,d){
        events.push([buffers.indexOf(this.buffer),t,d,level]);return start.call(this,t,o,d);
      };
    }""")
    p.tap("#run")
    p.wait_for_function("running && step>0")
    choose(2)
    p.wait_for_function("events.length>=24",timeout=10000)
    p.tap("#run")
    events=p.evaluate("events")
    for channel,stride in [(0,2),(1,4)]:
        track=[e for e in events[:24] if e[0]==channel]
        assert len(track)==32//stride
        for j,(_,t,d,v) in enumerate(track):
            assert abs(t-events[0][1]-j*stride*15/80)<1.e-6
            assert abs(d-stride*15/80)<1.e-6
            assert abs(v-(.4 if channel or (j%2==j//8) else .2))<1.e-6
    p.tap("#clear")
    assert p.evaluate("!buffers.some(Boolean)&&!running&&!nodes.size&&!marks.size")
    assert not errors,errors
    chrome.close()
    print("Offline HTML: 1584 x 9 masks, five viewport widths, nine rhythms, A/B, X, 01, Shuffle, WAV, gain, timing, cutoff, stop OK.")
