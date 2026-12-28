"""Reproduce the measurement-to-UI check. Requires Python Playwright and Chromium."""
import io
import json
from pathlib import Path
import shutil
import sys
import wave
from playwright.sync_api import sync_playwright

base = Path(__file__).parent.resolve()
results = (base/'results.txt').read_text()
cases = {}
for row in results.splitlines():
    fields = row.split(' | ')
    if len(fields) == 5 and fields[1].isdigit():
        cases[fields[0]] = [int(fields[1]), *[list(map(int, a.split(','))) for a in fields[2:4]]]
assert len(cases)==9 and 'X07: Even +2 = 1,6,12. Strict Tresillo = 1,13' in results
html = (base/'listen.html').read_text()
record = json.dumps(cases, separators=(',',':'), indent=None)
if '--sync' in sys.argv:
    import re
    html = re.sub(r'^const data=.*?;$','const data='+record+';',html,flags=re.M)
    (base/'listen.html').write_text(html)
assert 'const data='+record+';' in html
wav=io.BytesIO()
with wave.open(wav, 'wb') as audio:
    audio.setparams((1,2,44100,0,'NONE','not compressed'))
    audio.writeframes(bytes(17640))
def file(name):
    return {'name':name,'mimeType':'audio/wav','buffer':wav.getvalue()}
with sync_playwright() as pw:
    chrome=pw.chromium.launch(executable_path=shutil.which('chromium'),
            args=['--mute-audio','--disable-dev-shm-usage','--disk-cache-size=1','--disable-gpu'])
    page=chrome.new_page(viewport={'width':360,'height':810},has_touch=True,is_mobile=True,offline=True)
    errors=[]
    page.on('pageerror',lambda e: errors.append(str(e)))
    page.on('request',lambda r: errors.append(r.url) if r.url.startswith('http') else None)
    page.set_content(html)
    assert page.locator('#test option').count()==9
    for w in [320,360,390,430,768]:
        page.set_viewport_size({'width':w,'height':810})
        for i in range(9):
            page.select_option('#test',str(i))
            assert page.evaluate('document.documentElement.scrollWidth <= innerWidth')
            assert page.evaluate("controls.every(b=> b.offsetHeight>=48 && b.scrollWidth<=b.clientWidth)")
            for side in ['b','a']:
                page.locator('#'+side).tap()
                assert page.get_attribute('#'+side,'aria-pressed')=='true'
                assert page.locator('#'+side+' .grid span').count()==(32 if i in (6,7) else 16)
                assert page.locator('#'+side+' .hit').count()==([3,5,6,4,2,8,5,5,3] if side=='a' else [3,5,6,4,2,3,5,5,2])[i]
            if i==5:
                assert page.locator('#b .weak').count()==5
                assert page.inner_text("#b .digits").endswith("01 · 07 · 13")
            if i in (6,7):
                assert page.inner_text("#a .digits")=="01 · 07 · 13 · 21 · 25"
                assert page.inner_text("#b .digits")==("05 · 09 · 17 · 23 · 29" if i==6 else "01 · 07 · 15 · 21 · 25")
    page.set_viewport_size({'width':360,'height':810})
    page.select_option('#test','0')
    page.evaluate('window.scrollTo(0,0)')
    if '--shot' in sys.argv:
        page.screenshot(path='rhythm.png')
    page.locator('#run').tap()
    page.wait_for_function('running && step>0')
    page.locator('#run').tap()
    page.set_input_files('#audio',{'name':'bad.wav','mimeType':'audio/wav','buffer':b'bad audio'})
    page.wait_for_function("el('message').textContent.includes('WAV')")
    page.set_input_files('#audio',file('A'*95+'.wav'))
    page.set_input_files('#beat',file('reference.wav'))
    page.wait_for_function("audio.every(Boolean)")
    assert page.evaluate('document.documentElement.scrollWidth <= innerWidth')
    page.evaluate("""() => {
        let start=AudioBufferSourceNode.prototype.start;
        window.events=[];
        AudioBufferSourceNode.prototype.start=function(t,o,d) {
            events.push([audio.indexOf(this.buffer),t,d,this.context.currentTime]);
            return start.call(this,t,o,d);
        };
        el('tempo').value='140'; el('tempo').dispatchEvent(new Event('input'));
    }""")
    page.locator('#run').tap()
    page.wait_for_function('running && step>0')
    page.locator('#b').tap()
    page.wait_for_function('live===1 && events.length>=14',timeout=8000)
    page.locator('#run').tap()
    events=page.evaluate('events')
    begin=events[0][1]
    measured=[[round((t-begin)*140/15)+1 for source,t,_,_ in events if source==j] for j in (0,1)]
    assert measured[0][:6]==[1,7,12,17,23,29] and measured[1][:8]==[1,5,9,13,17,21,25,29],measured
    assert all(abs(d-.16)<1e-6 for _,_,d,_ in events)
    assert not page.evaluate('running || playing.size || marks.size')
    page.locator('summary').first.tap()
    page.locator('#remove').tap()
    assert page.evaluate("!audio[1] && !!audio[0]")
    assert not errors,errors
    chrome.close()
    print('9 pairs x 5 viewport widths, both choices. Silent WAV timestamps, loop change, stop, bad file and offline checks passed.')
