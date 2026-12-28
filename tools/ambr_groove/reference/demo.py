"""Build the offline study and exercise the UI with short silent WAV inputs."""
from pathlib import Path
import sys
import io
import wave

base = Path(__file__).resolve().parent
destination = Path(sys.argv[1]).resolve()
destination.mkdir(parents=True, exist_ok=True)
doc = (base/'demo.html').read_text().replace('__MODEL__',(base/'strict.js').read_text())
output = destination/'AMBR-Between-With.html'
output.write_text(doc)
print(output)
if '--check' not in sys.argv:
    sys.exit(0)
from playwright.sync_api import sync_playwright

silent = io.BytesIO()
with wave.open(silent,'wb') as audio:
    audio.setparams((1,2,44100,0,'NONE','not compressed'))
    audio.writeframes(bytes(44100))
with sync_playwright() as pw:
    chrome=Path('/usr/bin/chromium')
    browser=pw.chromium.launch(executable_path=str(chrome) if chrome.exists() else None,
        args=['--mute-audio','--disable-dev-shm-usage','--disable-gpu','--disk-cache-size=1'])
    page=browser.new_page(viewport={'width':360,'height':800},is_mobile=True,has_touch=True,offline=True)
    errors=[]
    page.on('pageerror',lambda e: errors.append(str(e)))
    page.on('request',lambda r: errors.append(r.url) if r.url.startswith('http') else None)
    page.set_content(doc)
    for w in (320,360,390,430,768):
        page.set_viewport_size({'width':w,'height':800})
        assert page.evaluate('document.documentElement.scrollWidth <= innerWidth')
        assert page.evaluate("""[...document.querySelectorAll('button,.file')].every(b=>
              b.offsetWidth>=48 && b.offsetHeight>=48 && b.scrollWidth<=b.offsetWidth)""")
        if w==360 and '--inspect' in sys.argv:
            page.screenshot(path=str(destination/'preview.png'),full_page=True)
    page.set_viewport_size({'width':360,'height':800})
    def tap(key):
        page.locator('[data-key='+key+']').tap()
    def step(i):
        page.locator('.cell').nth(i-1).tap()
    def result():
        return page.locator('#result').text_content()
    assert result().endswith('05 08 13 15'),result()
    tap('with')
    assert result().endswith('01 07 09 12')
    step(1)
    assert '3 av 4' in result() and result().endswith('07 09 12')
    tap('pause')
    step(7)
    assert result().endswith('09 12')
    tap('own')
    step(9)
    assert '1 av 4' in result()
    tap('between')
    assert page.evaluate('(added&(own|ref|blocked))===0')
    tap('original')
    assert page.evaluate('added===0') and page.locator('#add').is_disabled()
    page.locator('#reset').tap()
    assert result().endswith('05 08 13 15')
    for s in (1,7,9,12):
        step(s)
    assert 'Lägg ett slag på T1' in result()
    page.locator('#reset').tap()
    page.locator('#add').focus()
    page.keyboard.press('ArrowLeft')
    assert page.locator('#total').text_content()=='+3'
    page.locator('#reset').tap()
    page.locator('#a0').set_input_files({'name':'none.wav','mimeType':'audio/wav','buffer':b'broken'})
    page.wait_for_function("document.getElementById('f0').textContent==='Välj igen'")
    assert page.locator('#play').is_disabled()
    for i in [0,1]:
        page.locator('#a'+str(i)).set_input_files({'name':'silence.wav','mimeType':'audio/wav','buffer':silent.getvalue()})
    page.wait_for_function('!document.getElementById("play").disabled')
    page.evaluate("""() => {
        window.events=[];
        const original=AudioBufferSourceNode.prototype.start;
        AudioBufferSourceNode.prototype.start=function(t,...a) {
            events.push([buffers.indexOf(this.buffer),t]);
            return original.call(this,t,...a);
        };
    }""")
    page.locator('#play').tap()
    page.wait_for_function('events.length>=10')
    events=page.evaluate('events.slice(0,10)')
    offsets=[(t,round((x-events[0][1])*80/15)+1) for t,x in events]
    assert [s for t,s in offsets if t==0]==[1,7,9,12],offsets
    assert [s for t,s in offsets if t==1]==[3,5,8,11,13,15],offsets
    tap('with')
    page.wait_for_function('events.slice(10).some(([t,x],i,a)=>t===1 && i>0 && a[i-1][0]===0 && x===a[i-1][1])')
    page.locator('#tempo').tap()
    assert page.evaluate('playing && tempo===110')
    page.locator('#play').tap()
    assert page.evaluate('!playing && !pending.length && voices.size===0')
    assert not errors,errors
    browser.close()
    print('5 widths, offline editing, pauses, blocked slots, no source, original, restore, bad WAV, 2 silent WAVs, timestamps, live change, tempo, stop OK')
