"""Offline local-file checks. Synthesis stays in memory. Speakers are muted."""
import io
import math
import os
import pathlib
import sys
import wave
from playwright.sync_api import sync_playwright


def source(bits=16, channels=1, silent=False):
    data = bytearray()
    for i in range(24000):
        hz = 1 if i < 12000 else 2**(5/12)
        value = 0 if silent else int(sum(math.sin(2*math.pi*f*i*hz/12000) for f in (220,277.18,329.63))*4200)
        for c in range(channels):
            data += ((value if not c else -value) << (bits-16)).to_bytes(bits//8,'little',signed=True)
    stream = io.BytesIO()
    with wave.open(stream, 'wb') as out:
        out.setparams((channels,bits//8,12000,0,'NONE',''))
        out.writeframes(data)
    return dict(name='Lab.wav',mimeType='audio/wav',buffer=stream.getvalue())


def check(page, width):
    errors=[]
    page.on('pageerror',lambda e: errors.append(str(e)))
    page.on('request',lambda r: errors.append(r.url) if not r.url.startswith(('file:','blob:')) else None)
    page.set_default_timeout(6000)
    page.set_content(pathlib.Path(sys.argv[1]).read_text(encoding='utf-8'))
    def wait(expr):
        for _ in range(150):
            if page.evaluate(expr):
                return
            page.wait_for_timeout(20)
        raise AssertionError((expr,page.inner_text('#msg'),errors))
    tap=page.tap
    js=page.evaluate
    for audio in [source(),source(24,2)]:
        page.set_input_files('#file',audio)
        wait('clip && edges.length===3')
        assert js('Math.abs(edges[1]-12000)<=600')
        assert js('document.documentElement.scrollWidth<=innerWidth')
        assert js("Array.from(document.querySelectorAll('button,input,select')).filter(b=>b.clientWidth&&b.id!=='loop').every(b=>b.offsetHeight>=48 && b.scrollWidth<=b.clientWidth+1)")
        tap('#wave',position=dict(x=16,y=40))
        wait('node && node.buffer.length===edges[1]')
        tap('#loop')
        assert js('node.loop')
        tap('#next')
        wait('part===1 && node!==null')
        tap('#play')
        assert js('!node')
        tap('#loop')
        tap('#broad')
        assert js('mode==="broad" && edges.length===3')
        tap('#beat')
        assert js('edges.length===5 && edges[1]===6000')
        page.select_option('#unit','2')
        assert js('edges.length===3')
        page.fill('#one','125')
        page.locator('#one').blur()
        assert js('edges[1]===1500')
        tap('#strict')
        tap('#snap')
        assert js('follow && mode==="strict"')
        if width==390 and os.getenv('SHOT'):
            page.screenshot(path=os.environ['SHOT'],full_page=True)
        page.fill('#start','1.75')
        tap('#analyse')
        assert js('!clip && !node')
        assert 'minst' in page.inner_text('#msg')
        page.fill('#start','0.5')
        tap('#analyse')
        wait('clip && clip.start===6000 && clip.n===18000')
    page.set_input_files('#file',source(16,1,True))
    wait('clip && edges.length===2')
    assert 'Inga snitt' in page.inner_text('#msg')
    tap('#analyse')
    page.set_input_files('#file',dict(name='broken.wav',mimeType='audio/wav',buffer=b'bad'))
    wait('!clip && !task && !source')
    page.wait_for_timeout(120)
    assert js("!node && !clip && $('lab').hidden")
    assert not errors,errors
    print(width, 'offline: WAV 16/24, anti-phase, regions, loop, stop, BPM, anchor, snap, range, silence, replacement, errors OK')


with sync_playwright() as pw:
    with pw.chromium.launch(executable_path=os.getenv('CHROMIUM','/usr/bin/chromium'),
                            args=['--mute-audio','--disable-gpu']) as browser:
        for w,h in [(390,844),(320,700),(450,900),(591,1280)]:
            with browser.new_context(offline=True,has_touch=True,viewport=dict(width=w,height=h)) as context:
                check(context.new_page(),w)
