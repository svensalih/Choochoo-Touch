'use strict';
const byId=id=>document.getElementById(id);
const scene=byId('scene'),progress=byId('progress'),depth=byId('depth');
const auto=byId('auto'),play=byId('play'),bypass=byId('bypass'),pattern=byId('pattern');
const choices=[...document.querySelectorAll('[data-mode]')];
const pad=x=>String(x).padStart(2,'0');
const marks=[[1,5,9,13],[3,7,11,15],[1,7,13]];
let mode=0,dry=false;
function frame(index,kind,amount,pos,skip=false){
  const events=scenes[index];
  const extra=events.filter(x=>x[1]).length;
  const accent=step=>marks[kind].includes(step);
  const accented=events.filter(x=>accent(x[0]));
  const first=Math.min(...accented.map(x=>x[1]));
  const active=Math.round(extra*pos);
  const q=first===0 ? 0 : (first-.5)/extra;
  const mixed=accented.length>0 && accented.length<events.length;
  const db=skip || !mixed || pos<=q ? 0 : 12*amount/100*(pos-q)/(1-q);
  const hits=events.filter(x=>x[1]<=active).map(([step,rank,source,input])=>{
    const strong=accent(step);
    const gain=strong ? 1:10**(-db/20);
    return {step,rank,source,input,strong,gain,level:gain*input};
  });
  return {hits,db,mixed,q};
}
function live(pos){
  return frame(scene.selectedIndex,mode,Number(depth.value),pos,dry);
}
const nodes=[];
for(let i=1;i<=16;i++){
  const el=document.createElement('div');
  el.innerHTML='<span></span><i><b></b><em></em></i><small>'+pad(i)+'</small>';
  pattern.appendChild(el);
  nodes.push(el);
}
function show(pos=Number(progress.value)/100,step=0){
  const {hits,db,mixed,q}=live(pos);
  const accented=hits.filter(h=>h.strong);
  const list=accented.map(h=>pad(h.step)).join(' · ');
  const info=dry?'Bypass · Accent är av.':!mixed?'Ingen nivåskillnad. Prova en annan betoning.':
    pos<=q && q>0?'Väntar på första betonade extraslaget.':
    'Betonade steg '+list;
  byId('status').textContent=info;
  pattern.setAttribute('aria-label',hits.map(h=>pad(h.step)+' nivå '+Math.round(h.level)+(h.strong?' betonad':'')).join(', '));
  nodes.forEach((el,i)=>{
    const h=hits.find(x=>x.step===i+1);
    el.className=(h?'hit ':'')+(h?.strong?'marked ':'')+(i+1===step?'now':'');
    el.querySelector('span').textContent=h ? (h.rank?'+':'')+(h.strong?'▲':''):'';
    el.querySelector('b').style.height=(h ? 100*h.level/127:0)+'%';
    el.querySelector('em').style.bottom=(h ? 100*h.input/127:0)+'%';
    el.title=h ? 'Steg '+pad(h.step)+' från '+pad(h.source)+' · '+Math.round(h.input)+' → '+Math.round(h.level):'Paus';
  });
  byId('amount').textContent=depth.value+' % · '+(db>0?'−':'')+db.toFixed(1).replace('.',',')+' dB';
  byId('phase').textContent=Math.round(100*pos)+' % · '+hits.length+' slag';
  choices.forEach((el,i)=>el.setAttribute('aria-pressed',String(i===mode)));
  bypass.setAttribute('aria-pressed',String(dry));
}
let context,buffer,timer,next,beat,generation=0,loading=0;
const pending=new Set();
function stop(){
  generation++;clearInterval(timer);timer=null;
  for (const source of pending) source.stop();
  pending.clear();play.textContent='Spela';progress.disabled=false;show();
}
function reset(){if(timer && auto.checked) progress.disabled=true;else progress.disabled=false;show();}
choices.forEach((el,i)=>el.onclick=()=>{mode=i;dry=false;reset();});
bypass.onclick=()=>{dry=!dry;reset();};
scene.onchange=depth.oninput=progress.oninput=reset;
auto.onchange=()=>{beat=0;reset();};
function sound(hit,time){
  const voice=context.createBufferSource(),gain=context.createGain();
  voice.buffer=buffer;
  const end=time+Math.min(.18,buffer.duration);
  const level=.45*hit.level/127;
  gain.gain.setValueAtTime(level,time);
  gain.gain.setValueAtTime(level,Math.max(time,end-.006));
  gain.gain.linearRampToValueAtTime(0,end);
  voice.connect(gain);gain.connect(context.destination);
  pending.add(voice);
  voice.onended=()=>{pending.delete(voice);voice.disconnect();gain.disconnect();};
  voice.start(time,0,end-time);
}
function schedule(){
  const now=context.currentTime;
  const seconds=60/80/4;
  if(next<now) next=now+.015;
  if(next>now+.055) return;
  const index=beat%16+1;
  const pos=auto.checked ? 1-Math.abs(1-beat%128/64):Number(progress.value)/100;
  const hit=live(pos).hits.find(x=>x.step===index);
  if(hit) sound(hit,next);
  const token=generation;
  setTimeout(()=>{
    if(token!==generation) return;
    if(auto.checked) progress.value=Math.round(pos*100);
    show(auto.checked?pos:Number(progress.value)/100,index);
  },(next-now)*1000);
  next+=seconds;beat++;
}
byId('file').onchange=async e=>{
  const file=e.target.files[0];if(!file) return;
  const token=++loading;
  stop();play.disabled=true;buffer=null;
  const status=byId('message');
  if(file.size>4000000){status.textContent='Välj en fil under 4 MB.';return;}
  try{
    status.textContent='Läser ljudet lokalt …';
    context??=new AudioContext();
    const decoded=await context.decodeAudioData(await file.arrayBuffer());
    if(token!==loading) return;
    if(!(decoded.duration>0)) throw new Error();
    buffer=decoded;
    status.textContent=file.name+' · 80 BPM';
    play.disabled=false;
  }catch(err){
    if(token===loading) status.textContent='Kunde inte öppna ljudet. Prova en kort WAV-fil i Chrome.';
  }
};
play.onclick=async()=>{
  if(timer){stop();return;}
  if(!buffer) return;
  const token=++generation;
  try{
    await context.resume();
    if(token!==generation) return;
    beat=0;next=context.currentTime+.025;
    play.textContent='Stoppa';progress.disabled=auto.checked;
    timer=setInterval(schedule,20);schedule();
  }catch(err){stop();byId('message').textContent='Ljuduppspelning är inte tillgänglig här.';}
};
document.addEventListener('visibilitychange',()=>{if(document.hidden)stop();});
window.addEventListener('pagehide',stop);
show();
