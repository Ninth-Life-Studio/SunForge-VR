'use strict';
const get=id=>document.getElementById(id);
const movie=get('movie'),live=get('live'),time=get('time'),width=get('width');
const background=new Image();
const engine=ForgeView(live,(w,h)=>Object.assign(document.createElement('canvas'),{width:w,height:h}),background);
let id=0,room=false,weight=1,loaded=false,rate=1,playing=!matchMedia('(prefers-reduced-motion:reduce)').matches;
let t=playing?0:4.4,last=performance.now(),dirty=true;
background.onload=()=>{dirty=true};background.src='../v01/Room.png';
function meter(el,v){
  el.value=v;el.style.setProperty('--pct',100*(v-Number(el.min))/(el.max-el.min)+'%');
}
function show(){
  const custom=weight!==1||!loaded||!playing||movie.paused||movie.seeking;
  live.hidden=!custom;
  if(custom && (dirty||playing))engine.draw(t,id,weight,room);
  dirty=false;
  meter(time,t);get('count').textContent=t.toFixed(2)+' / 7.60';
}
function frame(now){
  if(playing){
    if(weight===1&&loaded&&!movie.paused&&!movie.seeking)t=movie.currentTime;
    else t=(t+Math.max(0,Math.min(.12,(now-last)*.001))*rate)%engine.duration;
  }
  last=now;
  if(playing||dirty)show();
  requestAnimationFrame(frame);
}
function sync(){
  dirty=true;
  get('glyph').setAttribute('d',playing?'M4 3h4v14H4zm8 0h4v14h-4z':'M5 2L18 10L5 18Z');
  get('play').setAttribute('aria-label',playing?'暂停':'播放');
  if(loaded){
    if(playing&&weight===1){
      movie.currentTime=t>=engine.duration?0:t;
      movie.playbackRate=rate;
      movie.play().catch(()=>{dirty=true});
    }else movie.pause();
  }
  last=performance.now();
  show();
}
function select(i,r){
  id=i;room=r;movie.pause();loaded=false;
  const path=(id?'B-SolarPlumes':'A-CloudScroll')+(room?'-Room':'')+'.mp4';
  get('source').href=path;movie.src=path;
  get('note').textContent=(id?'三股金羽绕日心错开旋出，羽梢各自回卷。':'金丝从日心向两侧游走，在每处弯头卷成小涡。')+(room?'桌面稍后亮起。':'');
  for(const [key,active] of Object.entries({a:!id,b:!!id,plain:!room,room}))get(key).setAttribute('aria-pressed',active);
  sync();
}
movie.onloadeddata=()=>{loaded=true;sync()};
movie.onerror=()=>{loaded=false;dirty=true};
get('a').onclick=()=>select(0,room);get('b').onclick=()=>select(1,room);
get('room').onclick=()=>select(id,true);get('plain').onclick=()=>select(id,false);
get('play').onclick=()=>{playing=!playing;sync()};
get('picture').onclick=()=>get('play').click();
get('restart').onclick=()=>{t=0;playing=true;sync()};
get('full').onclick=()=>document.fullscreenElement?document.exitFullscreen():get('stage').requestFullscreen();
get('picture').ondblclick=get('full').onclick;
time.oninput=()=>{playing=false;t=+time.value;sync()};
width.oninput=()=>{
  weight=width.value/100;
  get('reset').textContent=width.value+'%';
  meter(width,width.value);sync();
};
get('reset').onclick=()=>{width.value=100;width.oninput()};
get('speed').onchange=e=>{rate=+e.target.value;movie.playbackRate=rate};
document.addEventListener('keydown',e=>{
  if(e.target.matches('select,input,button,a')||e.ctrlKey||e.altKey||e.metaKey)return;
  if(e.code==='Space'){e.preventDefault();get('play').click()}
  if(e.code==='KeyA'||e.code==='KeyB')select(Number(e.code==='KeyB'),room);
});
meter(width,100);select(id,room);requestAnimationFrame(frame);
