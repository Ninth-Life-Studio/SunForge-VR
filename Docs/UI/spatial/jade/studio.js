'use strict';
const byId=id=>document.getElementById(id);
const hand=byId('hand'),angle=byId('angle'),pose=byId('pose'),play=byId('play');
function backdrop(){
 const g=byId('sky').getContext('2d');
 const wash=g.createRadialGradient(950,580,66,980,590,1130);
 wash.addColorStop(0,'#214545');wash.addColorStop(.58,'#10252d');wash.addColorStop(1,'#071218');
 g.fillStyle=wash;g.fillRect(0,0,2000,1142);
 g.save();g.translate(1000,571);
 let seed=25104;
 function next(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
 for(let i=0;i<180;i++){
   const x=next()*2220-1110,y=next()*1340-670,r=next()*250+60;
   const grad=g.createRadialGradient(x,y,0,x,y,r);
   grad.addColorStop(0,i%3===0?'#c5954420':'#49747717');grad.addColorStop(1,'#122d3300');
   g.fillStyle=grad;g.globalAlpha=.44;g.fillRect(x-r,y-r,2*r,2*r);
 }
 g.globalAlpha=1;
 // Delicate orbital engraving behind the model, outside the runtime UI.
 for(const [w,h,rot,alpha] of [[787,366,-.45,.20],[802,380,-.45,.095],[507,507,0,.11],[491,491,0,.085]]){
   g.strokeStyle='rgba(217,194,136,'+alpha+')';g.lineWidth=1;
   g.beginPath();g.ellipse(0,0,w,h,rot,0,2*Math.PI);g.stroke();
 }
 for(let i=0;i<180;i++){
   const a=i*Math.PI/90,r=i%15===0?478:i%5===0?487:493;
   g.strokeStyle='rgba(217,194,136,.26)';
   g.beginPath();g.moveTo(r*Math.cos(a),r*Math.sin(a));
   g.lineTo(498*Math.cos(a),498*Math.sin(a));g.stroke();
 }
 for(let i=0;i<630;i++){
   const x=next()*2000-1000,y=next()*1142-571,r=next()**4*1.6+.35;
   g.globalAlpha=next()*.55;
   g.fillStyle=i%7===1?'#ffdfa0':'#a1d7cd';g.beginPath();g.arc(x,y,r,0,7);g.fill();
 }
 g.restore();
}
async function init(){
 backdrop();
 const model=await makeJadeHands(hand);
 let raf=0,drag;
 const draw=()=>{
   const turn=Number(angle.value)*Math.PI/180;
   model.draw({time:1.62*pose.value/100,zoom:.91,x:1040,y:534,turn});
   byId('deg').value=Math.round(angle.value)+'°';byId('percent').value=Math.round(pose.value)+'%';
 };
 function stop(){cancelAnimationFrame(raf);raf=0;play.textContent='播放动作'}
 function scrub(){stop();draw()}
 play.disabled=false;
 play.onclick=()=>{
   if(raf){stop();return}
   if(Number(pose.value)>=99.99)pose.value=0;
   const start=performance.now()-Number(pose.value)*19;
   play.textContent='暂停';
   const frame=now=>{
     pose.value=Math.min(100,(now-start)/19);draw();
     if(Number(pose.value)<100)raf=requestAnimationFrame(frame);
     else stop();
   };
   raf=requestAnimationFrame(frame);
 };
 angle.oninput=draw;pose.oninput=scrub;
 hand.onpointerdown=e=>{drag=[e.clientX,Number(angle.value)];hand.setPointerCapture(e.pointerId)};
 hand.onpointermove=e=>{
   if(drag){angle.value=drag[1]+(e.clientX-drag[0])*180/hand.clientWidth;draw()}
 };
 hand.onlostpointercapture=()=>{drag=null};
 hand.onkeydown=e=>{
   if(e.key==='ArrowLeft'||e.key==='ArrowRight'){
     e.preventDefault();angle.value=Number(angle.value)+(e.key==='ArrowLeft'?-5:5);draw();
   }
 };
 byId('reset').onclick=()=>{pose.value=100;angle.value=0;scrub()};
 window.addEventListener('pagehide',e=>{stop();if(!e.persisted)model.dispose()});
 draw();byId('starting').remove();
}
init().catch(error=>{
 byId('starting').textContent='模型加载失败，请检查浏览器的 WebGL 支持。';
 console.error(error);
});
