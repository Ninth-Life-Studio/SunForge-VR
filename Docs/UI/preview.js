const get = id=>document.getElementById(id);
const q=new URLSearchParams(location.search);
const keys=Object.keys(design.options);
let choice=keys.includes(q.get('style'))?q.get('style'):design.selected||'A';
let scene=Object.keys(shots).includes(q.get('scene'))?q.get('scene'):'forge';
let phase=phases.some(p=>p[0]===q.get('state'))?q.get('state'):'demo', timer=null, playing=false;
const photo=()=>`<img alt="" src="reference/${shots[scene].image}.jpg">`;
const palette=t=>[t.surface,t.edge,t.text,t.active];
function tabs(id,items,handle){
  for(const [key,label] of items){
    const b=document.createElement('button');
    b.textContent=label;b.type='button';b.dataset.key=key;
    b.onclick=()=>{stop();handle(key);render()};get(id).append(b)
  }
}
function state(id,key){
  for(const b of get(id).children)b.setAttribute('aria-pressed',b.dataset.key===key?'true':'false');
}
function render() {
  const t=design.options[choice], s=shots[scene];
  state('styles',choice);state('scenes',scene);state('states',phase);
  const frame=get('stage');
  if(!frame.querySelector('img')?.getAttribute('src')?.includes(s.image))frame.innerHTML=photo();
  frame.querySelector('svg')?.remove();
  frame.insertAdjacentHTML('beforeend',renderOverlay(choice,scene,phase,'live',playing));
  get('theme').textContent=choice+'　'+t.name+'　·　'+t.type;
  get('desc').textContent=t.note;
  get('swatches').innerHTML=palette(t).map((c,i)=>`<span title="${['底色','强调','文字','保持'][i]}"><i style="background:${c}"></i>${c}</span>`).join('');
  get('caption').textContent=s.place+'　｜　'+s.rule;
}
function stop(){
  clearTimeout(timer);timer=null;playing=false;get('play').textContent='▶　播放引导'
}
function replay(){
  if(playing){stop();render();return}
  playing=true;get('play').textContent='■　停止播放';
  const seq=[['talk',design.metrics.idleSeconds],['hint',design.metrics.demoSeconds-design.metrics.idleSeconds],['demo',2.6],['hold',shots[scene].duration],['done',1.4]];
  function tick(){
    if(!seq.length){stop();return}
    const [p,d]=seq.shift();phase=p;render();timer=setTimeout(tick,d*1000);
  }
  tick();
}
function board(){
  document.body.classList.add('export');
  get('export').innerHTML=`<section class="sheet">
    <header><h1>悬炉铸日　<span style="font-size:25px;color:#ddbd81">手势引导</span></h1>
    <div class="scene-label">${shots[scene].place}　 /　 ${shots[scene].name.slice(3)}</div></header>
    ${Object.entries(design.options).map(([k,t])=>`<section class="row">
    <div><div class="letter">${k}</div><h2>${t.name}</h2><p>${t.words}</p><div class="samples">${palette(t).map(c=>`<i style="background:${c}"></i>`).join('')}</div></div>
    <div class="strip"><div class="stage">${photo()}${renderOverlay(k,scene,phase,k)}</div></div>
    </section>`).join('')}
    <footer><span>${phase==='demo'?'8 秒未操作　 /　 语音与手势演示':'手势引导　 /　 状态对比'}</span><span>局部对比　 ·　 剧本原画</span></footer></section>`;
}
if(q.has('sheet'))board();
else if(q.has('shot')){
  document.body.classList.add('export');
  get('export').innerHTML=`<div class="stage">${photo()}${renderOverlay(choice,scene,phase,'shot')}</div>`;
}else{
  tabs('styles',keys.map(k=>[k,k+'　'+design.options[k].name]),k=>choice=k);
  tabs('scenes',Object.entries(shots).map(([k,v])=>[k,v.name]),k=>scene=k);
  tabs('states',phases,k=>phase=k);
  get('play').onclick=replay;
  get('zoom').onclick=()=>get('stage').requestFullscreen();
  document.addEventListener('keydown',e=>{
    if(e.ctrlKey||e.altKey||e.metaKey)return;
    const key=e.key.toUpperCase();
    if(keys.includes(key))choice=key;
    else if(['ArrowLeft','ArrowRight'].includes(e.key)){
      const i=phases.findIndex(v=>v[0]===phase);
      phase=phases[(i+(e.key==='ArrowRight'?1:-1)+phases.length)%phases.length][0];
    }else return;
    stop();render();
  });
  render();
}
