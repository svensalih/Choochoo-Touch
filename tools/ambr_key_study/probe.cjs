// Run the exact analysis code from the standalone study. Synthetic spectra
// only. Nothing here loads a recording or writes playable music.
'use strict';
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const html=fs.readFileSync(__dirname+'/model.html','utf8');
const lib=html.split('<script id="analysis">')[1].split('</script>')[0];
const {layout,spectrum,infer,wav}=vm.runInNewContext(lib+'\n;({layout,spectrum,infer,wav})',{Math,Array,Float64Array,Float32Array,DataView,Uint8Array});
const baseScale=[0,2,4,5,7,9,11], altScale=[0,2,3,5,7,8,10];
function random(seed) {
  return ()=>((seed=(Math.imul(seed,1664525)+1013904223)>>>0)/4294967296);
}
function tones(freq,rms) {
  return freq.map((f,i)=>[f,rms[i]]);
}
// Stationary, simultaneous partials in each independent analysis window.
// Vary their salience. Order of windows does not encode a melody.
function band(id,i,kind) {
  const scale=id>=12 ? altScale:baseScale;
  const rand=random((id+1)*3571+i*271+29);
  return scale.flatMap((deg,j)=>{
    const db=kind==='weakTonic' ? [1,.9,.95,1,1.1,.95,.9][j] :
      kind==='dominant' ? [1,.5,.75,.35,1.9,.45,.3][j] :
      kind==='relative' ? (j===(id>=12?2:5)?2.4:.6) :
      [1.7,.48,1,.6,1.18,.5,.32][j];
    const amp=.085*db*(.12+rand()**1.3);
    const hz=220*Math.pow(2,(id%12+deg-9+(kind==='detuned'?.28:kind==='shifted'?.56:0))/12);
    if(kind==='overtones') return [[hz,amp],[hz*2,amp*.7],[hz*3,amp*.44],[hz*4,amp*.22]];
    return [[hz,amp]];
  });
}
function frame(signal,rate,seed,noise=0,stereo=false) {
  const size=Math.round(rate*.2), x=new Float32Array(size),rand=random(seed);
  if(noise) for(let i=0;i<size;i++) x[i]=noise*(rand()*2-1);
  for(const [hz,amp] of signal) {
    const w=2*Math.PI*hz/rate, coeff=2*Math.cos(w);
    let v=amp*Math.sin(w),u=0;
    for(let i=0;i<size;i++) {
      x[i]+=v;
      const next=coeff*v-u;
      u=v;v=next;
    }
  }
  return stereo?[x,x.map(v=>-v)]:[x];
}
function sample(id,kind='base',n=20,rate=12000){
  return Array.from({length:n},(_,i)=>spectrum(
    frame(band(id,i,kind),rate,id*10000+i,kind==='noise'?.16:0,kind==='anti'),rate));
}
function inspect() {
  let ties=0;
  console.log('fixture       n  raw1  suggest  offRef  uncertain  abstain  pair  anyShown');
  for(const kind of ['base','detuned','overtones','noise','anti','weakTonic','dominant','relative','shifted']) {
    let first=0,third=0,single=0,hit=0,unsure=0,pair=0;
    for(let ref=0;ref<24;ref++) {
      const result=infer(sample(ref,kind));
      const {state,picks=[]}=result;
      if (result.ranking?.[0].id===ref) first++;
      if (picks.slice(0,2).includes(ref)) pair++;
      if (picks.includes(ref)) third++;
      if (state==='suggest') {single++;if(result.ranking[0].id===ref) hit++;}
      if (state==='uncertain') unsure++;
      if(kind==='shifted') assert.equal(state,'tuning');
      if(kind==='relative') assert.equal(result.ranking[0].id,ref<12 ? 12+(ref+9)%12:(ref+3)%12);
      if(kind==='base'){
        assert.equal(result.ranking[0].id,ref);
        assert(picks.slice(0,2).includes(ref));
        const r=result.ranking.slice().sort((x,y)=>y.inside-x.inside);
        if(Math.abs(r[0].inside-r[1].inside)<1e-10) ties++;
      }
    }
    console.log(kind.padEnd(13),[24,first,single,single-hit,unsure,24-single-unsure,pair,third].join('  '));
  }
  assert.equal(ties,24);
  console.log('Ties on best binary scale coverage:',ties,'of 24');
  const run=(sig,noise=0)=>Array.from({length:20},(_,i)=>spectrum(frame(sig,12000,i,noise),12000));
  const chord=tones([261.626,329.628,391.995],[.15,.12,.13]);
  const controls={
    short:sample(0).slice(0,5),silence:run([]),noise:run([],.22),
    singleTone:run([[440,.22]]),stationaryTriad:run(chord),
    loudBass:run(chord.concat([[110,.45]])),
    antiPhase:sample(14,'anti'),
    twoSections:sample(0).concat(sample(6)),
    equalChromatic:run(Array.from({length:12},(_,i)=>[220*2**(i/12),.04])),
    percussive:Array.from({length:20},(_,i)=>{
      const [x]=frame([],12000,713+i,.4);
      for(let j=0;j<x.length;j++) x[j]*=Math.exp(-j/280);
      return spectrum([x],12000);
    }),
    relativeTie:Array.from({length:20},(_,i)=>spectrum(frame(
      baseScale.map((d,j)=>[220*2**(d/12),.08*(j===0||j===5 ? 2 : .1+((i*3+j)%5)*.49)]),12000,i),12000)),
    flatRelative:Array.from({length:20},(_,i)=>spectrum(frame(
      baseScale.map((d,j)=>[220*2**(d/12),.08*(j===0||j===5 ? 2 : 1+((i*3+j)%5)*.24)]),12000,i),12000))
  };
  for (const [name,frames] of Object.entries(controls)) {
    const {state,picks=[]}=infer(frames);
    console.log(name.padEnd(18),state,picks.join(',')||'-');
    if(name!=='antiPhase' && name!=='relativeTie')assert.equal(picks.length,0,name);
    if(name==='antiPhase')assert(picks.includes(14));
    if(name==='relativeTie')assert.equal(state,'uncertain');
  }
  for(const rate of [8000,16000,22050,44100,48000,96000,192000]) {
    const result=infer(sample(14,'base',20,rate));
    console.log(rate,'Hz D minor',result.state,(result.picks||[]).join(','));
    assert(result.picks.includes(14));
    for(const seconds of [.1,.2,1.59,1.6,1.61,8,12,120,3600]) {
      const len=Math.floor(rate*seconds);
      const spans=layout(rate,len);
      assert(spans.length<=40);
      spans.forEach((s,i)=>assert(s.start>=0 && s.start+s.size<=len &&
        (!i || s.start>=spans[i-1].start+spans[i-1].size)));
    }
  }
}
function fixture(bits,channels) {
  const rate=48000,stride=channels*bits/8,len=rate*4;
  const b=Buffer.alloc(44+len*stride);
  b.write('RIFF');b.writeUInt32LE(b.length-8,4);b.write('WAVEfmt ',8);
  b.writeUInt32LE(16,16);b.writeUInt16LE(1,20);b.writeUInt16LE(channels,22);
  b.writeUInt32LE(rate,24);b.writeUInt32LE(rate*stride,28);b.writeUInt16LE(stride,32);
  b.writeUInt16LE(bits,34);b.write('data',36);b.writeUInt32LE(len*stride,40);
  for(let i=0,p=44;i<20;i++) {
    const [x]=frame(band(14,i,'base'),rate,i);
    for(const z of x)for(let k=0;k<channels;k++,p+=bits/8)
      b.writeIntLE(Math.round(z*(k ? -1:1)*2**(bits-1)),p,bits/8);
  }
  return b;
}
async function fileChecks() {
  for (const bits of [16,24]) for(const ch of [1,2]) {
    const bytes=fixture(bits,ch);
    const f=await wav(new Blob([bytes]));
    const all=[];
    for(const w of layout(f.rate,f.length)) all.push(spectrum(await f.read(w.start,w.size),f.rate));
    const r=infer(all);
    assert(r.picks.includes(14));
    assert.equal(f.length,192000);
    await assert.rejects(wav(new Blob([bytes.subarray(0,400)])));
    bytes.writeUInt16LE(3,20);
    await assert.rejects(wav(new Blob([bytes])));
  }
  await assert.rejects(wav(new Blob([Buffer.alloc(45)])));
  console.log('PCM 16/24, mono/stereo, invalid headers, bounds and truncation OK');
}
if(require.main===module) {
  inspect();
  fileChecks().catch(e=>{console.error(e);process.exitCode=1;});
}
module.exports={fixture,sample,infer,spectrum,frame,band};
