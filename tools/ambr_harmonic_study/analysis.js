// Offline study only. The FFT and chroma helpers come from ambr_key_study.
// Compare a spectral change with a conservative change of triad templates.
function triad(p) {
  const best=[];
  for(let id=0;id<24;id++){
    const a=p[id%12], b=p[(id+(id>=12?3:4))%12], c=p[(id+7)%12];
    best.push({id,score:a+b+c,weakest:Math.min(a,b,c)});
  }
  best.sort((a,b)=>b.score-a.score);
  const x=best[0];
  return x.weakest>=.105 && x.score>=.76 && x.score-best[1].score>=.09 ? x.id:-1;
}

function difference(a,b) {
  let d=0;
  for(let j=0;j<12;++j) d+=Math.abs(a[j]-b[j]);
  return .5*d;
}

function features(channels,rate) {
  const size=Math.round(rate*.2),hop=Math.round(rate*.04);
  const frames=[];
  let peak=0,x=0,y=0;
  for(let i=0;i+size<=channels[0].length;i+=hop) {
    const f=spectrum(channels.map(c=>c.subarray(i,i+size)),rate);
    f.pos=i+Math.floor(size/2);
    frames.push(f);
    peak=Math.max(peak,f.rms);
    if(f.tonal<.42) continue;
    for(const {midi,v} of f.peaks) {
      x+=Math.sqrt(v)*Math.cos(2*Math.PI*midi);
      y+=Math.sqrt(v)*Math.sin(2*Math.PI*midi);
    }
  }
  const offset=Math.atan2(y,x)/(2*Math.PI);
  return frames.map(f=>{
    const p=f.tonal>=.42 && f.rms>=Math.max(.0005,peak*.05) ? profile(f,offset):null;
    // Ignore a lone sustained pitch. Its overtones can still be misleading.
    return {pos:f.pos,p:p && p.filter(v=>v>=.1).length>=2 ? p:null};
  });
}

function side(frames,at,dir) {
  const values=[];
  for(let k=2;k<=5;k++){
    const frame=frames[at+k*dir];
    if(frame && frame.p) values.push(frame.p);
  }
  if(values.length<3) return null;
  const p=meanFrame(values);
  return {p,spread:values.reduce((s,v)=>s+difference(p,v),0)/values.length};
}

function changes(frames,rate,strict=false,threshold=.28) {
  const candidates=[];
  for(let i=5;i+5<frames.length;++i){
    const l=side(frames,i,-1),r=side(frames,i,1);
    if(!l || !r) continue;
    if(strict) {
      const a=triad(l.p),b=triad(r.p);
      if(a<0 || b<0 || a===b) continue;
    }
    const score=difference(l.p,r.p)-l.spread-r.spread;
    if(score>=threshold) candidates.push({frame:frames[i].pos,score});
  }
  // Flat maxima are common for very sharp changes. Prefer their centre.
  const peaks=[];
  for(let i=0;i<candidates.length;){
    const first=candidates[i];
    let end=i;
    while(end+1<candidates.length && candidates[end+1].frame-first.frame<rate*.24) ++end;
    const group=candidates.slice(i,end+1);
    const score=Math.max(...group.map(x=>x.score));
    const near=group.filter(x=>x.score>=score-.015);
    peaks.push({frame:Math.round((near[0].frame+near.at(-1).frame)/2),score});
    i=end+1;
  }
  const cuts=[];
  for(const p of peaks.sort((a,b)=>b.score-a.score)){
    if(cuts.every(j=>Math.abs(p.frame-j)>=rate*.32)) cuts.push(p.frame);
  }
  return cuts.sort((a,b)=>a-b);
}

function label(frames,first,last,rate) {
  if(last-first<.36*rate) return -1;
  const set=frames.filter(f=>f.pos>=first+.1*rate && f.pos<=last-.1*rate);
  const valid=set.filter(f=>f.p).map(f=>f.p);
  if(valid.length<4 || valid.length<set.length*.7) return -1;
  const p=meanFrame(valid);
  if(valid.reduce((s,v)=>s+difference(p,v),0)/valid.length>.15) return -1;
  return triad(p);
}

// Interior boundaries only. Beat 1 can be preceded by a pickup.
function beats(n,rate,bpm,one,unit) {
  const cuts=[],milli=Math.round(bpm*1000),slop=Math.floor(rate/200);
  if(!(milli>=3000 && milli<=500000 && one>=0 && one<n && unit>=.25)) return [];
  for(let i=0;;i++){
    const f=one+Math.round(i*rate*60000*unit/milli);
    if(f+slop>=n) return cuts;
    if(f>slop) cuts.push(f);
  }
}

// A beat may move a proposed cut only slightly. Never add a new cut just to
// fill a bar and never snap two changes to the same grid location.
function align(cuts,grid,rate) {
  return cuts.map(c=>{
    let nearest=c, dist=rate*.05;
    for(const g of grid) if(Math.abs(g-c)<=dist) {
      nearest=g;
      dist=Math.abs(g-c);
    }
    return nearest;
  });
}
