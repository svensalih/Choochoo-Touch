"""Build the offline report from the reviewed cases. Needs Python 3 and Pandoc."""
from pathlib import Path
import json
import re
import subprocess
import sys
here = Path(__file__).resolve().parent
document = here.parents[1] / 'docs/AMBR_EVOLVE_DESIGN.md'
body = subprocess.check_output(['pandoc','-f','gfm','-t','html5','--wrap=none',document], text=True)
chapters = re.findall(r'<h2 id="([^"]+)">([^<]+)</h2>',body)
menu = '<nav><a href="#lab">Prova Steps</a><details><summary>Innehåll</summary>' + ''.join(
    f'<a href="#{ref}">{title}</a>' for ref,title in chapters) + '</details></nav>'
body = body.replace('</h1>','</h1>'+menu,1)
assert '<!--STEPS-->' in body
body = body.replace('<!--STEPS-->', (here/'try.html').read_text())
data = [[int(x) for x in line.split()] for line in (here/'cases.txt').read_text().splitlines()]
assert len(data)==240 and all(len(v)==10 for v in data)
assert {(s,t,i) for s,t,i,*_ in data}=={(s,t,i) for s in range(5) for t in (48,96,192) for i in range(1,17)}
out = Path(sys.argv[1])
out.write_text(f'''<!doctype html>
<html lang="sv"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>AMBR · Så kan Evolve förklara ett slag</title>
<style>{(here/'study.css').read_text()}</style>
<main><header>AMBR &nbsp; / &nbsp; DESIGN OCH ARKITEKTUR</header>{body}</main>
<script>const data={json.dumps(data)};
{(here/'try.js').read_text()}</script></html>''')
