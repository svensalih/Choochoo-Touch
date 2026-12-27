'use strict';
const {sequence,baseline,grid,adapt,gapScore,choose} = require('./model');
const assert = require('node:assert/strict');
const lines = require('node:fs').readFileSync(0,'utf8').trim().split('\n');
assert.equal(lines.length,65535);
const row = x => x.slice().sort((a,b)=>a-b).map(i=>i+1).join(' ');
const losses = (x,y) => x.filter(i=>!y.includes(i)).length;
const gaps = (g,n) => g.map((i,j)=>(g[j+1]??(n+g[0]))-i);
let patterns=0, boundaries=0;
for (let n=1; n<=128; ++n) {
  for (let k=1; k<=n; ++k) {
    const g=grid(n,k), ds=gaps(g,n);
    assert.equal(g.length,k);
    assert(Math.max(...ds)-Math.min(...ds)<=1);
    ++patterns;
  }
  const hits=[0], slots=sequence(n).slice(1);
  for (const k of new Set([1,Math.ceil(n/2),n])) {
    const result=adapt(n,hits,slots,k-1);
    assert.equal(result.missed,0);
    assert.equal(row(hits.concat(result.order)),row(grid(n,k)));
    ++boundaries;
  }
}
let anyWorse=0, guard=0, prefix=0, total=0;
let cases=0, exact=0, same=0,  noSlots=0, fixed=0;
const indices=sequence(16);
const scores=[[0,0,0],[0,0,0]];
function cost(x) {
  const d=gaps(x.slice().sort((i,j)=>i-j),16);
  return d.reduce((sum,gap)=>sum+gap*gap,0);
}
for (let mask=1;mask<=65535;++mask) {
  const hits=indices.filter(i=>mask&(1<<i));
  const b=baseline(16,hits);
  let encoded = b.rank.concat(b.from).map(i=>String.fromCharCode(i+65)).join('');
  if (!b.slots.length) ++noSlots;
  for (let extra=1;extra<=b.slots.length;++extra) {
    const x=adapt(16,hits,b.slots,extra);
    const y=choose(16,hits,b,x);
    encoded+=String.fromCharCode(65+x.turn)+(y.fallback?'3':x.missed?'2':'1')+
      y.order.map(i=>String.fromCharCode(65+i)).join('');
    const final=hits.concat(x.order), k=final.length;
    assert.equal(k,hits.length+extra);
    assert.equal(new Set(final).size,k);
    assert(x.order.every(i=>b.from[i]!==0));
    assert.equal(x.missed,losses(final,x.ideal));
    if (k===16) continue; // all slots on is trivial
    ++cases;
    if (!x.missed) ++exact;
    if (!losses(final,hits.concat(b.order.slice(0,extra)))) ++same;
    if (!losses(hits,grid(16,k))) ++fixed;
    const cmp=Math.sign(cost(final)-cost(hits.concat(b.order.slice(0,extra))));
    ++scores[Number(x.missed>0)][cmp+1];
    assert(gapScore(16,hits.concat(y.order))<=cost(hits.concat(b.order.slice(0,extra))));
    if (y.fallback) {
      if (!guard) console.log('First fallback. Written',row(hits),'added',extra,'base',row(y.order),'alternative',row(x.order));
      ++guard;
    }
    let worse=false;
    for (let j=1;j<extra;++j) {
      ++total;
      if (cost(hits.concat(y.order.slice(0,j)))>cost(hits.concat(b.order.slice(0,j)))) {
        ++prefix; worse=true;
      }
    }
    if (worse) ++anyWorse;
  }
  assert.equal(lines[mask-1],encoded,'Fill / Euclid Auto mismatch for mask '+mask);
}
assert.deepEqual([cases,exact,guard,same,fixed],[425986,139763,40269,89989,43509]);
assert.deepEqual(scores,[[18276,121487,0],[69502,176452,40269]]);
assert.deepEqual([prefix,total],[293521,1294334]);
console.log('Fallbacks',guard,'worse intermediate states',prefix,'of',total,'affecting',anyWorse,'targets');
console.log('16-step nonempty masks verified against C++:',lines.length,'with zero slots:', noSlots);
console.log('Lengths 1..128: tested grids',patterns,'single-source targets',boundaries);
console.log('Targets requiring additions and k<16:',cases,'exact auto:',exact,'exact rotation 0:',fixed,'same as base:',same);
console.log('Sum of squared gaps vs base [smaller,equal,larger]. Exact:',scores[0],'Adjusted:',scores[1]);
for (const hits of [[0],[0,4,8,12]]) {
  const b=baseline(16,hits), x=adapt(16,hits,b.slots,5-hits.length);
  console.log('Initial',row(hits),'→ 5. Base:',row(hits.concat(b.order.slice(0,5-hits.length))),'proposed:',row(hits.concat(x.order)),'priority:',x.order.map(i=>i+1).join(' '),'off grid:',x.missed);
}
for (const k of [3,5,6,7,8]) {
  const g=grid(16,k), h=grid(16,k+1);
  const cost=Math.min(...indices.map(r=>grid(16,k+1,r)).filter(u=>u.includes(0)).map(u=>losses(g,u)));
  console.log('Exact',k,'→',k+1,'removed at r=0:',losses(g,h),'minimum with row 1:',cost);
}
const demo = adapt(16,[0,6],[1,7],9);
assert.equal(row(demo.order),'2 8');
for (const k of [3,6,9,12]) for (const r of indices) {
  const x=adapt(16,[0],indices.slice(1),k-1,r);
  assert.equal(x.turn,r);
  assert.deepEqual(x.ideal,grid(16,k,r));
  assert.equal(x.missed,losses([0].concat(x.order),x.ideal));
}
// Independent exactness oracle for short lengths. All non-anchors are available.
let small=0;
for (let n=1;n<=9;++n) for(let m=1;m<(1<<n);++m) {
  const a=sequence(n).filter(i=>m&(1<<i)), f=sequence(n).filter(i=>!(m&(1<<i)));
  for (let add=0;add<=f.length;++add) {
    const x=adapt(n,a,f,add);
    const exact=sequence(n).some(r=>!losses(a,grid(n,a.length+add,r)));
    assert.equal(!x.missed,exact); ++small;
  }
}
console.log('Independent exactness tests 1..9:',small);
// Small thought experiments. Labels represent sounds, not audio.
const symbols='ABACABAC';
for(const depth of [0,1,2]) {
  const buckets={};
  for(let i=0;i<symbols.length;++i) {
    const key=(symbols+symbols).slice(8+i-depth,8+i);
    const group=(buckets[key]??={});
    group[symbols[i]]=(group[symbols[i]]||0)+1;
  }
  let h=0;
  for (const counts of Object.values(buckets)) {
    const n=Object.values(counts).reduce((a,b)=>a+b);
    for(const c of Object.values(counts)) h-=c/8*Math.log2(c/n);
  }
  assert.equal(h,[1.5,0.5,0][depth]);
  console.log('Circular symbols. Context',depth,'bits per symbol',h);
}
const overlap=sequence(112).filter(i=>i%16===0 && i%7===1);
assert.deepEqual(overlap,[64]);
console.log('16 vs 7: simultaneous steps, one-based',row(overlap));
console.log('OK');
