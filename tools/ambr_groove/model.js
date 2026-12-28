// Groove study. Bit 0 is step 01. The two fixed hits in this experiment
// keep all listening conditions comparable. No sequencing or audio thread here.
const GrooveStudy=(()=>{
  const bit=i=>1<<(i&15);
  const hits=(...labels)=>labels.reduce((m,i)=>m|bit(i-1),0);
  const rows=m=>Array.from({length:16},(_,i)=>i+1).filter(i=>m&bit(i-1));
  function count(m){let k=0;for(;m;m&=m-1)k++;return k}
  const own=hits(3,11), refs=[hits(1,7,9,12),hits(1,5,10,15)];
  const regular=hits(1,5,9,13);
  function euclid(){
    for(let r=0;r<16;r++){
      let m=0;
      for(let i=0;i<16;++i)if(((16+i-r)%16)*6%16<6)m|=bit(i);
      if((m&own)===own)return m^own;
    }
    throw Error('Missing rotation');
  }
  function random4(seed){
    let x=seed||1;
    const pool=rows(65535^own);let m=0;
    for(let i=0;i<4;i++){
      x^=x<<13;x^=x>>>17;x^=x<<5;
      m|=bit(pool.splice((x>>>0)%pool.length,1)[0]-1);
    }
    return m;
  }
  function describe(add) {
    const grid=own|add, a=rows(grid);
    const gaps=a.map((r,j)=>(a[(j+1)%a.length]+16-r)%16);
    const cost=gaps.reduce((s,n)=>s+n*n,0);
    const repeats=count((grid&255)&(grid>>>8));
    let anticipations=0, empty=0;
    for(let i=0;i<16;i+=4){
      if(!(grid&(15<<i)))empty++;
      if((grid&bit(i-1)) && !(grid&bit(i)))anticipations++;
    }
    // Reference-free preference for a recognisable motif with one varied
    // pair and one anticipation. A design hypothesis, not a groove measure.
    const loss=cost+6*empty+5*Math.abs(2-repeats)+4*Math.abs(1-anticipations);
    return {add,loss,cost,repeats,empty,anticipations};
  }
  const bank=[];
  for(let m=0;m<65536;m++)if(!(m&own)&&count(m)===4)bank.push(describe(m));
  bank.sort((a,b)=>a.loss-b.loss||a.add-b.add);
  function pick(ref,relation=0,blocked=0,limit=bank.length){
    let best=null,loss=Infinity,seen=0;
    for(const c of bank){
      if(c.add&blocked)continue;
      if(++seen>limit)break;
      const score=c.loss+relation*6*count(c.add&ref);
      if(score<loss){best=c;loss=score}
    }
    return best;
  }
  function suggestions(ref,mode=1,seed=71) {
    // When two algorithms produce the same placement, keep one stimulus only.
    const groups=[];
    const pairs=[['Regular',regular],['Random',random4(seed)],['Euclid',euclid()],
      ['Independent',pick(0).add],[mode>0?'Complement':'Follow',pick(ref,mode).add]];
    for(const [name,add] of pairs){
      const same=groups.find(g=>g.add===add);
      if(same)same.names.push(name);
      else groups.push({add,names:[name]});
    }
    return groups;
  }
  return {bit,hits,rows,count,own,refs,regular,euclid,random4,bank,pick,suggestions};
})();
if(typeof module!=='undefined')module.exports=GrooveStudy;
