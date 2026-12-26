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
    assert js("Array.from(document.querySelectorAll('button,input')).every(b=>b.offsetHeight>=48)")
    assert js('hits.map((_,i)=>region(i).f)') == [2880, 7200, 2880, 7200]
    js("$('progress').value=192;draw()")
    assert js('hits.map((_,i)=>region(i).f)') == [1920, 4800, 1920, 4800]
    if width == 390 and os.environ.get('STUDY_SCREENSHOT'):
        page.screenshot(path=os.environ['STUDY_SCREENSHOT'])
    page.tap('#ms')
    assert js('[low,high,region(1).f]') == [20, 60, 1920]
    page.tap('#pct')
    page.tap('#hits button:nth-child(2)')
    assert js('region(slot).f') == 4800
    for i in range(1, 6):
        page.tap('#motion button:nth-child(%d)' % i)
        assert js('mode') == i
    page.tap('#cycle')
    assert js('turn') == 1
    page.tap('#return')
    assert js("!back && $('cycle').disabled")
    page.tap('#return')
    page.locator('#lo').fill('5')
    page.locator('#hi').fill('40')
    page.locator('#hi').blur()
    assert js('[low,high]') == [5, 40]
    page.evaluate("wave.scrollIntoView({block:'center'})")
    rect = page.locator('#wave').bounding_box()
    x = lambda p: rect['x'] + 24 + p * (rect['width'] - 48)
    y = rect['y']
    cdp = page.context.new_cdp_session(page)

    def gesture(kind, points):
        cdp.send('Input.dispatchTouchEvent', dict(type='touch' + kind,
                 touchPoints=[dict(x=x(v), y=y+h, id=i+1) for i, (v, h) in enumerate(points)]))

    for v, delta, h in [(.05, .1, 10), (.4, .2, 140)]:
        gesture('Start', [(v, h)])
        gesture('Move', [(v+delta, h)])
        gesture('End', [])
    assert abs(js('low')-15) < .6 and abs(js('high')-60) < .6, js('[low,high]')
    gesture('Start', [(.3, 70), (.7, 70)])
    gesture('Move', [(.12, 70), (.88, 70)])
    gesture('End', [])
    assert js('width') < .75
    page.tap('#fit')
    assert js('width') == 1
    page.tap('#demo')
    for ch, bits, duration in [(1, 16, 3), (2, 24, 13)]:
        page.set_input_files('#file', sound(ch, bits, duration))
        wait_for('pcm !== null')
        assert js('[pcm.length, total]') == [ch, min(12, duration)*48000]
        page.tap('#split')
        for control in ['plain', 'moved']:
            page.tap('#'+control)
            wait_for('source !== null')
            assert js('source.buffer.length') == js('region(slot).n') - (
                js('region(slot).f') if control == 'moved' else 0)
            page.tap('#stop')
            assert js('source === null')
        page.tap('#demo')
    page.set_input_files('#file', dict(name='bad.wav', mimeType='audio/wav', buffer=b'bad'))
    wait_for("$('msg').textContent.length > 0")
    assert js("!pcm && $('plain').disabled")
    assert not errors, errors
    print(width, 'px: offline layout, motion, touch, pinch, units, WAV buffers and error handling OK')


with sync_playwright() as pw:
    with pw.chromium.launch(executable_path=os.getenv('CHROMIUM', '/usr/bin/chromium'),
                            args=['--mute-audio', '--disable-gpu']) as browser:
        for w, h in [(390, 844), (320, 700), (450, 900), (591, 1280)]:
            with browser.new_context(offline=True, has_touch=True, viewport=dict(width=w, height=h)) as context:
                check(context.new_page(), w)
