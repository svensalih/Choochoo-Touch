"""Offline cross-checks for the listening study. Only silent WAVs reach the browser."""
import io
import os
from pathlib import Path
import re
import shutil
import sys
import wave
from playwright.sync_api import sync_playwright


def sound(name):
    silent = io.BytesIO()
    with wave.open(silent, 'wb') as f:
        f.setparams((1, 2, 44100, 0, 'NONE', 'not compressed'))
        f.writeframes(bytes(35280*2))
    return dict(name=name, mimeType='audio/wav', buffer=silent.getvalue())


lines=Path(sys.argv[1]).read_text().splitlines()
vectors={m[1]:list(map(float, m[2].split())) for s in lines
         if (m:=re.fullmatch(r'(\w+) +2nd pass ms: (.+)',s))}
assert len(vectors)==7
with sync_playwright() as pw:
    chrome=pw.chromium.launch(executable_path=shutil.which("chromium"),
        args=["--mute-audio","--disable-dev-shm-usage","--disk-cache-size=1","--disable-gpu"])
    p=chrome.new_page(viewport={"width":360,"height":810},has_touch=True,is_mobile=True,offline=True)
    p.set_default_timeout(7000)
    errors=[]
    p.on("pageerror",lambda e: errors.append(str(e)))
    p.on("request",lambda r: errors.append(r.url) if r.url.startswith("http") else None)
    p.set_content(Path(__file__).with_name("try.html").read_text())
    js=p.evaluate
    tap=lambda selector:p.locator(selector).tap()
    def choose(i):
        tap('#modes button:nth-child(%d)'%(i+1))
    def delta():
        return js('plan().on.map(i=>plan().a[i].delta)')
    assert not errors, errors
    assert delta()==[0,10]*4
    if os.getenv('STUDY_SCREENSHOT'):
        p.screenshot(path=os.environ['STUDY_SCREENSHOT'],full_page=True)
    for width in [320,360,390,430,768]:
        p.set_viewport_size(dict(width=width,height=810))
        for mode in range(6):
            js("i=>choices[i].click()",mode)
            assert js("document.documentElement.scrollWidth===innerWidth"), (width,mode)
            bad=js("""[...document.querySelectorAll('button, input, select, summary')].filter(
              b=>b.offsetWidth && (b.offsetHeight<48 || b.scrollWidth>b.clientWidth+1)
              ).map(b=>b.id || b.textContent)""")
            assert not bad,(width,mode,bad)
    p.set_viewport_size(dict(width=360,height=810))
    tap('#reset')
    tap('#bypass')
    assert delta()==[0]*8 and js('plan().on.map(i=>plan().a[i].v)')==[100,50]*4
    tap('#bypass')
    assert delta()==[0,10]*4
    tap('#accent')
    assert not any(delta()) and 'inga svaga' in p.inner_text('#why')
    tap('#accent')
    assert delta()==[0,10]*4
    choose(5)
    tap('#extra')
    assert delta()==[0,0,8,0,-6,0,4,0]
    choose(2)
    assert delta()==[0,10]*4
    tap('#reset')
    tap('#soft')
    for key,i in [('Straight',0),('Swing8',1),('Swing16',1),('Late',2),('Early',3),('Human',4),('Follow',5)]:
        choose(i)
        if key in ['Swing16','Follow']:
            assert key!='Follow' or not any(delta())
            tap('#extra')
        expected=[x-y for x,y in zip(vectors[key],vectors['Straight'])]
        actual=delta()
        assert len(expected)==len(actual)==8
        assert all(abs(x-y)<.10 for x,y in zip(expected,actual)), (key,expected,actual)
    choose(4)
    one=delta()
    tap('#extra')
    assert one!=delta()==delta()
    tap('#reset')
    choose(1)
    tap('#extra')
    assert not any(delta()) and 'Inget slag' in p.inner_text('#why')
    p.select_option('#hits','16')
    assert delta()==[0,31.25]*8
    for hits in [4,7,8,16]:
        p.select_option('#hits',str(hits))
        for bpm in [60,80,160]:
            js("v=>el('bpm').value=v",bpm)
            for mode in range(6):
                js("i=>choices[i].click()",mode)
                assert js("""()=>[0,50,100].every(v=>{
                    el('amount').value=v;const p=plan();
                    return p.on.every(i=>p.a[i].gap>0) &&
                        Math.abs(p.on.reduce((s,i)=>s+p.a[i].gap,0)-16*p.dt)<1e-6
                })""")
    tap('#reset')
    js("""() => {
        window.starts=[];
        const original=AudioBufferSourceNode.prototype.start;
        AudioBufferSourceNode.prototype.start=function(t,o,d){
            starts.push([buffers.indexOf(this.buffer),t,d]); return original.call(this,t,o,d)
        }
    }""")
    for i in [0,1]:
        p.set_input_files('#a'+str(i),sound('local.wav'))
        p.wait_for_function('i=>!!buffers[i]',arg=i)
    assert 'kapas' in p.inner_text('#warning')
    tap('#run')
    p.wait_for_function("starts.length>=14")
    def times(track):
        return js("i=>starts.filter(x=>x[0]===i).map(x=>x[1])",track)
    hat=times(0)
    kick=times(1)
    assert abs(hat[0]-kick[0])<1e-6 and abs(hat[1]-hat[0]-.385)<1e-6
    assert abs(hat[8]-hat[0]-3)<1e-6
    tap('#bypass')
    p.wait_for_function('live.which===0')
    assert js("running")
    tap('#run')
    assert js('!running && !nodes.size && !marks.size')
    tap('#bypass')
    tap('#soft')
    for mode,offset in [(2,.010),(3,0)]:
        choose(mode)
        js("starts.length=0")
        tap('#run')
        p.wait_for_function("starts.length>=2")
        assert abs(times(0)[0]-times(1)[0]-offset)<1e-6
        tap('#run')
    tap('#clear')
    assert not js('buffers.some(Boolean)')
    p.set_input_files('#a0',dict(name='bad.wav',mimeType='audio/wav',buffer=b'bad'))
    p.wait_for_function("!!el('err').textContent")
    assert not js('buffers.some(Boolean)')
    assert not errors,errors
    chrome.close()
    print('Offline browser: 5 widths x 6 modes, 56 offsets vs native, A/B, gaps, file and Web Audio scheduling OK.')
