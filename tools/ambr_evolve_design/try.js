// Input: output of the C++ probe. No reimplementation of Evolve's musical decisions.
(() => {
  const $=id=>document.getElementById(id);
  const two=x=>String(x).padStart(2,'0');
  let selected=3;
  const rows=Array.from({length:16},(_,i)=>{
    const b=document.createElement('button');
    b.className='row'; b.id='r'+(i+1);
    b.onclick=()=>{selected=i+1; render()};
    $('list').append(b);
    return b;
  });
  const sceneName=['Repeat','Existing','Scale','Repeat','Scale'];
  function render() {
    const scene=+$('case').value, ticks=+$('moment').value;
    const set=data.filter(v=>v[0]===scene && v[1]===ticks);
    const total=set.filter(v=>v[4]>0).length;
    const method=sceneName[scene];
    $('type').textContent=method;
    $('count').textContent=scene===4?'No Root Note':'+4 hits';
    $('progress').textContent=scene===4?'Needs Root Note':(ticks===48?'Building ':'Hold ')+'+'+total+' of 4';
    $('caption').textContent=method+' · +'+total;
    set.forEach((v,i)=>{
      const [, ,n,rank,from,tone,ct,vol,time,anchor]=v;
      const name=tone===45?(ct===0?'A2':ct>0?'B2':'G2'):tone?'Chop '+tone:time?'Timing':'·';
      const cell=rows[i];
      cell.replaceChildren();
      for(const field of [(from?'+':'')+two(n),name,from?two(from):tone?'Own':'·']) {
        const part=document.createElement('span');
        part.textContent=field;
        cell.append(part);
      }
      cell.classList.toggle('added',from>0);
      cell.setAttribute('aria-pressed',String(n===selected));
      cell.setAttribute('aria-label','Step '+n+', '+(from?'added ':'')+name+(from?', from '+from:''));
      if(n!==selected) return;
      let first,second,why;
      if(from) {
        first=two(n)+' · '+name+' from '+two(from);
        second='#'+rank+' of 4 · '+(ct?(ct>0?'+':'')+(ct/100)+' st':method)+' · '+vol+'%';
        why='Extraslag '+rank+' av fyra. ';
        if(scene===1) {
          const base=data.find(x=>x[0]===scene && x[1]===96 && x[2]===n)[4];
          why+=base!==from?'Mutation har bytt källa från rad '+two(base)+' till '+two(from)+'.':
            'Existing hämtar ett av de skrivna ljuden. Källan är rad '+two(from)+'.';
        } else if(ct) {
          why+='A2 är samplingens grundton. Scale väljer '+name+' i a-moll, '+Math.abs(ct/100)+' halvtoner '+(ct>0?'upp.':'ned.');
        } else why+='Repeat hämtar ljudet från den föregående användbara raden '+two(from)+'.';
        why+=' Här står Ghost Notes på 40 % av källans nivå.';
      } else if(tone) {
        first=two(n)+' · Written hit'; second='Kept by Fill';
        why='Du har själv skrivit det här slaget. Fill låter det ligga kvar. Andra delar av Evolve kan fortfarande påverka det.';
      } else if(time) {
        first=two(n)+' · Row has timing'; second='Kept · +1 tick';
        why='Raden innehåller redan en tidsförskjutning. Fill skyddar den även om noten är tom.';
      } else if(scene===4) {
        first=two(n)+' · Needs Root Note'; second='Scale · No target';
        why='Absolut Scale behöver samplingens grundton. Kontrollera Root Note i Instr. Ingen ny ton har gissats.';
      } else if(!anchor) {
        first=two(n)+' · No source'; second='After timing data';
        why='Tidsvärdet på föregående rad avslutade området. Repeat behöver ett nytt skrivet slag.';
      } else if(rank && rank<=4) {
        first=two(n)+' · Waiting'; second='Extra '+rank+' of 4';
        why='Målet innehåller det här slaget. Hittills har bara '+total+' extraslag blivit aktiva. Välj Vid målet.';
      } else {
        first=two(n)+' · Rest'; second='Rank '+rank+' · Goal 4';
        why='Luckan är möjlig men andra luckor har högre prioritet. Målet är fyra extraslag.';
      }
      $('explain').textContent=first+'\n'+second;
      $('guide').textContent=why;
    });
  }
  $('open').onclick=()=>{
    $('overview').hidden=true; $('steps').hidden=false;
    $('open').setAttribute('aria-expanded','true');
    rows[selected-1].focus({preventScroll:true});
    $('list').scrollTop=Math.max(0,selected-3)*48;
  };
  $('close').onclick=()=>{
    $('steps').hidden=true; $('overview').hidden=false;
    $('open').setAttribute('aria-expanded','false');
    $('open').focus({preventScroll:true});
  };
  $('case').onchange=$('moment').onchange=render;
  render();
})();
