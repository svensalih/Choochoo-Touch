// Optional offline check. Compare the HTML model against --matrix on stdin.
// Only evaluate the two pure functions, without the page or an audio runtime.
import { readFileSync } from 'node:fs'
import { runInNewContext } from 'node:vm'
import assert from 'node:assert/strict'
const html=readFileSync(new URL('./model.html',import.meta.url),'utf8')
const model=html.slice(html.indexOf('function priority('),html.indexOf('function grid('))
const simulate=runInNewContext(model+'\nsimulate')
const cases=readFileSync(0,'utf8').trim().split('\n')
assert.equal(cases.length,2700)
for (const line of cases) {
  const fields=line.split(' ')
  const {ranked,threshold,carry}=simulate(...fields.slice(0,6).map(Number))
  assert.deepEqual([ranked,threshold,carry],fields.slice(6),line)
}
console.log(cases.length+' HTML scenarios agree with the C++ probe on all three methods.')

// Compare only the eight visible events. The remaining four trace recovery.
// These are evenly enumerated stress inputs, not probabilities for real projects.
const tally=[0,0,0],unchanged=[0,0,0]
let early=0,late=0,pairs=0
for (const line of cases) {
  const values=line.split(' ')
  const [n,amount,r,off,v,accent]=values.slice(0,6).map(Number)
  for(const [j,x] of values.slice(6).entries()){
    tally[j]+=Number(x.startsWith('--------'))
    unchanged[j]+=Number(n>0 && amount>0 && x.startsWith('XXXXXXXX'))
  }
  if(off!==0) continue
  const target=values[6].slice(0,8)
  const shifted=dt=>simulate(n,amount,r,dt,v,accent).ranked.slice(0,8)
  early+=Number(shifted(-1)!==target)
  late+=Number(shifted(1)!==target)
  ++pairs
}
assert.deepEqual(tally,[0,18,0])
assert.deepEqual(unchanged,[573,1251,714])
assert.deepEqual([early,late,pairs],[188,0,900])
console.log('Rank, gate, carry. Silent groups:',tally,'Unchanged with active input:',unchanged)
console.log('Changed groups at -1 and +1 frame vs tie:',early,late,'out of',pairs)
