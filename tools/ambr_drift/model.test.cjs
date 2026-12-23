// Run with Node.js. Exercise the exact math in the standalone listening page.
'use strict';
const assert=require('node:assert/strict');
const html=require('node:fs').readFileSync(__dirname+'/listen.html','utf8');
const model=html.split('<script id="model">')[1].split('</script>')[0];
const {driftCurve,shift}=require('node:vm').runInNewContext(model+';({driftCurve,shift})');
const seed=0x414d4252;
const rms=v=>Math.sqrt(v.reduce((s,x)=>s+x*x,0)/v.length);
const peak=v=>v.reduce((m,x)=>Math.max(m,Math.abs(x)),0);
const run=(amount,pull=35)=>driftCurve(seed,32,2,amount,pull);
assert.ok(run(0).every(x=>x===0));
assert.deepEqual(run(12),run(12));
assert.ok(run(12).some(x=>x>0)&&run(12).some(x=>x<0));
for(const a of [12,24]){
  const fine=run(a);
  const ticks=fine.map(v=>shift(v,'ticks',80));
  assert.ok(fine.every(v=>shift(v,'fixed',80)===0));
  assert.ok(fine.every(v=>shift(v,'fine',80)===v));
  assert.equal(peak(ticks),a===12?0:31.25);
  console.log('Amount',a,'max ms',peak(fine).toFixed(3),'RMS ms',rms(fine).toFixed(3),
              'nonzero ticks',ticks.filter(Boolean).length);
}
// Vary the duration, pull and track seed independently. Grid time never depends on notes.
let count=0;
for(let track=0; track<8; ++track)for(const period of [1,2,4,8]){
  const stream=seed ^ Math.imul(track,0x9e3779b9);
  for(const pull of [0,35,100]){
    const ms=driftCurve(stream,4096,period,24,pull);
    assert.ok(ms[0]===0 && peak(ms)<=24);
    assert.deepEqual(ms.slice(0,32),driftCurve(stream,32,period,24,pull));
    assert.deepEqual(ms.map(v=>v/2),driftCurve(stream,4096,period,12,pull));
    if(track)assert.notDeepEqual(ms.slice(0,32),driftCurve(seed,32,period,24,pull));
    count+=ms.length;
  }
}
console.log(count,'beat offsets bounded, repeatable and scalable');
// Candidate integration guard. Shift only the trigger and preserve the original order.
// Stress alternately late/early requests, even for notes only one tick apart.
let pairs=0,limited=0;
for(const hz of [44100,48000]) for(const bpm of [60,80,120,160,240,500]){
  const tick=hz*2.5/bpm;
  for(let gap=1;gap<=12;++gap) for(const a of [2,6,12,24]){
    const distance=Math.floor(gap*tick);
    const requested=Math.round(hz*a/1000);
    const safe=Math.min(requested,Math.floor(tick)-1,Math.floor(.45*distance));
    if(safe<requested) ++limited;
    assert.ok(safe>=0 && 2*safe<distance);
    ++pairs;
  }
}
console.log(pairs,'adversarial pairs, limited',limited);

// Compare the same set of offsets in two different orders, no loudness variation.
const walk=driftCurve(seed,4096,2,12,35);
const mixed=walk.slice();
let rnd=123;
for (let i=mixed.length-1;i>0;--i) {
  rnd=(Math.imul(rnd,1664525)+1013904223)>>>0;
  let j=Math.floor((rnd/4294967296)*(i+1));
  [mixed[i],mixed[j]]=[mixed[j],mixed[i]];
}
const movement=a=>rms(a.slice(1).map((v,i)=>v-a[i]));
console.log('Beat-to-beat change RMS ms, Drift / shuffled',movement(walk).toFixed(3),movement(mixed).toFixed(3));
assert.ok(movement(walk)<movement(mixed));
assert.ok(Math.abs(rms(walk)-rms(mixed))<1e-10);
