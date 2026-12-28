// Isolated one-bar study, not part of the application. 01 is the low bit.
const ReferenceStudy=(()=>{
  function propose(ref,own,blocked,count,mode) {
    if (!ref || mode==='original') return 0;
    const legal=(mode==='with' ? ref:~ref)&~(own|blocked)&65535;
    let added=0;
    for(let n=0;n<count;n++){
      let best=-1,score=-1;
      const used=own|added;
      for(let i=0;i<16;++i){
        if(!((legal&~added)&(1<<i)))continue;
        // Spread the new hits around the written ones. For equal gaps,
        // favour a repeated half-bar motif, then the pulse or off-beat.
        let d=8;
        for(let j=0;j<16;++j)if(used&(1<<j))d=Math.min(d,Math.abs(i-j),16-Math.abs(i-j));
        const repeat=!!(used&(1<<(i^8)));
        const weight=mode==='with'?[3,0,1,0]:[1,0,3,2];
        const value=8*d+4*repeat+weight[i%4];
        if(value>score){best=i;score=value}
      }
      if(best<0)break;
      added|=1<<best;
    }
    return added;
  }
  return {propose};
})();
if(typeof module!=='undefined')module.exports=ReferenceStudy;
