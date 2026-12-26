'use strict';
// Can a label alone identify equivalent material? Each synthetic reference
// is compared to one fresh voicing and two variants with a fourth partial.
// Exact pitch-class equality here is a strict technical test, not a judgment
// about whether the extra note sounds good.
const {features,label}=require('./probe.cjs');
const assert=require('node:assert/strict');
const rate=12000;
function describe(id,extra,alternate){
  const x=new Float32Array(rate);
  const tones=[0,id>=12?3:4,7];
  if(alternate) tones[0]+=12;
  if(extra) tones.push(10);
  for(const d of tones){
    const freq=220*2**((id%12-9+d)/12);
    const gain=d===10?extra:.18;
    for(let i=0;i<rate;++i) x[i]+=gain*Math.sin(i*2*Math.PI*freq/rate);
  }
  return label(features([x],rate),0,x.length,rate);
}
let alternate=0,weak=0,strong=0;
for(let id=0;id<24;++id){
  const ref=describe(id,0,false);
  assert.equal(ref,id);
  alternate+=+(describe(id,0,true)===ref);
  weak+=+(describe(id,.025,false)===ref);
  strong+=+(describe(id,.18,false)===ref);
}
console.log('Equal labels out of 24. New voicing / quiet seventh / loud seventh:',alternate,weak,strong);
