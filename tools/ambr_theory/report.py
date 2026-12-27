"""Render the study with Pandoc. No network services, files or scripts at runtime."""
from pathlib import Path
import re, subprocess, sys
base = Path(__file__).resolve().parent
doc = base.parents[1] / 'docs/AMBR_MUSIC_THEORY.md'
body = subprocess.check_output(['pandoc', '-f', 'gfm', '-t', 'html5', '--wrap=none', doc], text=True)
assert '<!--PROV-->' in body
body = body.replace('<!--PROV-->', (base/'try.html').read_text())
chapters=re.findall(r'<h2 id="([^"]+)">([^<]+)</h2>',body)
assert len(chapters)==14
index='<nav><a href="#lab">Prova rytmerna</a><details><summary>Innehåll</summary>'+''.join(
    f'<a href="#{ref}">{title}</a>' for ref,title in chapters)+'</details></nav>'
body=body.replace('</h1>','</h1>'+index,1)
scripts = (base/'model.js').read_text() + '\n' + (base/'try.js').read_text()
style = (base/'report.css').read_text()
Path(sys.argv[1]).write_text(f'''<!doctype html>
<html lang="sv"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>AMBR · Hur väljer Evolve nästa slag?</title><style>{style}</style>
<main><header>AMBR &nbsp; / &nbsp; POCKET TRACKER &nbsp; · &nbsp; FÖRSTUDIE</header>{body}
</main><script>{scripts}</script></html>''')
