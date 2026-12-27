"""Check the self-contained model against the host --catalog output."""
from pathlib import Path
import io
import os
import sys
import wave
from playwright.sync_api import sync_playwright

html = Path(__file__).with_name('model.html').read_text(encoding='utf-8')
cases = [list(map(int, row.split())) for row in Path(sys.argv[1]).read_text().splitlines()]
assert len(cases) == 6240
with io.BytesIO() as raw:
    with wave.open(raw, 'wb') as w:
        w.setparams((1, 2, 8000, 0, 'NONE', 'NONE'))
        w.writeframes(b'\x11\x01' * 800)
    data = raw.getvalue()


def check(page, width):
    issues = []
    page.on('pageerror', lambda e: issues.append(str(e)))
    page.on('request', lambda r: issues.append(r.url))
    page.set_default_timeout(5000)
    page.set_content(html)
    js, tap = page.evaluate, page.tap
    if width == 320:
        failed = js("""rows=>rows.filter(([s,w,r,k,b,...v])=>
            model(s,w,r,k,b).some((n,i)=>n*100!==v[i]))""", cases)
        assert not failed, failed[:3]
        print('Match on', len(cases), 'bars,', len(cases)*4, 'effective intervals')
    assert js("document.querySelectorAll('.own').length===4 && values(bar).join()==='2,-2,2,-2'")
    tap('#repeat')
    assert js("values(bar).every(v=>v===0) && $('move').disabled")
    tap('#mutate')
    tap('#next')
    assert js("bar===7 && $('grid').children[2].classList.contains('changed')")
    tap('#prev')
    assert js("bar===5 && $('prev').disabled")
    page.select_option('#move', '1')
    assert js("values(bar).join()==='5,-5,5,-5'")
    page.select_option('#range', '2')
    page.select_option('#shape', '5')
    assert js("values(bar).every(n=>n===-2)")
    page.select_option('#key', '5')
    page.select_option('#shape', '6')
    assert js("document.documentElement.scrollWidth<=innerWidth")
    assert js("""[...document.querySelectorAll('button,select,.load')].every(e=>
        e.getBoundingClientRect().height>=48 && e.scrollWidth<=e.clientWidth+1)""")
    page.select_option('#range', '5')
    page.select_option('#key', '9')
    page.select_option('#shape', '3')
    page.set_input_files('#file', dict(name='bad.wav', mimeType='audio/wav', buffer=b'bad'))
    page.wait_for_function("$('status').textContent.includes('2 MB') && $('play').disabled")
    page.set_input_files('#file', dict(name='test.wav', mimeType='audio/wav', buffer=data))
    page.wait_for_function("!$('play').disabled")
    tap('#grid button:nth-child(3)')
    page.wait_for_function('voices.length===1')
    assert js("Math.abs(voices[0].playbackRate.value-2**(5/12))<1e-6")
    tap('#next')
    assert js("!voices.length")
    tap('#play')
    page.wait_for_function('voices.length===16')
    assert js("Math.abs(voices[1].playbackRate.value-2**(-5/12))<1e-6")
    tap('#play')
    assert js("!voices.length && document.documentElement.scrollWidth<=innerWidth")
    assert not issues, issues
    if os.getenv("CAPTURE"):
        page.screenshot(path=str(Path(os.environ["CAPTURE"])/f'scale-{width}.png'),full_page=True)
    print(width, 'OK')


with sync_playwright() as pw:
    with pw.chromium.launch(executable_path=os.getenv('CHROMIUM', '/usr/bin/chromium'),
                            args=['--disable-gpu','--mute-audio']) as browser:
        for width in [320,360,390,591]:
            page = browser.new_page(offline=True, has_touch=True, viewport={'width':width,'height':int(width*2.12)})
            check(page, width)
            page.close()
