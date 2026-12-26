'use strict';
const byId=id=>document.getElementById(id);
const video=byId('film'), canvas=byId('room'), ctx=canvas.getContext('2d',{alpha:false});
const bar=byId('timebar'),soloBar=byId('listenbar'),toggle=byId('toggle');
const intro=12, end=20.5;
let scene,position=0, playing=false, still=true, resume=false, transition='even',cue=7.1;
let epoch=0,muted=false,solo=-1,pick=0;
const clips=[
 ['A-Window','窗边','钢琴 · 弦乐'],
 ['B-Echo','隔云','古琴 · 箫'],
 ['C-Halo','微光','合成器 · 玻璃泛音']
].map(([file,name,detail],i)=>{
  const track=new Audio('Audio/'+file+'.mp3');
  track.preload='auto';
  const row=document.createElement('div');
  row.className='track';
  row.innerHTML='<button class="pick"><b>'+file[0]+'</b><span>'+name+'<small>'+detail+'</small></span></button><button class="listen" aria-label="单听'+name+'">单听</button>';
  byId('tracks').appendChild(row);
  row.firstChild.onclick=()=>select(i);
  row.lastChild.onclick=()=>audition(i);
  track.onended=()=>{if(solo===i)stopSolo()};
  track.ontimeupdate=()=>{if(solo===i){soloBar.max=track.duration||24;progress(soloBar,track.currentTime)}};
  return {track,row};
});
function progress(input,t){
  input.value=t; input.style.setProperty('--p',100*t/Number(input.max)+'%');
}
function controls(){
  toggle.classList.toggle('playing',playing);
  toggle.setAttribute('aria-label',playing?'暂停':'播放');
  clips.forEach(({row},i)=>{
    row.classList.toggle('active',pick===i&&!muted);
    row.firstChild.setAttribute('aria-pressed',pick===i&&!muted);
    row.lastChild.textContent=solo===i?'停止':'单听';
    row.lastChild.classList.toggle('on',solo===i);
  });
  byId('mute').setAttribute('aria-pressed',muted);
  byId('mute').textContent=muted?'开启配乐':'关闭配乐';
  soloBar.hidden=solo<0;
}
function stopSolo(){
  if(solo<0)return;
  clips[solo].track.pause();solo=-1;controls();
}
function message(e){
  if(e.name!=='AbortError')byId('notice').textContent='播放失败。请确认整个预览目录已保留，或打开下方的 MP4。';
}
function audition(i){
  if(solo===i){stopSolo();return}
  pause();stopSolo();
  solo=i;pick=i;muted=false;
  const track=clips[i].track;
  progress(soloBar,0);track.currentTime=0;track.volume=.8;track.play().catch(message);
  controls();
}
function select(i){
  stopSolo();
  clips[pick].track.pause();pick=i;muted=false;
  sync(true);controls();
}
function sync(force){
  if(solo>=0)return;
  const music=clips[pick].track;
  if(!playing || muted || position<cue){if(!music.paused)music.pause();return}
  const t=position-cue;
  music.volume=.631*Math.min(1,Math.max(0,(end-position)/1.85));
  if(force || Math.abs(music.currentTime-t)>.17)music.currentTime=t;
  if(music.paused)music.play().catch(message);
}
function render(){
  const after=position>=intro;
  canvas.hidden=!still&&!after;
  video.hidden=still||after;
  if(still||after)scene.draw(ctx,still?4.8:position-intro,transition);
  progress(bar,position);
  byId('time').textContent='00:'+position.toFixed(1).padStart(4,'0');
  let last=null;
  document.querySelectorAll('[data-at]').forEach(btn=>{
    btn.classList.remove('here');
    if(+btn.dataset.at<=position) last=btn;
  });
  if(last&&!still)last.classList.add('here');
}
function pause(){
  playing=false;video.pause();
  if(solo<0)clips[pick].track.pause();
  controls();
}
function go(t,run){
  if(!scene)return;
  stopSolo();pause();still=false;position=Math.max(0,Math.min(end,t));
  playing=run&&position<end;
  if(position<intro){
    video.currentTime=position;
    if(playing)video.play().catch(e=>{if(e.name!=='AbortError'){pause();message(e)}});
  }else epoch=performance.now()-position*1000;
  sync(true);render();controls();
}
function step(){
  if(!playing)return;
  if(position<intro){
    position=video.currentTime;
    if(video.ended||position>=intro-.003){
      position=intro;epoch=performance.now()-intro*1000;video.pause();
    }
  }else position=Math.min(end,(performance.now()-epoch)/1000);
  sync(false);render();
  if(position>=end)pause();
}
function loop(){step();requestAnimationFrame(loop)}
function togglePlay(){if(playing)pause();else go(position>=end?0:position,true)}
toggle.onclick=togglePlay;
byId('stage').onclick=event=>{if(event.detail<2)togglePlay()};
function fullscreen(){
  if(document.fullscreenElement)document.exitFullscreen();
  else byId('stage').requestFullscreen().catch(message);
}
byId('full').onclick=fullscreen;
byId('stage').ondblclick=fullscreen;
document.addEventListener('keydown',e=>{
  if(e.code==='Space'&&!/BUTTON|INPUT/.test(e.target.tagName)){e.preventDefault();togglePlay()}
});
document.addEventListener('visibilitychange',()=>{if(document.hidden&&playing)pause()});
document.querySelectorAll('[data-at]').forEach(el=>el.onclick=()=>go(+el.dataset.at,true));
function choose(parent,btn){
  byId(parent).querySelectorAll('button').forEach(el=>el.setAttribute('aria-pressed',el===btn));
}
document.querySelectorAll('[data-mode]').forEach(el=>el.onclick=()=>{
  transition=el.dataset.mode;choose('fade',el);go(11.12,true);
});
document.querySelectorAll('[data-cue]').forEach(el=>el.onclick=()=>{
  cue=+el.dataset.cue;choose('cue',el);go(6.08,true);
});
byId('mute').onclick=()=>{stopSolo();muted=!muted;sync(true);controls()};
bar.oninput=()=>{resume=playing||resume;go(Number(bar.value),false)};
bar.onchange=()=>{if(resume)go(Number(bar.value),true);resume=false};
soloBar.oninput=()=>{if(solo>=0){clips[solo].track.currentTime=+soloBar.value;progress(soloBar,+soloBar.value)}};
async function load(src){const img=new Image();img.src=src;await img.decode();return img}
Promise.all([load('Room.png'),load(sunForgeLocation)]).then(([room,mask])=>{
  scene=makeSunForgeScene((w,h)=>Object.assign(document.createElement('canvas'),{width:w,height:h}),room,mask);
  controls();render();toggle.disabled=false;loop();
}).catch(message);

