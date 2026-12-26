'use strict';
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const html=fs.readFileSync(__dirname+'/model.html','utf8');
const lib=html.split('<script id="math">')[1].split('</script>')[0];
const {pick,span}=vm.runInNewContext(lib+'\n;({pick,span})');
let n=0,err=0,exact=0,nearBoundary=0;
for(const line of fs.readFileSync(process.argv[2],'utf8').trim().split('\n')){
  const [mode,slot,cycle,step,hit,amount,chop,frame]=line.split(' ').map(Number);
  const m={mode,row:slot*4,slot,count:4,seed:31,cycle,grid:16*step+4*slot+cycle*512,
           p:(step<=16?step:32-step)/16,back:step>16,hit,amount};
  const d=Math.abs(chop-pick(2,7,slot*2,m));
  if(d)nearBoundary++;
  assert.equal(d,0);
  const diff=Math.abs(frame-pick(100,97600,slot*24000,m));
  if(!diff)exact++;
  err=Math.max(err,diff);
  n++;
}
assert.equal(n,15360);
assert(err<=1);
assert.equal(span(48000,800,480,true,48000),18000);
assert.equal(span(48000,800,375000,false,48000),18000);
assert.equal(span(44100,800,5000,false,3),3);
console.log('JS vs C++: '+n+' plans, '+nearBoundary+' chop mismatches, '+exact+' exact frames, max difference '+err);
