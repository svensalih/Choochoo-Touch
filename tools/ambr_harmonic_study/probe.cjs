'use strict';
const fs=require('node:fs'),path=require('node:path');
const assert=require('node:assert/strict');
const base=fs.readFileSync(path.join(__dirname,"../ambr_key_study/model.html"),"utf8");
const text=base.slice(base.indexOf("function fft("),base.indexOf("function rank("))+fs.readFileSync(path.join(__dirname,"analysis.js"),"utf8");
const {features,changes,label,align,beats}=Function(text+';return {features,changes,label,align,beats}')();
const names=['fifth','relative','quality','drums','detuned','crossfade','anti','extra','inversion','gain','noise','solo','silence','clash'];
// Two synthetic laboratory spectra. No recorded material, audio device,
// playback or file output. id 0-11 major, 12-23 minor. Times are in seconds.
function signal(id,type,rate=12000,length=1.8,boundary=.9) {
  const root=id%12, minor=id>=12;
  const to=type==='relative'?(minor?(root+3)%12:12+(root+9)%12):
    type==='quality'?(id+12)%24:(root+5)%12+(minor?12:0);
  const changing=(names.includes(type) && names.indexOf(type)<8) || type==='quiet';
  const at=Math.round(rate*boundary),n=Math.round(rate*length);
  let seed=id*1783+97;
  const noise=()=>{seed=(1664525*seed+1013904223)>>>0;return seed/2147483648-1;};
  const pcm=new Float32Array(n);
  function bank(key,right) {
    const notes=type==='solo'?[0]:type==='clash'?[0,3,4,7]:[0,key>=12?3:4,7];
    if(type==='extra') notes.push(right?1:10);
    if(type==='seventh') notes.push(10);
    if(type==='harmonics') notes.splice(1);
    if(type==='inversion' && right) notes[0]=12;
    const fade=type==='crossfade'?rate*.15:0;
    for(const degree of notes) {
      const cent=type==='detuned'?.28:0;
      const hz=220*2**((key%12+degree+cent-9)/12);
      const harmonic=type==='drums'||type==='extra'||type==='detuned';
      for(const h of type==='harmonics'?[1,2,3,4,5,6]:harmonic?[1,2,3,4]:[1]){
        const w=Math.PI*2*hz*h/rate;
        const k=2*Math.cos(w);
        let a=0,b=Math.sin(w);
        for(let i=0;i<n;++i) {
          const mix=fade?Math.min(1,Math.max(0,.5+(i-at)/(2*fade))):+(i>=at);
          const level=(type==='gain' && right ? .14:1)*.12/h;
          pcm[i]+=level*a*(right?mix:1-mix);
          const next=k*b-a;a=b;b=next;
        }
      }
    }
  }
  if(!['noise','silence'].includes(type)) {
    bank(id,false);
    bank(changing?to:id,true);
  }
  if(['drums','noise','extra'].includes(type)){
    for(let i=0;i<n;++i){
      const t=(i%Math.round(rate*.193))/rate;
      pcm[i]+=(.32*Math.exp(-t*49)+.012)*noise();
    }
  }
  if(type==='solo') for(let i=at;i<n;++i) pcm[i]*=-.8;
  if(type==='quiet'||type==='lead'||type==='bass'){
    for(let i=0;i<n;++i) {
      // A loud partial changes while the chord remains static, or masks
      // the new chord as a constant pedal. The chord truth stays separate.
      const degree=type==='quiet'?0:type==='lead'?(i<at?14:17):(i<at?-10:-7);
      const hz=220*2**((root+degree-9)/12);
      pcm[i]+=.45*Math.sin(i*2*Math.PI*hz/rate);
    }
  }
  const data=type==='anti'?[pcm,pcm.map(v=>-v)]:[pcm];
  return {data,at,n,to,changing};
}
function match(pred,truth,tol) {
  let i=0,j=0,m=0;
  while(i<pred.length && j<truth.length){
    if(Math.abs(pred[i]-truth[j])<=tol){++m;++i;++j;}
    else if(pred[i]<truth[j]-tol) ++i; else ++j;
  }
  return m;
}
function probe(){
  const rate=12000;
  console.log('JS study   spectra=24 per condition   rates=12k   match=50ms');
  console.log('condition    true  hits  false  misses    labels correct  wrong  unknown');
  for(const name of names){
    let tp=0,fp=0,fn=0,right=0,wrong=0,unknown=0;
    for(let id=0;id<24;++id){
      const {data,at,n,to,changing}=signal(id,name,rate,1.8,.72+((id*17)%47)/100);
      const f=features(data,rate),cuts=changes(f,rate);
      const truth=changing?[at]:[];
      const good=match(cuts,truth,rate*.05);
      tp+=good;fp+=cuts.length-good;fn+=truth.length-good;
      // Ground truth regions isolate quality of names from cut errors.
      for(const [a,b,key] of [[0,at,id],[at,n,changing?to:id]]){
        const guess=label(f,a,b,rate);
        if(guess<0) ++unknown;
        else if(['noise','solo','extra','clash','silence'].includes(name)) ++wrong;
        else if(guess===key) ++right;
        else ++wrong;
      }
      assert.deepEqual(cuts,changes(f,rate));
      if(['fifth','anti'].includes(name)) assert.equal(good,1);
      if(['gain','noise','silence'].includes(name)) assert.deepEqual(cuts,[]);
    }
    console.log(name.padEnd(12),...[tp+fn,tp,fp,fn,right,wrong,unknown].map(x=>String(x).padStart(6)));
  }
  console.log('Stress cases, 24 spectra each / true / hits / false / missed / proposed names for 48 exact regions');
  for(const name of ['quiet','lead','bass','seventh']){
    let tp=0,fp=0,fn=0,named=0;
    for(let id=0;id<24;++id){
      const {data,n,at,changing}=signal(id,name);
      const frames=features(data,rate),cuts=changes(frames,rate);
      const expected=changing?[at]:[],hits=match(cuts,expected,rate*.05);
      tp+=hits;fp+=cuts.length-hits;fn+=expected.length-hits;
      named+=+(label(frames,0,at,rate)>=0)+ +(label(frames,at,n,rate)>=0);
    }
    console.log(name,tp+fn,tp,fp,fn,named);
  }
  console.log('Changing spectrum vs two clear different triads: condition / expected / hits false / strict hits false / labels given');
  for(const name of [...names,'quiet','lead','bass','seventh','harmonics']){
    let expected=0,all=0,gated=0,falseAll=0,falseGated=0,named=0;
    for(let id=0;id<24;++id){
      const {data,n,at,changing}=signal(id,name,rate,1.8,.72+((id*17)%47)/100);
      const f=features(data,rate);
      const pred=changes(f,rate),strict=changes(f,rate,true);
      const truth=changing?[at]:[];
      const a=match(pred,truth,600),b=match(strict,truth,600);
      expected+=truth.length;all+=a;gated+=b;
      falseAll+=pred.length-a;falseGated+=strict.length-b;
      named+=Number(label(f,0,at,rate)>=0)+Number(label(f,at,n,rate)>=0);
    }
    console.log(name.padEnd(12),expected,all,falseAll,gated,falseGated,named);
  }
  console.log('Short interior segment / expected 2 / matched / spurious');
  for(const gap of [.12,.24,.36,.48,.60]){
    const a=signal(9,'fifth',rate,2,.75).data[0];
    const b=signal(9,'gain',rate,2,1.9).data[0];
    const ends=[9000,9000+Math.round(gap*rate)];
    a.set(b.subarray(ends[1]),ends[1]);
    const pred=changes(features([a],rate),rate),hit=match(pred,ends,rate*.05);
    console.log(gap,2,hit,pred.length-hit);
  }
  assert.deepEqual(beats(48000,48000,120,0,1),[24000]);
  assert.deepEqual(align([470,740,1060],[500,1000],1000),[500,740,1060]);
  console.log('Time contrasts (12 kHz): type / reference / proposed / snap / correct within 20ms before:after');
  for(const at of [.96,1,1.04,1.18]){
    const {data,n}=signal(9,'fifth',rate,2,at);
    const f=features(data,rate),cuts=changes(f,rate),grid=beats(n,rate,120,0,1);
    const adj=align(cuts,grid,rate);
    console.log('one change',at,cuts.map(x=>x/rate),adj.map(x=>x/rate),match(cuts,[at*rate],240),match(adj,[at*rate],240));
  }
  console.log('Grid references for 8 bars at 85 BPM');
  for(const unit of [8,4,2,1,.5,.25]) assert.equal(beats(Math.round(rate*32*60/85),rate,85,0,unit).length+1,32/unit);
  console.log('2 Bars to 1/4 Beat = 4/8/16/32/64/128 regions');
  for (const rate of [8000,44100,48000,96000,192000]){
    const {data,at}=signal(7,'anti',rate);
    const frames=features(data,rate);
    const cuts=changes(frames,rate);
    assert.equal(match(cuts,[at],.05*rate),1);
    assert.equal(cuts.length,1);
  }
  console.log('Anti-phase stereo at 8, 44.1, 48, 96, 192 kHz OK');
}
if (require.main===module) probe();
module.exports={signal,features,changes,label,align,beats,match};
