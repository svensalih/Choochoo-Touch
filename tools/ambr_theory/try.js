(() => {
  const $ = id=>document.getElementById(id);
  const number = i=>String(i+1).padStart(2,'0');
  let hits=[0];
  const cells=sequence(16).map(i=>{
    const button=document.createElement('button');
    button.textContent=number(i);
    button.onclick=()=>{
      if (hits.includes(i)) hits=hits.filter(a=>a!==i);
      else hits.push(i);
      hits.sort((a,b)=>a-b);
      render(true);
    };
    $('cells').append(button);
    $('why').add(new Option('Steg '+number(i),String(i)));
    return button;
  });
  const diagram=(label, fixed, extras, ideal=false)=>{
    const lane=document.createElement('div');
    lane.textContent=label;
    const bar=document.createElement('div');
    bar.className='bar';
    for (const i of sequence(16)) {
      const cell=document.createElement('b');
      const code=ideal && fixed.includes(i) ? '◇' : fixed.includes(i) ? '●' : extras.includes(i) ? '+' : '·';
      cell.textContent=code;
      cell.className=code==='●'?'on':code==='+'?'new':'';
      bar.append(cell);
    }
    bar.setAttribute('aria-label','Steg '+fixed.concat(extras).sort((a,b)=>a-b).map(number).join(', '));
    lane.append(bar);
    $('draw').append(lane);
  };
  function render(reset) {
    cells.forEach((b,i)=>{
      b.setAttribute('aria-pressed',String(hits.includes(i)));
      b.disabled=hits.length===1 && hits[0]===i;
    });
    const base=baseline(16,hits);
    const goal=$('goal'), rise=$('rise'), count=hits.length;
    const target=Math.max(count,Math.min(+goal.value,count+base.slots.length));
    goal.min=count; goal.max=count+base.slots.length; goal.value=target;
    goal.disabled=!base.slots.length;
    const extra=target-count;
    $('g').textContent=target+' slag';
    rise.max=extra; rise.disabled=!extra;
    if (reset) rise.value=extra;
    const now=+rise.value;
    $('r').textContent='+'+now+' av '+extra;
    const x=adapt(16,hits,base.slots,extra), plan=choose(16,hits,base,x);
    $('draw').replaceChildren();
    diagram('Dagens Fill',hits,base.order.slice(0,now));
    diagram('Euklidiskt mål vid '+target+' slag',x.ideal,[],true);
    diagram('Förslaget just nu',hits,plan.order.slice(0,now));
    $('verdict').textContent=(!base.slots.length ? 'Inga tillgängliga luckor efter ett slag.' :
      !extra ? 'Öka målet för att lägga till slag.' :
      plan.fallback ? 'Dagens Fill ger jämnare avstånd vid målet. Förslaget behåller dess ordning.' :
      !plan.missed ? 'Exakt euklidiskt vid målet. Alla dina slag ligger kvar.' :
      'Anpassat. Antal slag utanför idealet vid målet är '+plan.missed+'.')+
      (hits[0]>0 ? ' Steg före din första not saknar källa.' : '');
    const i=+$('why').value, q=plan.order.indexOf(i);
    let reason;
    if (hits.includes(i)) reason='Du har lagt slaget själv. Det ligger kvar i alla lägen.';
    else if (!base.from[i]) reason='Före första användbara slaget saknas ett ljud att upprepa.';
    else if (q<0) reason='Paus. Andra luckor fick företräde vid valt mål.';
    else reason='Extraslag '+(q+1)+' i turordningen. '+(plan.fallback?'Dagens Fill valde en stor lucka. ':
      x.ideal.includes(i)?'Steget ligger på målmönstret. ':'Egna slag kräver en extra plats utanför målet. ')+
      'Med Repeat hämtas ljudet från steg '+number(base.from[i]-1)+'. '+(q<now?'Aktivt nu.':'Höj uppbyggnaden för att nå det.');
    $('answer').textContent=reason;
  }
  document.querySelectorAll('[data-p]').forEach(b=>b.onclick=()=>{
    const i=Number(b.dataset.p)-1;
    hits=[[0],[0,4,8,12],[0,1]][i];
    $('goal').min=1; $('goal').max=16; $('goal').value=i===2?3:5;
    $('why').value=String([7,10,8][i]); render(true);
  });
  $('goal').oninput=()=>render(true);
  $('rise').oninput=$('why').onchange=()=>render(false);
  $('why').value='7'; render(true);
})();
