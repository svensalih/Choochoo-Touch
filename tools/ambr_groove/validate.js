'use strict';
const assert=require('node:assert/strict');
const g=require('./model.js');
const {pick,own,count,rows,bank}=g;
assert.equal(bank.length,1001);
assert.equal(new Set(bank.map(x=>x.add)).size,1001);
assert.equal(bank[0].add,g.hits(1,6,8,14));
for(const c of bank){
  assert.equal(own&c.add,0);
  assert.equal(count(c.add),4);
}
let n=0,base=0,follow=0,comp=0,forced=0,changedF=0,changedC=0;
let shortF=0,shortC=0,worseF=0,worseC=0,moved=0,ambiguous=0;
const ind=pick(0).add;
for(let ref=0;ref<65536;ref++) {
  if(count(ref)!==4)continue;
  const f=pick(ref,-1),c=pick(ref,1),b=count(ind&ref);
  assert.equal(pick(ref,0).add,ind);
  assert.equal(pick(ref,1).add,c.add);
  assert(count(f.add&ref)>=b && count(c.add&ref)<=b);
  n++;base+=b;follow+=count(f.add&ref);comp+=count(c.add&ref);
  forced+=count(own&ref);changedF+=f.add!==ind;changedC+=c.add!==ind;
  const next=((ref<<1)|(ref>>>15))&65535;
  moved+=c.add!==pick(next,1).add;
  const f32=pick(ref,-1,0,32),c32=pick(ref,1,0,32);
  shortF+=f32.add!==f.add; shortC+=c32.add!==c.add;
  worseF+=count(f32.add&ref)<count(f.add&ref);
  worseC+=count(c32.add&ref)>count(c.add&ref);
  ambiguous+=g.suggestions(ref).length<5;
}
assert.equal(n,1820);
console.log('16 steps, fixed 03/11, +4: '+bank.length+' placements x '+n+' reference patterns');
console.log('Added hits coinciding with reference, out of '+n*4+': independent='+base+' complement='+comp+' follow='+follow);
console.log('Fixed coincidences unaffected='+forced+' (of '+n*2+')');
console.log('Placement changes from independent: complement='+changedC+' follow='+changedF);
console.log('Complement changes after shifting reference by one step='+moved+'; rounds with duplicates='+ambiguous);
console.log('First 32 vs all: different complement='+shortC+' follow='+shortF+', worse overlap count complement='+worseC+' follow='+worseF);
let blocked=0,skip=0;
for(let mask=0;mask<65536;mask++){
  if(mask&own)continue;
  const plan=pick(g.refs[0],1,mask);
  if(count(mask)>10){assert.equal(plan,null);skip++}
  else {assert(plan&&!(mask&plan.add));blocked++}
}
console.log('Blocked masks: 4 additions fit='+blocked+'; skipped for lack of space='+skip);
for(const ref of g.refs)for(const mode of [1,-1]){
  const choices=g.suggestions(ref,mode);
  assert.equal(choices.length,5);
  for(const a of choices)assert(count(a.add)===4 && !(a.add&own));
  console.log('T1 '+rows(ref)+' '+choices[4].names+' extra='+rows(choices[4].add));
}
for(let s=1;s<=2048;s++){
  assert.equal(count(g.random4(s)),4);assert(!(own&g.random4(s)));
}
console.log('Random: 2048 seeds legal');
