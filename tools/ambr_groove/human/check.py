"""Exercise the stand-alone study offline, with temporary silent WAV buffers."""
from pathlib import Path
import io
import os
import shutil
import sys
import wave
from playwright.sync_api import sync_playwright


def sound():
    out = io.BytesIO()
    with wave.open(out, "wb") as w:
        w.setparams((1, 2, 44100, 0, "NONE", "not compressed"))
        w.writeframes(bytes(44100))
    return dict(name="local.wav", mimeType="audio/wav", buffer=out.getvalue())


vectors={}
for line in Path(sys.argv[1]).read_text().splitlines():
    if line.startswith("Example "):
        vectors[int(line.split()[1])]=[list(map(int,pair.split('/'))) for pair in line.split(': ')[1].split()]
assert len(vectors)==5
with sync_playwright() as pw:
    chrome=pw.chromium.launch(executable_path=shutil.which("chromium"),
        args=["--mute-audio","--disable-dev-shm-usage","--disk-cache-size=1","--disable-gpu"])
    p=chrome.new_page(viewport={"width":360,"height":810},has_touch=True,is_mobile=True,offline=True)
    p.set_default_timeout(9000)
    errors=[]
    p.on("pageerror",lambda e: errors.append(str(e)))
    p.on("request",lambda r: errors.append(r.url) if r.url.startswith("http") else None)
    p.set_content(Path(__file__).with_name("try.html").read_text())
    js=p.evaluate
    tap=lambda selector:p.locator(selector).tap()
    def choose(i):
        tap('#modes button:nth-child(%d)'%(i+1))
    def actual():
        return js('plan().on.map(i=>[signed(plan().a[i].add*1000),plan().a[i].v])')
    assert not errors,errors
    assert actual()==vectors[3]
    if os.getenv('STUDY_SCREENSHOT'):
        p.screenshot(path=os.environ['STUDY_SCREENSHOT'],full_page=True)
    choose(1)
    assert actual()==vectors[4]
    choose(0)
    assert actual()==vectors[0]
    choose(2)
    tap('#shuffle')
    assert actual()!=vectors[3] and actual()[0]==[0,100]
    tap('#prev')
    assert actual()==vectors[3]
    tap('#all')
    assert actual()!=vectors[3] and actual()[0]==[0,100]
    tap('#soft')
    tap('#more summary')
    p.select_option('#curve','uniform')
    assert actual()==vectors[2]
    p.select_option('#curve','center')
    p.select_option('#parts','time')
    assert actual()==[[a[0],b[1]] for a,b in zip(vectors[3],vectors[0])]
    p.select_option('#parts','level')
    assert actual()==[[0,a[1]] for a in vectors[3]]
    tap('#reset')
    for w in [320,360,390,430,768]:
        p.set_viewport_size(dict(width=w,height=810))
        for mode in range(3):
            js("i=>choices[i].click()",mode)
            assert js("document.documentElement.scrollWidth===innerWidth"), (w,mode)
            bad=js("""[...document.querySelectorAll('button, input, select, summary')].filter(
              b=>b.offsetWidth && (b.offsetHeight<48 || b.scrollWidth>b.clientWidth+1)
              ).map(b=>b.id || b.textContent)""")
            assert not bad,(w,mode,bad)
    for n in [8,16]:
        for bpm in [60,80,120,160]:
            for sw in [0,1]:
                assert js("""([n,b,sw])=>{
                    el('bpm').value=b;el('hits').value=n;el('swing').value=sw;
                    for(const m of [0,1,2])for(const s of [false,true])for(const v of [0,50,100]){
                        mode=m;soft=s;el('amount').value=v;const p=plan();
                        if(!p.on.every(i=>p.a[i].gap>0) || p.a[0].add || p.a[0].v!==100 ||
                           Math.abs(p.on.reduce((t,i)=>t+p.a[i].gap,0)-16*p.dt)>1e-6)return false;
                        if(m===2&&v===0&&!p.on.every(i=>!p.a[i].add&&p.a[i].v===p.a[i].v0))return false;
                    }return true
                }""",[n,bpm,sw])
    p.set_viewport_size(dict(width=360,height=800))
    tap('#reset')
    js("""() => {
        window.starts=[];
        const original=AudioBufferSourceNode.prototype.start;
        AudioBufferSourceNode.prototype.start=function(t,o,d){
            starts.push([buffers.indexOf(this.buffer),t,d]); return original.call(this,t,o,d)
        }
    }""")
    for i in [1,0]:
        p.set_input_files('#a'+str(i),sound())
        p.wait_for_function('i=>!!buffers[i]',arg=i)
        if i==1: assert 'Kicken' in p.inner_text('#warning')
    assert 'kapas' in p.inner_text('#warning')
    tap('#run')
    p.wait_for_function("starts.length>=14")
    hat=js('starts.filter(x=>x[0]===0).map(x=>x[1])')
    kick=js('starts.filter(x=>x[0]===1).map(x=>x[1])')
    assert abs(hat[0]-kick[0])<1e-6 and abs(hat[1]-hat[0]-.373938)<1e-6
    assert abs(hat[8]-hat[0]-3)<1e-6
    choose(0)
    p.wait_for_function('live.which===0')
    assert js("running")
    tap('#run')
    assert js('!running && !nodes.size && !marks.size')
    tap('#clear')
    assert not js('buffers.some(Boolean)')
    p.set_input_files('#a0',dict(name='bad.wav',mimeType='audio/wav',buffer=b'bad'))
    p.wait_for_function("!!el('err').textContent")
    assert not js('buffers.some(Boolean)')
    assert not errors,errors
    chrome.close()
    print('Offline browser: 5 widths, 32 native time/level pairs, 288 scenarios, A/B, local file, Web Audio scheduling OK.')
