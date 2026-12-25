"""Generate one portable Swedish report + silent model. Requires pandoc."""
from pathlib import Path
import html
import re
import subprocess
import sys

here = Path(__file__).resolve().parent
report = (here.parents[1] / "docs/AMBR_HISTORY.md").read_text()
model = (here / "model.html").read_text()
report = report[report.index('## Ett konkret'):]
report = re.sub(r'\[([^]]+)\]\(([^)]+)\)',lambda m: m[1]+' (`'+m[2].split('/')[-1]+'`)',report)
body = subprocess.check_output(['pandoc','-f','gfm','-t','html5'],input=report.encode()).decode()
raw = html.escape((here / "results.txt").read_text())
summary = '''<details id="study"><summary>Öppna hela förstudien</summary>
<small>Preview 25a · d23cfb3f · Linux · High</small>'''
summary += body + f'''<details><summary>Mätvärden från motorprovet</summary>
<pre style="font-size:.84rem;white-space:pre-wrap">{raw}</pre></details></details>'''
Path(sys.argv[1]).write_text(model.replace('<!-- REPORT -->',summary))
