'use strict';
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const html=fs.readFileSync(__dirname+'/model.html','utf8');
const lib=html.split('<script id="math">')[1].split('</script>')[0];
const {travel,span}=vm.runInNewContext(lib+'\n;({travel,span})');
let n=0,error=0,frames=0;
for(const line of fs.readFileSync(process.argv[2],'utf8').trim().split('\n')){
  const [mode,slot,ticks,expected]=line.split(' ').map(Number);
  const depth=travel(mode,slot,ticks);
  assert(depth>=0 && depth<=1);
  error=Math.max(error,Math.abs(expected-depth));
  const s=span(slot%2?24000:9600,48000,true,10,30);
  frames=Math.max(frames,Math.abs(s.at(depth)-s.at(expected)));
  n++;
}
assert.equal(n,20500);
assert(error<.000003 && frames<=1);
assert.equal(span(9600,48000,true,10,30).at(.5),1920);
assert.equal(span(24000,48000,true,10,30).at(.5),4800);
assert.equal(span(192,48000,true,10,30).at(1),0);
assert.equal(span(960,48000,false,5,50).at(1),720);
assert.equal(span(960,48000,false,1,2,500).at(1),500);
console.log('model vs native depth n='+n+', max difference '+error.toExponential(3)+', max example frame difference '+frames);
