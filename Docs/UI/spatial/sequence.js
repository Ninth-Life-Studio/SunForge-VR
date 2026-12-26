// The hand pose and the item choreography have independent clocks.
const story = {
  forge:{...itemWorlds.forge,...itemMotion.settings.forge,cue:'手心朝上，慢慢抬起来'},
  spring:{...itemWorlds.spring,...itemMotion.settings.spring,cue:'摊开手，接住火种'}
};
const duration=8.4;
function paintCue(g,scene,t) {
 const f=ramp(.12,.64,t)*(1-ramp(2.47,2.85,t));
 if(!f)return;
 const cold=scene==='spring';
 const y=cold?1018:998;
 g.save();g.translate(1000,y);g.globalAlpha=f;
 glow(g,0,0,490,92,'#06111e',.98);glow(g,0,0,392,74,'#061722',.89);
 g.font='600 48px "Source Han Sans CN","Microsoft YaHei",sans-serif';
 g.textAlign='center';g.textBaseline='middle';g.lineJoin='round';
 const text=story[scene].cue;
 g.lineWidth=7;g.strokeStyle='#10202a';g.strokeText(text,0,1);
 g.fillStyle='#fffdf1';g.fillText(text,0,1);
 const tone=cold?'#b8edff':'#ffe7a6';
 const w=g.measureText(text).width/2;
 for(const d of [-1,1]){
   g.save();g.scale(d,1);star(g,w+38,0,6,tone,1);
   const gr=g.createLinearGradient(w+49,0,w+126,0);gr.addColorStop(0,tone);gr.addColorStop(1,tone+'00');
   g.fillStyle=gr;g.fillRect(w+47,-1,79,2);g.restore();
 }
 const hold=clamp((t-1.66)/.8);
 if(t>1.54){
   g.globalAlpha=f*ramp(1.54,1.72,t);g.lineCap='round';
   g.beginPath();g.moveTo(-112,53);g.lineTo(112,53);
   g.strokeStyle=tone+'6b';g.lineWidth=3;g.stroke();
   if(hold>0){
    g.shadowBlur=10;g.shadowColor=tone;g.strokeStyle=tone;
    g.beginPath();g.moveTo(-112,53);g.lineTo(-112+224*hold,53);g.stroke();
    glow(g,-112+224*hold,53,14,11,'#fffde1',1);
   }
 }
 g.restore();
}
// The tutorial ends when a simulated matching hand arrives, at 1.66 s.
function showGesture(g,scene,t,handCanvas,hands,mode) {
 if(t>=2.9)return;
 const cold=scene==='spring',both=mode==='jade';
 const lifted=ramp(.13,1.58,t),appear=ramp(.07,.64,t),matched=ramp(1.66,2.16,t);
 const x=(both?(cold?1550:1725):(cold?1440:1545))+52*(1-lifted);
 const y=(cold?800:839)+(1-lifted)*203;
 const zoom=both ? .427 : .525;
 if(t<2.16&&appear>0){
   hands.draw({x,y,both,time:t,zoom,roll:(cold ? .78 : .69)+.11*(1-lifted),
              turn:.055+.41*(1-lifted),pitch:-.09-.27*(1-lifted)});
   g.save();g.globalAlpha=appear*(1-matched);
   for(const d of (both?[1,-1]:[1])){
     glow(g,1000+d*(x-1000),y,366,262,'#061b22',.68);
   }
   g.drawImage(handCanvas,0,0,2000,1142);
   g.restore();
 }
 paintCue(g,scene,t);
}
async function makeSequence(canvas){
 const [forge,spring,atlas]=await Promise.all(['../reference/forge.jpg','../reference/spring.jpg','../Approved/Items-v1/rewards.png'].map(getArt));
 await Promise.all(['700 71px "Noto Serif SC"','600 48px "Source Han Sans CN"'].map(f=>document.fonts.load(f,'获得悬炉器样九点火种').catch(()=>{})));
 const g=canvas.getContext('2d',{alpha:false});
 const paintItem=itemMotion.makePainter(atlas);
 const handCanvas=texture(2000,1142),hands=await window.makeJadeHands(handCanvas);
 const draw=(scene,t,mode='jade')=>{
   const cold=scene==='spring';
   g.save();g.scale(canvas.width/2000,canvas.height/1142);
   g.drawImage(cold?spring:forge,0,0,2000,1142);
   showGesture(g,scene,t,handCanvas,hands,mode);
   paintItem(g,scene,t-2.94);
   g.restore();
 };
 return {draw,hasHands:!!hands,dispose:()=>hands?.dispose()};
}
