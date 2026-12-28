// A two-note exercise. Both plans come from the C++ probe, including fallback.
const el=id=>document.getElementById(id);
const notes=['A2','B2','C3','D3','E3','F3','G3','A3'];
const steps=[0,2,3,5,7,8,10,12];
const names=['G2','A2','B2','C3','D3','E3','F3','G3','A3','B3'];
const number=v=>names[[-2,...steps,14].indexOf(v)];
for(const id of ['left','right']) {
  notes.forEach((v,i)=>el(id).add(new Option(v,i)));
}
el('right').value=2;
let synth, sample, generation=0, voices=[];
function stop(){
  for(const source of voices) source.stop();
  voices=[];
}
function current(){
  const a=+el('left').value, b=+el('right').value;
  const [near,connect,why]=data[16*a+2*b+Number(el('seed').value)];
  return [steps[a],steps[b],steps[a]+near/100,steps[a]+connect/100,why];
}
function draw(){
  stop();
  const [a,b,n,c,r]=current();
  const y=k=>136-118*(k+2)/16;
  const path=k=>'M37 '+y(a)+' L150 '+y(k)+' L263 '+y(b);
  el('base').setAttribute('d',path(n));
  el('guided').setAttribute('d',path(c));
  for (const [id,v] of [['a',a],['b',b],['c',c]]) el(id).setAttribute('cy',y(v));
  el('d').setAttribute('y',y(n)-4);
  el('n').textContent=[a,n,b].map(number).join(' → ');
  el('g').textContent=[a,c,b].map(number).join(' → ');
  el('reason').textContent=[
    'Tonerna ligger bredvid varandra i skalan. Near behålls.',
    'Samma start och slut. Near väljer redan en grannton.',
    number(c)+' är den enda skaltonen mellan dina toner.',
    number(c)+' är första steget mot '+number(b)+'. Det finns fler skaltoner på vägen.'
  ][r]+(n===c ? ' Samma resultat.':' Mittennoten ändras.');
}
for (const id of ['left','right','seed']) el(id).onchange=draw;
draw();
el('file').onchange=async()=>{
  const token=++generation, file=el('file').files[0];
  stop();
  sample=null;
  el('near').disabled=el('connect').disabled=true;
  el('message').textContent='Ingen fil vald.';
  if(!file) return;
  if(file.size>8*1024*1024){
    el('message').textContent='Välj en kort ljudfil under 8 MB.';
    return;
  }
  try{
    synth??=new AudioContext();
    el('message').textContent='Läser ljudet…';
    const decoded=await synth.decodeAudioData(await file.arrayBuffer());
    if(token!==generation) return;
    if(decoded.duration<0.025) throw new Error();
    sample=decoded;
    el('message').textContent=file.name;
    el('near').disabled=el('connect').disabled=false;
  }catch{
    if(token===generation) el('message').textContent='Kunde inte läsa ljudet. Prova en kort WAV-fil.';
  }
};
async function play(guided){
  try{
    await synth.resume();
    stop();
    if(!sample) return;
    const [a,b,n,c]=current();
    const start=synth.currentTime+0.035;
    [a,guided?c:n,b].forEach((pitch,i)=>{
      const source=synth.createBufferSource(), gain=synth.createGain();
      const ratio=2**(pitch/12), t=start+i*.375, duration=Math.min(.33,sample.duration/ratio);
      source.buffer=sample;
      source.playbackRate.value=ratio;
      source.connect(gain).connect(synth.destination);
      gain.gain.setValueAtTime(0,t);
      gain.gain.linearRampToValueAtTime(.42,t+.002);
      gain.gain.setValueAtTime(.42,t+duration*.8);
      gain.gain.linearRampToValueAtTime(0,t+duration);
      source.start(t);
      source.stop(t+duration);
      voices.push(source);
    });
  }catch{el('message').textContent='Kunde inte starta ljudet i den här webbläsaren.';}
}
el('near').onclick=()=>play(false);
el('connect').onclick=()=>play(true);
window.addEventListener('pagehide',stop);
