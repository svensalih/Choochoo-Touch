"""Inspect rendered HTML in memory, then export a static reading copy."""
from pathlib import Path
import base64
import sys
import fitz
from playwright.sync_api import sync_playwright

doc=Path(sys.argv[1])
with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path='/usr/bin/chromium',
        args=['--disable-gpu','--disable-dev-shm-usage','--disk-cache-size=1','--no-sandbox'])
    examples=[]
    for w,h in [(320,568),(390,844),(720,960),(1024,900)]:
        p=browser.new_page(viewport={'width':w,'height':h})
        errors=[]
        p.on('pageerror',lambda e: errors.append(str(e)))
        p.set_content(doc.read_text())
        assert not errors,errors
        assert p.evaluate("Array.from(document.querySelectorAll('nav a')).every(a=>document.getElementById(a.getAttribute('href').slice(1)))")
        assert p.evaluate("document.documentElement.scrollWidth")<=w
        p.click('#open')
        p.click('#r3')
        assert 'Chop 1 from 01' in p.inner_text('#explain')
        p.select_option('#case','1')
        assert 'Chop 2 from 05' in p.inner_text('#explain')
        p.select_option('#moment','192')
        assert 'Chop 4 from 13' in p.inner_text('#explain')
        p.select_option('#case','2')
        p.select_option('#moment','96')
        assert 'G2 from 01' in p.inner_text('#explain') and '-2 st' in p.inner_text('#explain')
        p.select_option('#case','3')
        assert 'Row has timing' in p.inner_text('#explain')
        p.click('#r4')
        assert 'No source' in p.inner_text('#explain')
        p.select_option('#case','4')
        assert 'Needs Root Note' in p.inner_text('#explain')
        p.select_option('#case','0')
        p.select_option('#moment','48')
        p.click('#r7')
        assert 'Waiting' in p.inner_text('#explain')
        for s in range(5):
            p.select_option('#case',str(s))
            for tick in (48,96,192):
                p.select_option('#moment',str(tick))
                expect=0 if s==4 else 2 if tick==48 else 4
                assert p.locator('#list .added').count()==expect
                assert p.evaluate("document.documentElement.scrollWidth")<=w
                assert p.evaluate("""() => [...document.querySelectorAll('#steps button, select')].every(b=>
                    b.offsetHeight>=48 && b.offsetWidth>=48 && b.scrollWidth<=b.clientWidth)""")
        p.click('#r16')
        p.click('#close')
        assert not p.is_visible('#steps')
        p.click('#open')
        assert p.locator('#r16').get_attribute('aria-pressed')=='true'
        assert p.evaluate("document.querySelector('#list').scrollTop>0")
        p.click('#close')
        assert not errors
        print(w,h,'OK')
        if w==390:
            p.select_option('#case','1')
            p.select_option('#moment','96')
            p.click('#open')
            p.click('#r3')
            p.evaluate('document.querySelector("#list").scrollTop=0')
            if len(sys.argv)>2:
                p.locator('#lab').screenshot(path=sys.argv[2])
            for tick in (96,192):
                p.select_option('#moment',str(tick))
                snap=p.locator('#device').screenshot()
                examples.append('data:image/png;base64,'+base64.b64encode(snap).decode())
    # Add a paper equivalent of the interactive example, with actual renderings.
    p.evaluate('''([a,b])=>{
        const example=document.createElement("section");
        example.innerHTML=`
          <h2>Skiss · Samma steg får ett nytt ljud</h2>
          <p>Så kan <strong>Steps</strong> se ut i Fill. De två utsnitten visar samma valda steg vid två tidpunkter. Här lånar Existing ljud från skrivna rader och Mutation är aktiv.</p>
          <div style="display:grid;grid-template-columns:1fr 1fr;gap:6mm">
            <div><h3>Vid målet</h3><img width="100%" alt="Chop 2 från 05"><p>Chop 2 från rad 05.</p></div>
            <div><h3>Ett varv senare</h3><img width="100%" alt="Chop 4 från 13"><p>Chop 4 från rad 13.</p></div>
          </div>
          <p><strong>+</strong> markerar ett tillagt slag. <strong>Own</strong> betyder att slaget är skrivet av dig. <strong>From</strong> anger vilken rad som levererar ljudet vid den visade tidpunkten.</p>
          <p>Rad 03 ligger kvar på samma plats och nivån är fortfarande 40 procent av källans värde. Bara källan till detta extraslag har bytts. Rulla listan i webbskissen för att se rad 13.</p>
          <p>Detta är utsnitt ur den fristående skissen. Transporten och övriga delar av Evolve visas inte här.</p>`;
        const images=example.querySelectorAll('img');
        images[0].src=a;
        images[1].src=b;
        document.querySelector("main>h2").before(example);
        return Promise.all(Array.from(images, x=>x.decode())).then(()=>true);
    }''',examples)
    footer='<div style="font-size:9px;color:#68472a;width:100%;margin:0 17mm;display:flex;justify-content:space-between"><span>AMBR &nbsp; / &nbsp; EVOLVE &nbsp; · &nbsp; DESIGN OCH ARKITEKTUR</span><span><span class="pageNumber"></span> / <span class="totalPages"></span></span></div>'
    data=p.pdf(format='A4',print_background=True,display_header_footer=True,
        header_template='<span></span>',footer_template=footer,prefer_css_page_size=True)
    browser.close()
pdf=fitz.open(stream=data,filetype='pdf')
print('PDF',len(data),'bytes',len(pdf),'pages')
for i,page in enumerate(pdf):
    txt=page.get_text()
    print(i+1,len(txt),txt[:24].replace('\n',' '),round(max((b[3] for b in page.get_text('blocks') if b[1]<790),default=0)))
assert len(pdf)==12 and len(pdf[1].get_images())==2
assert all(len(p.get_text())>650 for p in pdf)
assert '90 av 670' in pdf[7].get_text()
doc.with_suffix('.pdf').write_bytes(data)
