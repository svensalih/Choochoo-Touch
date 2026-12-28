'use strict';
const $=id=>document.getElementById(id);
const g=GrooveStudy;
const letters='ABCDE';
const shown=m=>g.rows(m).map(x=>String(x).padStart(2,'0')).join(' ');
const settings={ref:0,rel:0,tempo:0};
const bpm=()=>settings.tempo?110:80, reference=()=>g.refs[settings.ref];
const audio=[null,null],requests=[0,0],voices=new Set(),heard=new Set();
let ctx,playing=false,run=0,next=0,step=0,frame,timer,scheduled,atBar,shownBar,queue=[];
let choices=[],pick=0,original=false,revealed=false,history=[];
const chosen=()=>original?-1:pick;
const label=i=>i<0?'Original':letters[i];
function press(el,b){el.setAttribute('aria-pressed',String(b))}
function status(s){if($('status').textContent!==s)$('status').textContent=s}
function update(){
  [...$('variants').children].forEach((el,k)=>{
    press(el,chosen()===k);
    el.classList.toggle('done',heard.has(k));
    el.setAttribute('aria-label',letters[k]+(heard.has(k)?' spelad':''));
  });
  const ready=audio.every(Boolean);
  $('play').disabled=!ready;
  $('play').textContent=playing?'Stoppa':'Spela';
  press($('original'),original);
  $('vote').disabled=original||revealed||heard.size<choices.length;
  $('tie').disabled=revealed||heard.size<choices.length;
  $('vote').textContent='Behåll '+letters[pick];
  $('reveal').disabled=revealed;
  if(!ready)return;
  if(!playing)status('Valt '+label(chosen())+' · '+heard.size+' av '+choices.length+' spelade');
  else if(shownBar===undefined)status('Startar …');
  else status('Spelar '+label(shownBar)+(shownBar===chosen()?' · '+heard.size+' av '+choices.length+' spelade':' → '+label(chosen())+' vid taktbyte'));
}
function halt(){
  run++;playing=false;clearInterval(timer);cancelAnimationFrame(frame);
  for(const s of voices){try{s.stop()}catch(_){}}
  voices.clear();queue=[];shownBar=undefined;
  for(const el of $('beats').children)el.classList.remove('now');
  update();
}
function sound(track,time,len){
  const node=ctx.createBufferSource(), gain=ctx.createGain();
  const dur=Math.min(len*.92,audio[track].duration);
  node.buffer=audio[track];node.connect(gain);gain.connect(ctx.destination);
  gain.gain.setValueAtTime(.42,time);
  gain.gain.setValueAtTime(.42,time+dur-Math.min(.006,dur*.25));
  gain.gain.linearRampToValueAtTime(0,time+dur);
  voices.add(node);
  node.onended=()=>{voices.delete(node);node.disconnect();gain.disconnect()};
  node.start(time,0,dur);
}
function tick(){
  if(!playing)return;
  const now=ctx.currentTime,dt=15/bpm();
  if(next<now-.03){halt();status('Avbrott. Starta om jämförelsen med Spela.');return}
  while(next<=now+.075){
    if(step===0){scheduled=chosen();queue.push({id:scheduled,time:next})}
    const m=g.own|(scheduled<0?0:choices[scheduled].add);
    if(reference()&g.bit(step))sound(0,next,dt);
    if(m&g.bit(step))sound(1,next,dt);
    step=(step+1)%16; next+=dt;
  }
}
function draw(){
  if(!playing)return;
  const now=ctx.currentTime;
  while(queue.length&&queue[0].time<=now){
    if(shownBar>=0)heard.add(shownBar);
    const x=queue.shift();shownBar=x.id;atBar=x.time;update();
  }
  const pos=shownBar===undefined?-1:Math.floor((now-atBar)*bpm()/15);
  [...$('beats').children].forEach((el,i)=>el.classList.toggle('now',pos===i));
  frame=requestAnimationFrame(draw);
}
$('play').onclick=async()=>{
  if(playing){halt();return}
  const id=++run;
  try{
    await ctx.resume();if(id!==run||document.hidden)return;
    next=ctx.currentTime+.06;step=0;playing=true;update();tick();
    if(playing){timer=setInterval(tick,20);draw()}
  }catch{halt();status('Kunde inte spela. Öppna helst filen i Chrome.')}
};
function round(){
  halt();heard.clear();original=false;revealed=false;pick=0;
  $('results').hidden=true;
  choices=g.suggestions(reference(),settings.rel?-1:1);
  for(let i=choices.length-1;i>0;i--){
    const k=Math.floor(Math.random()*(i+1));[choices[k],choices[i]]=[choices[i],choices[k]];
  }
  $('variants').replaceChildren();
  choices.forEach((v,i)=>{
    const el=document.createElement('button');el.textContent=letters[i];
    el.onclick=()=>{pick=i;original=false;update()};
    $('variants').append(el);
  });
  for(const key of Object.keys(settings))
    [...$(key).children].forEach((el,i)=>press(el,i===settings[key]));
  $('setting').textContent='Grund '+(settings.ref+1)+' · '+(settings.rel?'Follow':'Complement')+' · '+bpm()+' BPM';
  if(!audio.every(Boolean))status('Välj båda ljuden för att lyssna.');
  update();
}
function diagram(add,locked){
  let h='<div class="mini" aria-hidden="true">';
  for(let i=0;i<16;++i){
    h+=locked&g.bit(i)?'<span class="lock">●</span>':add&g.bit(i)?'<span class="add">+</span>':'<span>·</span>';
  }
  return h+'</div>';
}
const why={
  Regular:'Ett nytt slag per taktslag.',
  Random:'Fyra platser ur ett fast slumpval.',
  Euclid:'Alla sex slag sprids så jämnt det går.',
  Independent:'Balans, upprepning och en upptakt utan hänsyn till T1.',
  Complement:'Samma modell som Independent med fördel för lediga platser på T1.',
  Follow:'Samma modell som Independent med fördel för gemensamma slag.'
};
function reveal(vote){
  if(revealed)return;
  const which=vote===0?pick:-1;
  revealed=true;halt();
  let title='Jämför placeringen';
  if(vote!==null){
    const value=which<0?'Ingen favorit':letters[which]+' · '+choices[which].names.join(' / ');
    title='Ditt val · '+value;
    history.push($('setting').textContent+' → '+value);
    $('history').textContent=history.join('\n');
  }
  let html='<h2>'+title+'</h2><p class="readout">T1 · '+shown(reference())+'</p>'+diagram(0,reference())+
    '<p class="sub">På T2 är ● dina egna slag och + de fyra nya. Antalet träffar på T1 gäller enbart de nya slagen.</p>';
  choices.forEach((c,i)=>{
    html+='<div class="item '+(which===i?'picked':'')+'"><b>'+letters[i]+' · '+c.names.join(' / ')+'</b>'+
      diagram(c.add,g.own)+'<div class="readout">+ '+ shown(c.add)+' · '+g.count(c.add&reference())+' på T1</div>'+
      '<small>'+c.names.map(n=>why[n]).join(' ')+'</small></div>';
  });
  $('results').innerHTML=html;$('results').hidden=false;
  $('results').scrollIntoView({block:'start'});
}
$('vote').onclick=()=>reveal(0);$('tie').onclick=()=>reveal(1);$('reveal').onclick=()=>reveal(null);
$('again').onclick=round;$('original').onclick=()=>{original=!original;update()};
for(const key of Object.keys(settings))
  [...$(key).children].forEach((el,i)=>el.onclick=()=>{if(settings[key]!==i){settings[key]=i;round()}});
for(let i=0;i<16;i++){
  const el=document.createElement('span');el.className='beat';$('beats').append(el);
}
document.querySelectorAll('input[type=file]').forEach((el,i)=>el.onchange=async()=>{
  const file=el.files[0];if(!file)return;
  const ticket=++requests[i];audio[i]=null;round();$('f'+i).textContent='Läser …';
  if(file.size>8*1024*1024){$('f'+i).textContent='Över 8 MB';status('Välj ett kortare ljud på högst 8 MB.');return}
  try{
    ctx=ctx||new (window.AudioContext||window.webkitAudioContext)();
    const buf=await ctx.decodeAudioData(await file.arrayBuffer());
    if(ticket!==requests[i])return;
    if(!buf.length)throw Error();
    audio[i]=buf;$('f'+i).textContent=file.name;update();
  }catch{if(ticket===requests[i]){$('f'+i).textContent='Välj igen';status('Kunde inte läsa ljudet. Prova en kort WAV-fil.');}}
});
document.addEventListener('visibilitychange',()=>{if(document.hidden)halt()});
window.addEventListener('pagehide',halt);
round();
