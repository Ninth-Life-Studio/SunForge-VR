// SunForge VR | Approved item notifications v1.0 | Canvas reference in 2000 × 1142 space.
// Pass elapsed time in seconds since receipt. No dependencies on the gesture tutorial.
const itemWorlds = {
 forge:{title:'悬炉器样',verb:'获得',intro:'流云汇拢',out:'随风散开',explain:'云从两侧飘来，在炉下汇拢。器样显现后，金线随云向上散去。'},
 spring:{title:'九点火种',verb:'获得',intro:'霜纹凝结',out:'碎冰消融',explain:'掌心接住火种，霜纹从中间蔓延成冰。名称隐去，冰晶碎成雪屑。'}
};
const clamp=x=>Math.max(0,Math.min(1,x));
const smooth=x=>(x=clamp(x),x*x*(3-2*x));
const ramp=(a,b,t)=>smooth((t-a)/(b-a));
const TAU=Math.PI*2, sin=Math.sin, cos=Math.cos;
function texture(w,h){
 const c=document.createElement('canvas'); c.width=w;c.height=h; return c;
}
function getArt(src) {
 const img=new Image();img.src=src;return img.decode().then(()=>img);
}
function rand(seed) {
 let n=seed|0;
 return ()=>((n=(Math.imul(1664525,n)+1013904223)|0)>>>0)/4294967296;
}
function glow(g,x,y,w,h,color,a) {
 if(a<=0||w<=0||h<=0)return;
 g.save();g.translate(x,y);g.scale(w,h);g.globalAlpha*=clamp(a);
 const grad=g.createRadialGradient(0,0,0,0,0,1);
 grad.addColorStop(0,color);grad.addColorStop(.44,color+'86');grad.addColorStop(1,color+'00');
 g.fillStyle=grad;g.fillRect(-1,-1,2,2);g.restore();
}
function star(g,x,y,r,c,a) {
 if(a<=0||r<=0)return;
 g.save();g.translate(x,y);g.globalAlpha*=clamp(a);
 g.beginPath();g.moveTo(-r,0);g.quadraticCurveTo(-r*.13,-r*.08,0,-r*1.38);
 g.quadraticCurveTo(r*.13,-r*.08,r,0);g.quadraticCurveTo(r*.13,r*.08,0,r*1.38);
 g.quadraticCurveTo(-r*.13,r*.08,-r,0);g.fillStyle=c;g.fill();g.restore();
}
// A soft bank of mist has independently placed lobes, illuminated rims, and a shadow side.
function puff(seed) {
 const canvas=texture(380,200),g=canvas.getContext('2d'),r=rand(seed);
 for(let j=0;j<42;j++){
   const x=r()*2-1, w=(.35+r()*.65)*(1-.49*Math.abs(x));
   const px=190+x*127, py=115+(r()-.5)*56-25*w;
   glow(g,px,py+13,74*w,49*w,'#e9aa68',.16);
   glow(g,px,py,80*w,48*w,'#fff4dd',.62);
   glow(g,px,py-12*w,56*w,34*w,'#fffdf0',.64);
 }
 return canvas;
}
// Two independent streams of cloudlets. The larger shapes drift slowly, the edges roll faster.
function clouds(g,puffs,t,front){
 const arrival=ramp(3.02,4.58,t), away=ramp(6.72,8.31,t);
 const live=ramp(2.96,3.46,t)*(1-ramp(7.64,8.32,t));
 if(!live)return;
 const rng=rand(front?4736:923);
 g.save();g.globalAlpha*=live;
 for(let j=0;j<(front?18:30);j++){
   const d=j%2?1:-1, i=rng();
   const q=ramp(2.92+i*.45,4.26+i*.52,t),z=ramp(6.65+i*.38,8.31,t);
   const center=front?278+rng()*165:50+rng()*393, drift=40*sin(3.5*i+t);
   const x=d*(center+(1-q)*(435+385*rng())+z*(230+405*rng())+drift);
   const y=(rng()-.5)*115+(1-q)*(-135+rng()*226)-z*(60+170*rng())+15*sin(t*1.8+i*18);
   let w=146+rng()*263, h=w*(.29+rng()*.23);
   g.save();g.translate(x,y);g.rotate(.2*sin(i*36+q*3));
   g.globalAlpha*=front?.12+.55*(1-q+z):.39+.29*(1-q+z);
   g.drawImage(puffs[j%puffs.length],-w/2,-h/2,w,h);g.restore();
 }
 for(const d of [-1,1]){
   for(let k=0;k<4;k++){
     const x0=260+320*(1-arrival)+away*234, x1=x0+300+k*71;
     g.save();g.scale(d,1);g.translate(0,-away*130);
     const gr=g.createLinearGradient(x0,0,x1,0);
     gr.addColorStop(0,'#fff5ce00');gr.addColorStop(.45,'#fff6c7');gr.addColorStop(1,'#ffcc6900');
     g.strokeStyle=gr;g.globalAlpha*=.4+.21*sin(t*4+k);g.lineWidth=k?1.7:3;
     const yy=(k%2?-1:1)*(42+k*7)+13*sin(t*1.5+k);
     g.beginPath();g.moveTo(x0,yy);
     g.bezierCurveTo(x0+140,yy+70*sin(k+t),x1-140,yy-126*cos(t+k),x1,yy-16-k*11);g.stroke();g.restore();
   }
 }
 g.restore();
}

function freeze(g,t){
 const r=rand(367);
 g.save();
 for(let i=0;i<80;i++){
   const side=i%2?1:-1, n=r(),x=(30+429*n)*side;
   const y=(i%4<2?1:-1)*(52+17*r());
   const theta=(y>0?1:-1)*(.39+r()*1.1)+(side<0?Math.PI:0);
   const h=17+66*r(), w=5+r()*11;
   const q=ramp(3.16+.87*n,3.92+.92*n,t);
   const out=ramp(6.75+r()*.4,7.85+r()*.52,t);
   if(!q||out>=1)continue;
   const f=q*(1-out);
   g.save();g.translate(x+side*out*67,y+168*out*out);
   g.rotate(theta+out*2);g.globalAlpha*=f*(.42-.28*ramp(4.3,4.9,t)+.5*out);
   const vertices=[[0,-w],[h*q,0],[h*q*.36,w*.63],[0,w]];
   for(const [points,c] of [[[0,1,2],'#dafaff'],[[0,2,3],'#76ccf8'],[[3,1,2],'#b0e1ff']]){
     g.fillStyle=c;g.beginPath();for(const k of points)g.lineTo(...vertices[k]);g.closePath();g.fill();
   }
   g.restore();
 }
 g.restore();
}
function motes(g,cold,t){
 const r=rand(811),a=ramp(2.93,3.8,t)*(1-ramp(7.67,8.37,t));
 if(!a)return;
 g.save();g.globalAlpha=a;
 for(let j=0;j<(cold?138:88);j++){
   const side=j%2?1:-1,x0=r(),drift=r(),spin=r()*TAU;
   const arrival=ramp(2.95+r()*.6,4.49+r()*.45,t),exit=ramp(6.55+.59*r(),8.33,t);
   const speed=r(),size=r();
   const x=side*((185+375*x0)+(cold?-170:460)*(1-arrival)+exit*(100+260*drift))+sin(t*2+spin)*19;
   const y=(drift-.5)*238+(1-arrival)*(speed-.54)*286+exit*(cold?1:-1)*(86+258*speed)+sin(t*1.4+spin)*32;
   const alpha=clamp(.57+.43*cos(t*3+spin))*(1-.39*arrival+.45*exit);
   const c=cold?'#e0faff':'#fff7b1';
   const w=size**3*7+1;
   if(j%4===1)glow(g,x,y,2*w,2*w,c,.35*alpha);
   if(cold&&j%3===0){
    g.save();g.translate(x,y);g.rotate(t*speed+spin);g.globalAlpha*=alpha;g.fillStyle=c;
    g.beginPath();g.moveTo(w*1.5,0);g.lineTo(-w*.8,w*.65);g.lineTo(-w*.7,-w*.56);g.fill();g.restore();
   }else star(g,x,y,w,c,alpha);
 }
 g.restore();
}
// Precompute a continuous 2D arrival field for each world, once per preview.
// Cloud fronts curl in from the sides. Fractures in the ice follow a jagged radial front.
function materialReveal() {
 const w=552,h=184,mask=texture(w,h),q=mask.getContext('2d');
 const pixels=q.createImageData(w,h);
 const field=[new Float32Array(w*h),new Float32Array(w*h)];
 for(let j=0;j<h;j++)for(let i=0;i<w;i++){
   const x=i/w*2-1,y=j/h*2-1,u=Math.abs(x),idx=j*w+i;
   const wisp=sin(y*10+sin(x*13))*cos(9*x+y*8)+.45*sin(x*27+sin(y*31))+.17*cos(77*x+sin(59*y));
   const crystal=Math.abs(sin(x*19+y*5.8))*.11+Math.abs(sin(x*39-y*8.4))*.061+Math.abs(cos(y*31+x*65))*.036;
   field[0][idx]=1-u+.075*wisp+.10*y*y;
   field[1][idx]=u+.18*y*y+crystal-.084;
 }
 return (ctx,ice,p)=>{
   const data=pixels.data,values=field[ice?1:0],width=ice?.132:.28;
   for(let i=0;i<values.length;i++){
     data[i*4+3]=255*smooth((p*(1.29+width)-.105-values[i])/width);
   }
   q.putImageData(pixels,0,0);
   ctx.globalCompositeOperation='destination-in';
   ctx.drawImage(mask,0,0,w*2,h*2);
   ctx.globalCompositeOperation='source-over';
 };
}
function copyCard(g,atlas,cold,t,cut,reveal) {
 if(t<=3.34||t>=7.93)return;
 const a=ramp(3.34,4.42,t), b=ramp(6.85,7.93,t);
 const w=1104,h=368;
 const q=cut.getContext('2d');
 q.clearRect(0,0,w,h);
 // Sample a single cell, feather the top and bottom gutters, keep both central fields crisp.
 q.drawImage(atlas,0,cold?512:0,1536,512,0,0,w,h);
 q.globalCompositeOperation='destination-in';
 const fade=q.createLinearGradient(0,0,0,h);
 fade.addColorStop(0,'#0000');fade.addColorStop(.21,'#000');fade.addColorStop(.78,'#000');fade.addColorStop(1,'#0000');
 q.fillStyle=fade;q.fillRect(0,0,w,h);
 const axis=q.createLinearGradient(0,0,w,0);
 axis.addColorStop(0,'#0000');axis.addColorStop(.037,'#000');axis.addColorStop(.968,'#000');axis.addColorStop(1,'#0000');
 q.fillStyle=axis;q.fillRect(0,0,w,h);
 q.globalCompositeOperation='source-over';
 if(a<1||b>0){
   // Ice radiates outward and breaks away from the ends. Cloud banks join at the center.
   reveal(q,cold,a*(1-b));
 }
 g.save();g.globalAlpha=ramp(3.32,3.83,t)*(1-ramp(7.48,7.93,t));
 g.drawImage(cut,-w*.5,-h*.5+(cold?10:-13));g.restore();
}
function typeset(g,cold,t){
 const f=ramp(4.12,4.64,t)*(1-ramp(6.56,7.02,t));
 if(!f)return;
 const info=itemWorlds[cold?'spring':'forge'],c=cold?'#c2f1ff':'#805223';
 g.save();g.globalAlpha=f;g.textAlign='center';g.textBaseline='middle';g.translate(0,(1-f)*8);
 g.fillStyle=c;g.font='600 30px "Noto Serif SC",SimSun,serif';
 g.fillText(info.verb[0],-23,-41);g.fillText(info.verb[1],23,-41);
 for(const d of [-1,1]){
   g.save();g.scale(d,1);
   const grad=g.createLinearGradient(63,0,175,0);grad.addColorStop(0,c);grad.addColorStop(.9,c+'00');
   g.fillStyle=grad;g.fillRect(68,-42,111,2);star(g,60,-41,5,c,1);g.restore();
 }
 g.font='700 71px "Noto Serif SC",SimSun,serif';g.fillStyle=cold?'#f1fbff':'#3a2c21';
 g.shadowBlur=cold?12:7;g.shadowColor=cold?'#468beb':'#fffde2';
 [...info.title].forEach((ch,i)=>g.fillText(ch,(i-1.5)*88,23));
 g.restore();
}

function makeItemPainter(atlas){
 const puffs=[0,1,2,3,4].map(n=>puff(350+n*752)),cut=texture(1104,368),reveal=materialReveal();
 return function paintItem(g,scene,elapsed) {
   if(elapsed<0 || elapsed>5.46)return;
   const t=elapsed+2.94, cold=scene==='spring';
   g.save();
   if(t>2.94){
     g.translate(1000,cold?718:956);
     const pulse=ramp(2.95,3.89,t)*(1-ramp(4.12,4.88,t));
     glow(g,0,0,490,128,cold?'#6bcafd':'#fff1b8',pulse*.7);
     if(!cold)clouds(g,puffs,t,false);
     if(cold)freeze(g,t);
     copyCard(g,atlas,cold,t,cut,reveal);
     if(!cold)clouds(g,puffs,t,true);
     motes(g,cold,t);
     typeset(g,cold,t);
   }
   g.restore();
 };
}
