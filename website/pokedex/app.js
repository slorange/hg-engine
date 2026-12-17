'use strict';
const {dex,chart,habitats,wild,babies}=DATA;
// Numeric power is the sort key. Hidden Power sorts by its maximum.
const moves={...DATA.moves,MOVE_HIDDEN_POWER:[
  'Hidden Power','Variable','Special','100',...DATA.moves.MOVE_HIDDEN_POWER.slice(4,6),
  'Power rises from 60 to 100 as you catch all 28 Unown forms. IVs determine the type until you set it with an Arceus Plate.'
]};
const $=id=>document.getElementById(id);
const stats=['HP','Attack','Defense','Sp. Atk','Sp. Def','Speed'];
const types=Object.keys(chart).sort();
const byId=Object.fromEntries(dex.map(p=>[p.id,p]));
const key=s=>s.toLowerCase().replace(/[^a-z0-9♀♂]/g,'');
const num=p=>'#'+String(p.id).padStart(3,'0');
const badge=t=>`<span class="type ${t}">${t}</span>`;
const badges=p=>p.types.map(badge).join('');
const sprite=(p,back=false)=>`<i aria-hidden="true" class="sprite ${back?'back':''}" style="background-position:${-80*(p.index%24)}px ${-80*Math.floor(p.index/24)}px"></i>`;
const link=p=>`#pokemon/${p.id}`;
const unique=a=>[...new Set(a)];
const children=p=>Object.keys(p.evo).map(id=>byId[id]);
const family=p=>[p,...children(p).flatMap(family)];
const allMoves=p=>new Set(Object.values(p.learn).flat().map(row=>row[1]));
for(const p of dex){
  for(const child of children(p))child.parent=p;
  p.total=p.stats.reduce((a,b)=>a+b);
  p.gen=[151,251,386,493,649,721,809,905,1025].findIndex(n=>n>=p.id)+1;
  p.pool=allMoves(p);
  p.stage=p.parent?(children(p).length?'Middle':'Final'):(children(p).length?'First':'Single');
}
function options(id,title,values){
  $(id).replaceChildren(...[new Option(title,''),...values.map(v=>Array.isArray(v)?new Option(v[1],v[0]):new Option(v,v))]);
}
options('type','All types',types);
options('second','Additional type',types);
options('gen','All generations',[1,2,3,4,5].map(n=>[n,n===5?'Gen 5+':'Gen '+n]));
options('stage','All stages',['First','Middle','Final','Single']);
options('ability','All abilities',unique(dex.flatMap(p=>p.abilities.map(a=>a[0]))).sort());
options('learnable','All moves',Object.entries(moves).map(([id,v])=>[id,v[0]]).sort((a,b)=>a[1].localeCompare(b[1])));
options('changed','All Pokémon',['Highlights','Any change','Base stats','Types','Abilities','Evolution','New species','Held items']);
options('sort','National №',['Name','Base stat total',...stats]);
function changed(p,f){
  const keys=Object.keys(p.changes);
  if(!f)return true;
  if(f==='Highlights')return keys.some(k=>stats.includes(k)||['Roster','Types','Abilities'].includes(k)||k.startsWith('→'));
  if(f==='Any change')return keys.length;
  if(f==='Base stats')return keys.some(x=>stats.includes(x));
  if(f==='Evolution')return keys.some(x=>x.startsWith('→'));
  return keys.includes(f==='New species'?'Roster':f);
}
function renderGrid(){
  const val=id=>$(id).value;
  const q=key(val('query').trim());
  const ts=[val('type'),val('second')].filter(Boolean);
  const list=dex.filter(p=>(!q||key(p.name).includes(q)||p.id===Number(q))&&
    ts.every(t=>p.types.includes(t))&&(!val('gen')||Math.min(p.gen,5)===+val('gen'))&&
    (!val('stage')||p.stage===val('stage'))&&(!val('ability')||p.abilities.some(a=>a[0]===val('ability')))&&
    (!val('learnable')||p.pool.has(val('learnable')))&&changed(p,val('changed')));
  const s=val('sort');
  if(s==='Name')list.sort((a,b)=>a.name.localeCompare(b.name));
  else if(s)list.sort((a,b)=>s==='Base stat total'?b.total-a.total:b.stats[stats.indexOf(s)]-a.stats[stats.indexOf(s)]);
  $('count').textContent=list.length+' Pokémon';
  const active=[...$('advanced').children].filter(x=>x.value).length;
  $('more').textContent='☷  More filters'+(active?' ('+active+')':'');
  $('grid').innerHTML=list.map(p=>`<a class="card ${p.types[0]}" href="${link(p)}"><small>${num(p)}</small>${changed(p,'Highlights')?'<b title="Stat, type, ability, evolution or roster change">◆</b>':''}${sprite(p)}<strong>${p.name}</strong><div>${badges(p)}</div>${s&&s!=='Name'?`<em>${s} · ${s==='Base stat total'?p.total:p.stats[stats.indexOf(s)]}</em>`:''}</a>`).join('')||'<p class="empty">No matches. Try resetting the filters.</p>';
}
$('filters').oninput=renderGrid;
$('filters').onsubmit=e=>e.preventDefault();
$('filters').onreset=()=>queueMicrotask(renderGrid);
$('more').onclick=()=>{
  $('advanced').hidden=!$('advanced').hidden;
  $('more').setAttribute('aria-expanded',!$('advanced').hidden);
};
const shine=$('shine');
shine.onclick=()=>shine.setAttribute('aria-pressed',document.body.classList.toggle('shiny'));

const panel=(name,body,wide='')=>`<section class="${wide}"><h2>${name}</h2>${body}</section>`;
const facts=rows=>`<dl>${rows.map(([name,value])=>`<div><dt>${name}</dt><dd>${value}</dd></div>`).join('')}</dl>`;
function gender(n){
  if(n===255)return 'Genderless';
  const f=({0:0,31:12.5,63:25,127:50,190:75,191:75,222:87.5,254:100})[n];
  return `${100-f}% ♂ · ${f}% ♀`;
}
const yieldText=ev=>ev.map((v,i)=>v?v+' '+stats[i]:'').filter(Boolean).join(', ')||'None';
function changes(p){
  const show=(k,v)=>k==='EV yield'?yieldText(v):k==='Gender ratio'?gender(v):Array.isArray(v)?v.join(' / '):v;
  return Object.entries(p.changes).map(([k,[a,b]])=>`<div class="diff"><strong>${k}</strong><span>${show(k,a)} → <b>${show(k,b)}</b></span></div>`).join('')||'No differences in the compared fields.';
}
function defense(p){
  const groups={};
  for(const t of types){
    const mult=p.types.reduce((v,d)=>v*(chart[t][d]??1),1);
    (groups[mult]??=[]).push(t);
  }
  return [4,2,1,0.5,0.25,0].filter(m=>groups[m]).map(m=>`<div class="match"><b>${m}×</b><div>${groups[m].map(badge).join('')}</div></div>`).join('')+'<p>Incoming damage before abilities and battle effects.</p>';
}
function tree(root,p){
  return `<div class="branch"><a class="node ${root===p?'here':''}" href="${link(root)}">${sprite(root)}${root.name}</a><div>${children(root).map(child=>`<div class="edge"><span>${root.evo[child.id].join('<br>or ')} →</span>${tree(child,p)}</div>`).join('')}</div></div>`;
}
function encounter(p,root){
  const h=family(root).map(x=>habitats[key(x.name)]).find(Boolean);
  if(!h)return 'No family habitat recorded.';
  const areas=new Map();
  for(const r of h.routes){
    const [name,list]=r.split(': ');
    areas.set(name,unique([...(areas.get(name)||[]),...list.split(', ')]));
  }
  const paths=[...areas].map(([name,list])=>[name,list.join(', ')]);
  const methods=unique(paths.flatMap(r=>(r[1]||'').split(', '))).filter(Boolean);
  const rule=wild.find(x=>key(x.to)===key(p.name));
  let stage=babies.includes(p.name)?'Only the special low-level baby roll can produce this stage in ordinary habitats.':'';
  if(p.parent&&!babies.includes(p.parent.name)){
    stage=({fixed:'Eligible from level '+rule?.min_level+'.',natural_item:'Wild evolution chance rises from 0% at level 15 or five levels after the previous stage becomes available, whichever is later, to 100% at level 60.',
    trainer_item:'This stage is excluded from random wild evolution.',friendship:'Wild stage selection skips friendship evolutions.'})[rule?.method]||
    (p.parent.evo[p.id][0].startsWith('Lv.')?'Wild stage threshold · '+p.parent.evo[p.id][0]+'.':'');
  }
  return `<h3>${h.name} family · ${h.rarity}</h3>
  ${facts([['Family source',h.special],['Habitat',h.terrain.join(', ')],['Methods',methods.join(', ')],['Time',h.time],['Required location',h.fixed]].filter(r=>r[1]))}
  <p>${stage}</p>${paths.length?`<p>Each save assigns families to compatible areas. The rolled level determines the stage. These are candidates for the family, not guaranteed sightings of ${p.name}.</p>
  <details><summary>Possible areas (${paths.length})</summary>${facts(paths)}</details>`:'<p>No random habitat listed for this family. Special sources may apply only to an earlier stage or be unavailable in this release.</p>'}`;
}
function held(p){
  if(p.id===201)return 'TM10 · Hidden Power (50%). Otherwise no held item.';
  const [a,b]=p.held;
  if(a===b&&a!=='None')return a+' · 100%';
  return facts([[a,'65% · 70% with Compound Eyes'],[b,'15% · 30% with Compound Eyes']].filter(x=>x[0]!=='None'))+
  '<p>If the species roll gives no item, there’s a 50% chance of a random Berry or Apricorn. A lead with Compound Eyes guarantees that fallback.</p>';
}


function learnsets(p){
  const sets={...p.learn};
  const earlier=[];
  for(let a=p.parent;a;a=a.parent){
    for(const [lv,m] of [...a.learn.Level,...(a.learn.Evolution||[])]){
      if(!p.pool.has(m))earlier.push([a.name+' · '+lv,m]);
    }
  }
  if(earlier.length)sets['Before evolution']=earlier;
  const sources=['Level','Evolution','TM','HM','Egg','Tutor','Before evolution'].filter(t=>sets[t]?.length);
  const enabled=new Set(['Level']);
  const columns=['Source','Move','Type','Category','Power','Acc.','PP'];
  const labels={Level:'Level up'};
  $('learn').innerHTML=`<div class="tabs" role="group" aria-label="Learning methods"><button id="allMoves">All</button>${sources.map(t=>`<button data-method="${t}">${labels[t]||t} (${sets[t].length})</button>`).join('')}</div>
    <div class="controls"><input type="search" placeholder="Find a move" aria-label="Find a move" id="moveQuery"><select id="moveType" aria-label="Move type"></select><select id="category" aria-label="Damage category"></select></div>
    <p id="moveHint"></p><div class="move heading">${columns.map(c=>`<button>${c}</button>`).join('')}</div><div id="rows"></div>`;
  options('moveType','All types',[...types,'Variable']);
  options('category','All categories',['Physical','Special','Status']);
  const buttons=[...$('learn').querySelectorAll('[data-method]')];
  const headers=[...$('learn').querySelectorAll('.heading button')];
  const collator=new Intl.Collator('en',{numeric:true});
  let column=0, direction=1;
  function draw(){
    buttons.forEach(b=>b.setAttribute('aria-pressed',enabled.has(b.dataset.method)));
    $('allMoves').setAttribute('aria-pressed',enabled.size===sources.length);
    headers.forEach((b,i)=>{
      b.textContent=columns[i]+(column===i?(direction===1?' ↑':' ↓'):'');
      b.setAttribute('aria-label','Sort by '+columns[i]+(column===i&&direction===1?' descending':' ascending'));
    });
    const grouped=new Map(), rank=new Map();
    for(const method of sources){
      if(!enabled.has(method))continue;
      for(const [source,m] of sets[method]){
        if(!grouped.has(m)){grouped.set(m,[]);rank.set(m,sources.indexOf(method));}
        grouped.get(m).push(method==='Level'?'Lv. '+source:source);
      }
    }
    const query=key($('moveQuery').value);
    const rows=[...grouped].filter(([m])=>{
      const [name,t,c]=moves[m];
      return key(name).includes(query)&&(!$('moveType').value||$('moveType').value===t)&&(!$('category').value||$('category').value===c);
    });
    rows.sort(([a,sa],[b,sb])=>{
      if(column===0)return direction*(rank.get(a)-rank.get(b)||collator.compare(sa[0],sb[0]));
      const x=moves[a][column-1],y=moves[b][column-1];
      if(column>=4&&(!+x||!+y))return Number(!+x)-Number(!+y);
      return direction*collator.compare(x,y);
    });
    $('moveHint').textContent=rows.length+' moves · ★ Same-type attack bonus. Select a move for its effect.'+(enabled.has('TM')?' TM10 is exclusive to wild Unown.':'');
    $('rows').innerHTML=rows.map(([m,methods])=>{
      const [name,t,c,power,acc,pp,desc]=moves[m];
      return `<details><summary class="move"><span>${unique(methods).join('<br>')}</span><strong>${name}${p.types.includes(t)&&c!=='Status'?' <b>★</b>':''}</strong>${badge(t)}<span>${c}</span><span>${m==='MOVE_HIDDEN_POWER'?'60–100':+power?power:'—'}</span><span>${+acc?acc+'%':'—'}</span><span>${pp}</span></summary><p>${desc}</p></details>`;
    }).join('')||(enabled.size?'<p>No matching moves.</p>':'<p>Choose a learning method or select All.</p>');
  }
  buttons.forEach(b=>b.onclick=()=>{
    const t=b.dataset.method;
    if(enabled.has(t))enabled.delete(t);else enabled.add(t);
    draw();
  });
  $('allMoves').onclick=()=>{
    if(enabled.size===sources.length)enabled.clear();else sources.forEach(t=>enabled.add(t));
    draw();
  };
  headers.forEach((b,i)=>b.onclick=()=>{
    direction=i===column?-direction:i>=4?-1:1;
    column=i;
    draw();
  });
  $('learn').oninput=draw;
  draw();
}
function details(p){
  let root=p;
  while(root.parent)root=root.parent;
  const nav=(offset,arrow)=>{
    const next=dex[(p.index+offset+dex.length)%dex.length];
    return `<a href="${link(next)}" aria-label="${next.name}">${arrow} ${num(next)}</a>`;
  };
  $('detail').innerHTML=`<nav><a href="#">← Pokédex</a><div>${nav(-1,'‹')} ${nav(1,'›')}</div></nav>
  <div class="panels">
  <section class="wide profile ${p.types[0]}"><div class="portrait">${sprite(p)}<div id="spriteTools"><button id="flip">↻ Turn around</button></div></div>
  <div><small>${num(p)} &nbsp; / &nbsp; GEN ${p.gen}</small><h1>${p.name}</h1>${badges(p)}<h3>${p.category} · ${p.height} m · ${p.weight} kg</h3><p>${p.entry}</p></div></section>
  ${panel('Base stats',stats.map((s,i)=>`<div class="stat"><span>${s}</span><strong>${p.stats[i]}</strong><div><i style="width:${p.stats[i]/2.55}%"></i></div></div>`).join('')+`<h3>Total &nbsp; ${p.total}</h3>`)}
  ${panel('Abilities',p.abilities.map(([name,desc,h])=>`<h3>${name} ${h?'<small>Hidden</small>':''}</h3><p>${desc}</p>`).join(''))}
  ${panel('Wandering Heart changes',changes(p)+'<p>Compared with original HeartGold. Learnset changes and the global addition of hidden abilities are excluded.</p>','wide changes')}
  ${panel('Type effectiveness',defense(p))}
  ${panel('Breeding & training',facts([['Egg groups',p.eggs.join(' / ')],['Gender',gender(p.gender)],['Egg cycles',p.cycles],['Catch rate',p.catchRate],['Starting Friendship',p.friendship],['Base EXP Yield',p.exp],['Growth',p.growth],['EV yield',yieldText(p.ev)]]))}
  ${panel('Evolution family',tree(root,p),'wide')}
  ${panel('Encounters',encounter(p,root))}
  ${panel('Wild held items',held(p))}
  ${panel('Learnset','<div id="learn"></div>','wide')}
  </div>`;
  $('spriteTools').append(shine);
  $('flip').onclick=()=>document.querySelector('.portrait .sprite').classList.toggle('back');
  learnsets(p);
}
let scrollPosition=0;
history.scrollRestoration='manual';
function route(){
  const p=byId[location.hash.match(/^#pokemon\/(\d+)$/)?.[1]];
  if(p&&!$('home').hidden)scrollPosition=scrollY;
  $('home').hidden=!!p;
  $('detail').hidden=!p;
  document.title=(p?p.name+' · ':'')+'Pokédex · Wandering Heart';
  if(p)details(p);
  else document.querySelector('.bar label').before(shine);
  window.scrollTo(0,p?0:scrollPosition);
}
window.onhashchange=route;
renderGrid();
route();

