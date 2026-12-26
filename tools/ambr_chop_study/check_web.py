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

    assert js('document.documentElement.scrollWidth <= innerWidth')
    assert js("Array.from(document.querySelectorAll('button,input,select')).every(b=>!b.offsetWidth||b.offsetHeight>=48)")
    plans = 'rows.map((_,i)=>plan(i))'
    first = js(plans)
    assert len(first) == 4 and all(0 <= p['idx'] < 8 for p in first)
    page.tap('#next')
    assert first != js(plans)
    page.tap('#cycle')
    same = js(plans)
    page.tap('#next')
    assert same == js(plans)
    page.tap('#turn')
    assert same != js(plans)
    page.tap('#freeze')
    saved = js(plans)
    page.tap('#next')
    page.tap('#turn')
    assert saved == js(plans) and js("$('free').disabled")
    page.tap('#freeze')
    page.select_option('#count', '128')
    page.fill('#lo','128')
    page.locator('#lo').blur()
    assert all(p['idx']==127 for p in js(plans))
    assert js('document.documentElement.scrollWidth <= innerWidth')
    page.tap('#reset')
    if width == 390 and os.environ.get('STUDY_SCREENSHOT'):
        page.evaluate("window.scrollTo(0,0)")
        page.screenshot(path=str(Path(os.environ['STUDY_SCREENSHOT'])/'all.png'))
    page.tap('#free')
    assert all(p['b']-p['a']==18000 for p in js(plans))
    if width == 320 and os.environ.get('STUDY_SCREENSHOT'):
        page.evaluate("window.scrollTo(0,0)")
        page.screenshot(path=str(Path(os.environ['STUDY_SCREENSHOT'])/'free.png'))
    page.tap('#ms')
    assert js('len') == 375000
    page.tap('#beats')
    assert js('len') == 480
    page.evaluate("wave.scrollIntoView({block:'center'})")
    rect = page.locator('#wave').bounding_box()
    cdp = page.context.new_cdp_session(page)

    def gesture(kind, points):
        cdp.send('Input.dispatchTouchEvent', dict(type='touch'+kind, touchPoints=[
            dict(x=rect['x']+24+p*(rect['width']-48), y=rect['y']+h, id=1) for p,h in points]))

    for v, delta, h in [(0, .25, 10), (1, -.25, 140)]:
        gesture('Start', [(v,h)])
        for k in range(1,7):
            page.wait_for_timeout(24)
            gesture('Move', [(v+delta*k/6,h)])
        page.wait_for_timeout(80)
        gesture('End', [])
    assert abs(js('from/total')-.25)<.01 and abs(js('to/total')-.75)<.01
    cdp.detach()
    page.wait_for_timeout(350)
    js("$('motion').scrollIntoView({block:'center'})")
    for i in range(1,6):
        page.tap('#motion button:nth-child(%d)' % i)
        assert js('mode') == i, (i, js('[mode,!!frozen,document.activeElement.innerText.slice(0,40)]'),errors)
        assert all(p['a']>=js('from') and p['b']<=js('to') for p in js(plans))
    page.fill('#length', '16')
    page.locator('#length').blur()
    assert js("!!$('notice').textContent && plan(0).b===to && plan(0).a===from")
    page.tap('#reset')
    for ch, bits, duration in [(1,16,5),(2,24,3)]:
        page.set_input_files('#file',sound(ch,bits,duration))
        wait_for('pcm && total==='+str(duration*48000))
        assert js('[pcm.length, total]') == [ch,duration*48000]
        for btn in ['slices','free']:
            page.tap('#'+btn)
            page.tap('#four')
            wait_for('playing.length===4')
            assert js('playing.map(s=>s.buffer.length)') == [min(36000,p['b']-p['a']) for p in js(plans)]
            page.tap('#stop')
            assert js('!playing.length')
            page.tap('#one')
            wait_for('playing.length===1')
            assert js('playing[0].buffer.length===plan(0).b-plan(0).a')
            page.tap('#stop')
    page.set_input_files('#file',dict(name='bad.wav', mimeType='audio/wav', buffer=b'bad'))
    wait_for("$('msg').textContent.length > 0")
    assert js("pcm && !$('one').disabled")
    assert not errors, errors
    print(width, 'px: offline layout, 128, motion, touch, freeze, tempo, WAV scheduling, stop and bad file OK')


with sync_playwright() as pw:
    with pw.chromium.launch(executable_path=os.getenv('CHROMIUM', '/usr/bin/chromium'),
                            args=['--mute-audio', '--disable-gpu']) as browser:
        for w, h in [(390, 844), (320, 700), (450, 900), (591, 1280)]:
            with browser.new_context(offline=True, has_touch=True, viewport=dict(width=w, height=h)) as context:
                check(context.new_page(), w)
