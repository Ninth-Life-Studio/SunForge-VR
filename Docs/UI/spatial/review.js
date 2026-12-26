const el=id=>document.getElementById(id);
const query=new URLSearchParams(location.search);
const sceneButtons=[...document.querySelectorAll('[data-scene]')], momentButtons=[...document.querySelectorAll('[data-time]')];
const canvas=el('screen');
const guideButtons=[...document.querySelectorAll('[data-guide]')];
let guide=query.get('guide')==='single'?'single':'jade';
let autoHands=!['jade','single'].includes(query.get('guide'));
let current=query.get('scene')==='spring'?'spring':'forge';
let time=0, live=false, seq, prev, raf;
function paint(t) {
  time=Math.min(duration,Math.max(0,t));
  seq.draw(current,time,guide);
  guideButtons.forEach(b=>b.setAttribute('aria-pressed',String(b.dataset.guide===guide)));
  el('clock').textContent=time.toFixed(1)+' / '+duration+' s';
  el('seek').value=time;
  const moment=time<1.9?0:time<3?1:time<4.78?2:time<6.54?3:4;
  momentButtons.forEach((b,n)=>b.setAttribute('aria-pressed',String(n===moment)));
}
function animate(now){
  if(!live)return;
  time+=Math.min(.1,(now-prev)/1000);prev=now;
  if(time>duration) {
    time=0;
    if(!query.has('scene')) switchScene(current==='forge'?'spring':'forge');
  }
  paint(time);
  raf=requestAnimationFrame(animate);
}
function play(want) {
  cancelAnimationFrame(raf);live=want;
  el('play').textContent=live?'暂停':'播放';
  prev=performance.now();if(want)raf=requestAnimationFrame(animate);
}
function switchScene(next){
 current=next;
 if(autoHands)guide=next==='spring'?'single':'jade';
 document.body.dataset.scene=next;
 const s=story[next];
 sceneButtons.forEach(b=>b.setAttribute('aria-pressed',String(b.dataset.scene===next)));
 el('description').textContent=s.explain;
 el('forming').textContent=s.intro;
 el('out').textContent=s.out;
}
function seek(t) {play(false);paint(Number(t))}
async function init(){
  seq=await makeSequence(canvas);
  el('starting').remove();
  window.sequence=seq;window.seekFrame=(s,t)=>{switchScene(s);seek(t)};
  el('seek').oninput=e=>seek(e.target.value);
  sceneButtons.forEach(b=>b.onclick=()=>{switchScene(b.dataset.scene);paint(live?0:time)});
  momentButtons.forEach(b=>b.onclick=()=>seek(b.dataset.time));
  guideButtons.forEach(b=>b.onclick=()=>{
     autoHands=false;guide=b.dataset.guide;
     paint(live?0:time<2.95?time:1.62);
  });
  el('restart').onclick=()=>{paint(0);play(true)};
  el('play').disabled=false;el('play').onclick=()=>play(!live);
  el('enlarge').onclick=()=>canvas.requestFullscreen();
  document.addEventListener('keydown',e=>{
    if(e.code==='Space' && e.target.tagName!=='BUTTON'){
      e.preventDefault();play(!live)
    }
    if(e.key==='1'||e.key==='2'){switchScene(e.key==='1'?'forge':'spring');paint(time)}
    if(e.key==='Escape' && document.fullscreenElement)document.exitFullscreen();
  });
  document.addEventListener('visibilitychange',()=>{prev=performance.now()});
  window.addEventListener('pagehide',e=>{if(!e.persisted)seq.dispose()});
  switchScene(current);
  if(query.has('t'))seek(query.get('t'));else {paint(0);play(true)}
}
init().catch(err=>{el('starting').textContent='预览未能载入，请检查浏览器的 WebGL 支持。';console.error(err)});
