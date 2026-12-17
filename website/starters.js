const starters = [
  ['Grass', [1,'Bulbasaur'], [152,'Chikorita'], [252,'Treecko'], [387,'Turtwig']],
  ['Fire', [4,'Charmander'], [155,'Cyndaquil'], [255,'Torchic'], [390,'Chimchar']],
  ['Water', [7,'Squirtle'], [158,'Totodile'], [258,'Mudkip'], [393,'Piplup']]
];
for (const [i, [type,...choices]] of starters.entries()) {
  const card = document.createElement('div');
  card.className = 'pick '+type;
  card.innerHTML = `<small>${type}</small><div class="switch"><button aria-label="Previous ${type} starter">‹</button><i aria-hidden="true"></i><button aria-label="Next ${type} starter">›</button></div><a aria-live="polite"></a>`;
  const link = card.querySelector('a');
  let index = i;
  function show(delta) {
    index = (index + delta + choices.length) % choices.length;
    const [id,name] = choices[index];
    card.querySelector('i').style.backgroundPosition = (-80*(i*4+index))+'px 0';
    link.textContent = name+' ↗';
    link.href = 'pokedex/index.html#pokemon/'+id;
  }
  card.querySelectorAll('button').forEach((button,j)=>button.onclick=()=>show(j?1:-1));
  show(0);
  document.getElementById('picks').append(card);
}
