'use strict';
// Extra synthetic stress test specified after comparing both detectors.
// Use genuinely different spectra, phases and class balance from the first
// tests. Do not select thresholds on these cases.
const {features,changes,label,match,align,beats}=require('./probe.cjs');
const assert=require('node:assert/strict');
let seed=71058113;
const random=()=>{seed=(1664525*seed+1013904223)>>>0;return seed/2**32;};
const hz=12000, n=hz*2;
function compare() {
  const stat=()=>({hit:0,extra:0,miss:0,exact20:0});
  const score=[stat(),stat(),stat()];
  let truth=0,correct=0,wrong=0,none=0,neg=0;
  for(let i=0;i<120;++i){
    const at=Math.round(hz*(.66+.68*random()));
    const a=Math.floor(random()*24);
    const b=i%2 ? (a+1+Math.floor(random()*23))%24 : a;
    const refs=a===b?[]:[at];
    truth+=refs.length;
    const pcm=[new Float32Array(n),new Float32Array(n)];
    const tuning=(random()-.5)*.62;
    for(const [id,left,right] of [[a,0,at],[b,at,n]]){
      const pan=random();
      for(const degree of [0,id>=12?3:4,7]){
        const midi=43+id%12+degree+tuning+(random()<.45?12:0);
        const freq=440*2**((midi-69)/12);
        const amp=.035+random()*.12;
        const lag=Math.round(random()*hz*.065);
        for(let h=1;h<=4;h++){
          const phase=2*Math.PI*random(),g=amp/h;
          const coef=2*Math.cos(2*Math.PI*freq*h/hz);
          let x=Math.sin(phase),y=Math.sin(phase+2*Math.PI*freq*h/hz);
          for(let k=left+lag;k<right;++k){
            const v=g*x*Math.min(1,(k-left-lag)/80,(right-k)/80);
            pcm[0][k]+=v*(1-.5*pan);pcm[1][k]+=v*(.5+.5*pan);
            const tmp=coef*y-x;x=y;y=tmp;
          }
        }
      }
      for(let k=left;k<right;++k) {
        const d=(random()-.5)*(.025+.38*Math.exp(-((k+331)%2700)/300));
        pcm[0][k]+=d;pcm[1][k]+=d;
      }
    }
    const f=features(pcm,hz);
    const strict=changes(f,hz,true);
    const sets=[changes(f,hz),strict,align(strict,beats(n,hz,120,0,1),hz)];
    for(let k=0;k<sets.length;++k){
      const cuts=sets[k],t=score[k],hits=match(cuts,refs,.05*hz);
      t.hit+=hits;t.extra+=cuts.length-hits;t.miss+=refs.length-hits;
      t.exact20+=match(cuts,refs,.02*hz);
    }
    if(!refs.length && strict.length) ++neg;
    for(const [l,r,key] of [[0,at,a],[at,n,b]]){
      // MIDI 43 anchors the generator at G2. Convert the reference to C-based pitch classes.
      const candidate=label(f,l,r,hz);
      if(candidate<0) ++none;else if(candidate===(key+43)%12+(key>=12?12:0)) ++correct;else ++wrong;
    }
  }
  console.log('120 new mixtures / reference changes',truth,'/ tolerance 50 ms, also 20 ms');
  for(let k=0;k<score.length;++k) console.log(['spectrum','strict','strict+snap'][k],score[k]);
  console.log('Static cases cut by strict mode',neg,'of 60. Labels, exact reference regions:',{correct,wrong,none});
  assert.equal(correct+wrong+none,240);
  assert(score.every(s=>s.hit+s.miss===truth));
}
compare();
