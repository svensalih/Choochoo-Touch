"""Bundle the portable study using the existing local WAV/FFT implementation."""
import pathlib
import sys
base = pathlib.Path(__file__).parent
key = (base.parent / 'ambr_key_study/model.html').read_text()
def extract(start, end):
    return key[key.index(start):key.index(end, key.index(start))]

core = extract('function fft(', 'function rank(') + (base / 'analysis.js').read_text()
reader = "const rateMin=8000, rateMax=192000;\n"+extract('async function wav(', '</script>')
if sys.argv[1] == '--core':
    print(core)
else:
    page = (base / 'model.html').read_text()
    pathlib.Path(sys.argv[1]).write_text(page.replace('/*core*/',core).replace('/*reader*/',reader))
