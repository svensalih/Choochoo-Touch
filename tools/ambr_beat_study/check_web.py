"""Local Chromium smoke test. No network or audio output is required."""
import io
import os
from pathlib import Path
import wave
from playwright.sync_api import sync_playwright


def sound(channels, bits, duration):
    stream = io.BytesIO()
    with wave.open(stream, 'wb') as out:
        out.setparams((channels, bits // 8, 48000, 0, 'NONE', ''))
        out.writeframes(bytes(48000 * duration * channels * (bits // 8)))
    return dict(name='silent.wav', mimeType='audio/wav', buffer=stream.getvalue())


def check(page, width):
    errors = []
    page.on('pageerror', lambda e: errors.append(str(e)))
    page.on('request', lambda r: errors.append(r.url) if not r.url.startswith('file:') else None)
    page.set_default_timeout(4000)
    page.set_content(Path(__file__).with_name('model.html').read_text(encoding='utf-8'))
    js = page.evaluate

    def wait_for(expression):
        for _ in range(150):
            if js(expression):
                return
            page.wait_for_timeout(16)
        raise AssertionError((expression, js("$('msg').textContent"), errors))

    def tap(key):
        page.tap('#'+key)

    def set_value(key, v):
        page.fill('#'+key, str(v))
        page.locator('#'+key).blur()

    assert js("document.documentElement.scrollWidth <= innerWidth")
    assert js("Array.from(document.querySelectorAll('button,input')).every(b=>b.offsetHeight>=48 && b.scrollWidth<=b.clientWidth+1)")
    assert js("count()===16 && plan(0).b-plan(0).a===24000")
    assert '250 ms' in page.inner_text('#info')
    if width == 390 and os.environ.get('STUDY_SCREENSHOT'):
        page.screenshot(path=str(Path(os.environ['STUDY_SCREENSHOT'])/'model.png'),full_page=True)
    for i, n in enumerate((64,32,16,8,4,2)):
        page.locator('#grid button').nth(i).tap()
        assert js("count()")==n
        for j in range(5):
            page.locator('#motion button').nth(j).tap()
            assert js("plans.every(p=>p.a>=0 && p.a<p.b && p.b<=total)")
            if j==1:
                last=-1
                for _ in range(3):
                    for k in js("plans.map(r=>r.k)"):
                        assert k != last
                        last=k
                    tap("next")
    tap("reset")
    original=js("plans")
    set_value("project",160)
    assert original==js("plans") and '375 ms' in page.inner_text("#info")
    tap("half")
    assert js("source===60000 && bpm===1600 && count()===8")
    tap("twice")
    tap("copy")
    assert js("source===120000 && bpm===1200 && count()===16")
    tap("freeze")
    tap("next")
    set_value("project",80)
    assert js("plans")==original and js("$('src').disabled")
    tap("freeze")
    assert js("plans")!=original
    set_value("offset",137)
    assert js("offset===6576 && count()===15")
    page.locator("#wave").scroll_into_view_if_needed()
    box=page.locator("#wave").bounding_box()
    page.touchscreen.tap(box['x']+box['width']/2,box['y']+50)
    assert js("Math.abs(offset/total-.5)<.004")
    page.mouse.move(box['x']+24, box['y']+40)
    page.mouse.down()
    page.mouse.move(box['x']+box['width']-22,box['y']+40,steps=6)
    page.mouse.up()
    assert js("count()===0 && $('freeze').disabled")
    tap('reset')
    for channels,bits in ((1,16),(2,24)):
        page.set_input_files('#file',sound(channels,bits,4))
        wait_for("pcm && pcm.length==="+str(channels))
        assert js("total===192000 && count()===8")
        tap('four')
        wait_for("playing.length===4")
        assert js("playing.every(s=>s.buffer.length===24000)")
        tap('stop')
        set_value("project",160)
        tap('four')
        wait_for("playing.length===4")
        assert js("playing.every(s=>s.buffer.length===18000)")
        tap('stop')
        tap('one')
        wait_for("playing.length===1")
        assert js("playing[0].buffer.length===24000")
        tap('stop')
        assert js("!playing.length")
    page.set_input_files('#file',dict(name='bad.wav', mimeType='audio/wav', buffer=b'bad'))
    wait_for("$('msg').textContent.length > 0")
    assert js("pcm && !$('one').disabled")
    assert not errors,errors
    print(width, 'px: offline layout, 6 grids, 5 motions, tempo, anchor, freeze, PCM scheduling, stop and invalid file OK')


with sync_playwright() as pw:
    with pw.chromium.launch(executable_path=os.getenv('CHROMIUM', '/usr/bin/chromium'),
                            args=['--mute-audio', '--disable-gpu']) as browser:
        for w, h in [(390, 844), (320, 700), (450, 900), (591, 1280)]:
            with browser.new_context(offline=True, has_touch=True, viewport=dict(width=w, height=h)) as context:
                check(context.new_page(), w)
