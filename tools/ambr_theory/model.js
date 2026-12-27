// Research only. Indices start at zero. No access to the audio engine.
function priority(i) {
  let key = 0;
  for (let b = 0; b < 7; ++b, i >>= 1) key = 2*key + (i & 1);
  return key;
}
function sequence(n) { return Array.from({length:n}, (_, i) => i); }
// Simplified all-selected case: each written hit is usable, no other metadata.
function baseline(n, hits) {
  const from = Array(n).fill(0), rank = Array(n).fill(0);
  let prev = 0;
  for (let i=0; i<n; ++i) {
    if (hits.includes(i)) prev = i+1;
    else from[i] = prev;
  }
  const slots = sequence(n).filter(i => from[i]);
  const order = [];
  while (order.length < slots.length) {
    let pick = -1, score = 0;
    for (const i of slots) if (!rank[i]) {
      let d = 1;
      while (from[i-d] && !rank[i-d] && from[i+d] && !rank[i+d]) ++d;
      if (d>score || (d===score && priority(i)<priority(pick))) {
        pick=i; score=d;
      }
    }
    order.push(pick);
    rank[pick]=order.length;
  }
  return {order, rank, from, slots};
}
function grid(n, k, shift=0) {
  return sequence(n).filter(i => (((n+i-shift)%n)*k)%n < k);
}
// Optimise attainable overlap at final density. Do not select a new grid
// on each loop. Only the prefix of this plan changes with the envelope.
function adapt(n, hits, slots, extra, shift=-1) {
  const add = Math.min(extra, slots.length), k = hits.length + add;
  let best=-1, ideal, turn;
  const fixed = new Uint8Array(n), free = new Uint8Array(n);
  hits.forEach(i => fixed[i]=1);
  slots.forEach(i => free[i]=1);
  for (let r=shift<0 ? 0 : shift; r<(shift<0 ? n : shift+1); ++r) {
    let a=0, b=0;
    for (let i=0; i<n; ++i) if ((((n+i-r)%n)*k)%n < k) {
      a += fixed[i]; b += free[i];
    }
    const match = a + Math.min(add, b);
    if (match>best) { best=match; turn=r; }
    if (match===k) break;
  }
  ideal=grid(n,k,turn);
  const target = new Uint8Array(n);
  ideal.forEach(i => target[i]=1);
  const dist = new Uint16Array(n).fill(n);
  function update(i) {
    for (const j of slots) {
      const d=Math.abs(j-i);
      dist[j]=Math.min(dist[j],d,n-d);
    }
  }
  hits.forEach(update);
  const order=[];
  while (order.length < add) {
    let pick=-1, score=-1;
    for (const i of slots) if (dist[i]) {
      const s=target[i]*(n+1)+dist[i];
      if (s>score || (s===score && i<pick)) { score=s; pick=i; }
    }
    order.push(pick);
    update(pick);
  }
  return {order, ideal, turn, missed:k-best};
}
if (typeof module!=='undefined') module.exports={sequence,baseline,grid,adapt};
function gapScore(n, steps) {
  const x = steps.slice().sort((i,j)=>i-j);
  return x.reduce((sum,i,j)=>sum+((x[j+1]??(n+x[0]))-i)**2,0);
}
// Compare at full density only. Keeping one order through the ramp is intentional.
function choose(n, hits, b, x) {
  const current=b.order.slice(0,x.order.length);
  const fallback=gapScore(n,hits.concat(current))<gapScore(n,hits.concat(x.order));
  const order=fallback ? current : x.order;
  return {order, fallback, missed:hits.concat(order).filter(i=>!x.ideal.includes(i)).length};
}
if (typeof module!=='undefined') Object.assign(module.exports,{gapScore,choose});
