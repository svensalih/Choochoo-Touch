"""Cross-check the standalone listening tool against the Preview 45 pulse function."""
from pathlib import Path
import io
import shutil
import sys
import wave
from playwright.sync_api import sync_playwright

grids = [list(map(int, row.split())) for row in Path(sys.argv[1]).read_text().splitlines()]
assert len(grids) == 448
html = Path(__file__).with_name("try.html").read_text()
silence = io.BytesIO()
with wave.open(silence, "wb") as w:
    w.setparams((1, 2, 44100, 0, "NONE", "not compressed"))
    w.writeframes(bytes(35280 * 2))  # 800 ms
def file(name):
    return {"name": name, "mimeType": "audio/wav", "buffer": silence.getvalue()}

with sync_playwright() as pw:
    chrome = pw.chromium.launch(executable_path=shutil.which("chromium"),
        args=["--mute-audio", "--disable-dev-shm-usage", "--disk-cache-size=1", "--disable-gpu"])
    p = chrome.new_page(viewport={"width":360,"height":810},has_touch=True,is_mobile=True,offline=True)
    errors = []
    p.on("pageerror", lambda e: errors.append(str(e)))
    p.on("request", lambda r: errors.append(r.url) if r.url.startswith("http") else None)
    p.set_content(html)
    assert p.evaluate("a=>a.every(([n,k,s,m])=>target(n,k,s>8?s-16:s)===m)", grids)
    assert p.evaluate("target(8,3,-8)===target(8,3,8)")
    def steps():
        return p.evaluate("rows(plan().play).map(i=>i+1)")
    def range_value(key, value):
        p.evaluate("([key,v])=>{el(key).value=v;el(key).dispatchEvent(new Event('input'))}",[key,value])
    for width in [320,360,390,430,768]:
        p.set_viewport_size({"width":width,"height":800})
        for i,expected in enumerate([[1,7,12],[3,7,11,15],[5,13],[1,7,13],[1,5,7,11,13],[1,4,7,10,13,15]]):
            p.select_option("#shape",index=i)
            assert steps()==expected
            assert p.evaluate("""document.documentElement.scrollWidth<=innerWidth &&
                [...document.querySelectorAll('button,select,.file,summary,input[type=range]')].every(b=>
                !b.offsetHeight || b.offsetHeight>=48 && b.scrollWidth<=b.clientWidth+1)""")
            range_value("shift",-1)
            assert steps()==sorted((v-2)%16+1 for v in expected)
        p.select_option("#shape",index=0)
    p.set_viewport_size({"width":360,"height":810})
    p.tap('[data-n="8"]')
    assert steps()==[1,7,13]
    range_value("shift",1)
    assert steps()==[2,8,14]
    range_value("shift",0)
    p.tap("#own")
    p.tap("#grid button:nth-child(7)")
    assert steps()==[1,13]
    range_value("shift",1)
    assert steps()==[1,2,8,14] and p.inner_text("#grid button:nth-child(7)")=="X07"
    assert "1 extra" in p.inner_text("#count")
    p.tap("#part")
    assert steps()==[1,8,14]
    p.tap("#original")
    assert steps()==[1]
    p.tap("#original")
    assert steps()==[1,8,14]
    p.tap("#reset")
    range_value("hits",16)
    assert "Alla sexton" in p.inner_text("#remark")
    range_value("hits",9)
    assert p.is_disabled('[data-n="8"]') and p.is_disabled('[data-n="4"]')
    range_value("hits",4)
    p.tap('[data-n="8"]')
    assert steps()==[1,5,9,13] and "samma rytm" in p.inner_text("#remark")
    p.tap("#reset")
    p.tap("#run")
    p.wait_for_function("running && step>0")
    p.tap("#run")
    p.set_input_files("#a0",{"name":"bad.wav","mimeType":"audio/wav","buffer":b"invalid"})
    p.wait_for_function("el('err').textContent.includes('WAV')")
    p.set_input_files("#a0",file("x"*100+".wav"))
    p.set_input_files("#a1",file("kick.wav"))
    p.wait_for_function("buffers.every(Boolean)")
    assert p.evaluate("document.documentElement.scrollWidth<=innerWidth")
    assert not p.inner_text("#warning")
    p.tap('[data-n="8"]')
    assert "13 kan kapas" in p.inner_text("#warning") and "01" in p.inner_text("#warning")
    p.evaluate("""() => {
      const start=AudioBufferSourceNode.prototype.start;
      window.events=[];
      AudioBufferSourceNode.prototype.start=function(t,o,d){
        events.push([buffers.indexOf(this.buffer),t,d]); return start.call(this,t,o,d)
      };
    }""")
    p.tap("#run")
    p.wait_for_function("running && step>0")
    p.tap('[data-n="16"]')
    p.wait_for_function("events.length>=14",timeout=9000)
    p.tap("#run")
    events=p.evaluate("events")
    dt=15/80
    for channel, steps_expected in [(0,[0,6,12,16,22,27]),(1,[0,4,8,12,16,20,24,28])]:
        samples=[e for e in events[:14] if e[0]==channel]
        assert len(samples)==len(steps_expected)
        for event,i in zip(samples,steps_expected):
            assert abs(event[1]-events[0][1]-i*dt)<1e-6
        if channel==0:
            assert abs(samples[2][2]-.75)<1e-6 and abs(samples[5][2]-.8)<1e-6
    p.tap("#clear")
    assert p.evaluate("!buffers.some(Boolean)&&!running&&!nodes.size&&!marks.size")
    assert not errors,errors
    chrome.close()
    print("Offline HTML passed: 448 pulse vectors, six choices at five widths, protected rows, original, WAV loading, loop timing, tail limit and stop.")
