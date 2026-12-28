'use strict';
const assert=require('node:assert/strict');
const {propose}=require('./strict.js');
const {own,count,pick,rows,refs}=require('../model.js');
let cases=0,softBetween=0,softWith=0,strictBetween=0,strictWith=0,below=0;
const sizes=[0,0,0,0,0];
for(let r=0;r<65536;r++) {
  if(count(r)!==4)continue;
  cases++;
  const b=propose(r,own,0,4,'between'), w=propose(r,own,0,4,'with');
  softBetween+=count(pick(r,1).add&r);
  softWith+=count(pick(r,-1).add&r);
  strictBetween+=count(b&r);
  strictWith+=count(w&r);
  sizes[count(w)]++;
  if(count(w)<4)++below;
  assert.equal(count(b),4);
  assert.equal(w,r&~own);
  assert.equal(b&(own|r),0);
}
assert.equal(cases,1820);
assert.deepEqual(sizes,[0,0,91,728,1001]);
console.log('16 steps, fixed 03/11, +4, all '+cases+' four-hit T1 patterns');
console.log('Soft model, new hits on T1: Between '+softBetween+'/7280, With '+softWith+'/7280');
console.log('Strict model, new hits on T1: Between '+strictBetween+'/7280, With '+strictWith+'/'+strictWith);
console.log('With capacity: 4 in '+sizes[4]+', 3 in '+sizes[3]+', 2 in '+sizes[2]+'. Below request: '+below);
for(const ref of refs) for(const mode of ['between','with']){
  console.log('T1 '+rows(ref)+' '+mode+' adds '+rows(propose(ref,own,0,4,mode)));
}
// The two examples in the guide, before and after removing 01 on T1.
assert.deepEqual(rows(propose(refs[0],own,0,4,'between')),[5,8,13,15]);
assert.deepEqual(rows(propose(refs[0]^1,own,0,4,'between')),[1,5,8,15]);
assert.deepEqual(rows(propose(refs[0]^1,own,0,4,'with')),[7,9,12]);
assert.deepEqual(rows(propose(refs[0]^1,own,1<<6,4,'with')),[9,12]);
let states=0;
for(let blocked=0;blocked<65536;blocked++) {
  if(blocked&own)continue;
  for(const mode of ['between','with']) {
    const legal=(mode==='with'?refs[0]:~refs[0])&65535&~(own|blocked);
    let last=0;
    for(let limit=1;limit<=5;limit++) {
      const strict=propose(refs[0],own,blocked,limit,mode);
      assert.equal(strict&~legal,0);
      assert.equal(strict&last,last);
      assert.equal(count(strict),Math.min(limit,count(legal)));
      last=strict;states++;
    }
  }
}
assert(!propose(0,own,0,4,'between'));
assert(!propose(65535,own,0,4,'between'));
assert(!propose(own,own,0,4,'with'));
assert(!propose(refs[0],own,0,4,'original'));
console.log('Protected steps, limits and prefix stability: '+states+' checks OK');
if (process.argv[2]) {
  const layouts=require('node:fs').readFileSync(process.argv[2],'utf8').trim().split('\n');
  assert.equal(layouts.length,cases);
  const seen=new Set();
  for(const entry of layouts) {
    const [mask,between,withHits]=entry.split(' ').map(Number);
    assert.equal(count(mask),4);
    assert.equal(propose(mask,own,0,4,'between'),between);
    assert.equal(propose(mask,own,0,4,'with'),withHits);
    seen.add(mask);
  }
  assert.equal(seen.size,cases);
  console.error('Preview 44 verified against 1820 Between and 1820 With study placements');
}
