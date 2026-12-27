"""Check rendered content in memory and make a static, paginated companion."""
from pathlib import Path
import sys
import fitz
from playwright.sync_api import sync_playwright
file=Path(sys.argv[1])
with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path='/usr/bin/chromium',
        args=['--disable-gpu','--disable-dev-shm-usage','--disk-cache-size=1','--no-sandbox'])
    p=browser.new_page()
    errors=[]
    p.on('pageerror', lambda e: errors.append(str(e)))
    for w in [320,390,720,1024]:
        p.set_viewport_size(dict(width=w,height=760))
        p.set_content(file.read_text())
        assert not errors, errors
        assert p.evaluate('document.documentElement.scrollWidth')<=w
        assert p.locator('#cells button').count()==16
        assert 'Exakt' in p.inner_text('#verdict')
        assert 'från steg 01' in p.inner_text('#answer')
        p.click('summary')
        assert p.locator('nav a').count()==15
        assert p.evaluate("Array.from(document.querySelectorAll('nav a')).every(a=>document.getElementById(a.getAttribute('href').slice(1)))")
        assert p.evaluate('document.documentElement.scrollWidth')<=w
        p.click('summary')
        p.click('nav>a')
        p.click('[data-p="2"]')
        assert 'Anpassat' in p.inner_text('#verdict')
        p.click('[data-p="3"]')
        assert 'jämnare' in p.inner_text('#verdict')
        p.click('[data-p="1"]')
        p.locator('#rise').press('Home')
        assert p.locator('.new').count()==0
        p.locator('#rise').press('End')
        assert p.locator('.new').count()==8
        p.select_option('#why','0')
        assert 'själv' in p.inner_text('#answer')
        p.click('#cells button:last-child')
        p.click('#cells button:first-child')
        assert p.locator('#goal').is_disabled()
        p.click('[data-p="1"]')
        assert p.input_value('#goal')=='5'
        p.locator('#goal').press('End')
        assert p.locator('.new').count()==30
        assert p.evaluate('document.documentElement.scrollWidth')<=w
        print(w,'OK')
    assert not errors
    footer='<div style="font-size:9px;color:#68472a;width:100%;margin:0 17mm;display:flex;justify-content:space-between"><span>AMBR &nbsp; / &nbsp; MUSIKTEORETISK FÖRSTUDIE &nbsp; · &nbsp; 38a</span><span><span class="pageNumber"></span> / <span class="totalPages"></span></span></div>'
    data=p.pdf(format='A4',print_background=True,display_header_footer=True,
        header_template='<span></span>',footer_template=footer,prefer_css_page_size=True)
    browser.close()
doc=fitz.open(stream=data,filetype='pdf')
print('PDF',len(data),'bytes',len(doc),'pages')
for i,page in enumerate(doc):
    txt=page.get_text()
    print(i+1,len(txt),txt[:32].replace('\n',' '),round(max((b[3] for b in page.get_text('blocks') if b[1]<790),default=0)))
assert len(doc)==15
assert all(len(p.get_text())>900 for p in doc)
assert sum(len(p.get_links()) for p in doc)>=20
file.with_suffix('.pdf').write_bytes(data)
