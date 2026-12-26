'use strict';
// Two independent credit insignia. Coordinates are measured on the 1080p master.
const {createCanvas, loadImage, GlobalFonts}=require('@napi-rs/canvas');
const {join}=require('node:path');
const {sin,cos,PI,pow,exp,sqrt,abs,floor,max,min}=Math;
const tau=2*PI;
const clamp=x=>max(0,min(1,x));
const smooth=(a,b,t)=>{const u=clamp((t-a)/(b-a));return u*u*(3-2*u)};
function rng(seed){return ()=>((seed=(Math.imul(seed,1664525)+1013904223)>>>0)/4294967296)}
function board(w,h,scale=1) {
  const canvas=createCanvas(w*scale,h*scale), g=canvas.getContext('2d');
  g.scale(scale,scale);g.imageSmoothingEnabled=true;g.imageSmoothingQuality='high';
  g.lineCap='round';g.lineJoin='round';
  return {canvas,g};
}
function stroke(c,col,width,p,close=false){
  c.beginPath();c.moveTo(p[0],p[1]);for(let i=2;i<p.length;i+=2)c.lineTo(p[i],p[i+1]);
  if(close)c.closePath();c.strokeStyle=col;c.lineWidth=width;c.stroke();
}
function circle(c,x,y,r,col,weight=0,start=0,end=tau) {
  c.beginPath();c.arc(x,y,r,start,end);
  if(weight){c.lineWidth=weight;c.strokeStyle=col;c.stroke()}else{c.fillStyle=col;c.fill()}
}
function wash(c,x,y,w,h,col,alpha) {
  c.save();c.translate(x,y);c.scale(w,h);
  const g=c.createRadialGradient(0,0,0,0,0,1);
  for(const [v,k] of [[0,1],[.2,.63],[.5,.23],[.8,.045],[1,0]])
    g.addColorStop(v,'rgba('+col+','+(k*alpha)+')');
  c.fillStyle=g;c.fillRect(-1,-1,2,2);c.restore();
}
function star(c,x,y,r,k,col){
  c.fillStyle=col;c.beginPath();
  for(let j=0;j<8;j++){
    let a=j*PI/4, p=j%2?.21:1;
    c.lineTo(x+r*p*cos(a),y+k*p*sin(a))
  }
  c.closePath();c.fill();
}
function linear(c,x1,y1,x2,y2,stops) {
  const g=c.createLinearGradient(x1,y1,x2,y2);stops.forEach(([v,col])=>g.addColorStop(v,col));return g;
}
const paper='#f6dca6', bronze='#b97938',bright='#ffe8ac';
function emblem(c,art) {
  const rand=rng(7077);
  const leaf=linear(c,-53,-27,58,31,[[0,'#ab632c'],[.24,'#ffe19b'],[.5,'#d8934a'],[.8,'#ffeba8'],[1,'#bb6927']]);
  function disk(x,y,r){
    wash(c,x,y,r*3,r*3,'242,114,18',.45);
    circle(c,x,y,r,linear(c,x,y-r,x,y+r,[[0,'#fff2bf'],[.55,'#ffcf6d'],[1,'#e67a29']]));
    for(let j=0;j<180;j++){
      const a=rand()*tau,d=rand()**.5*r;
      circle(c,x+cos(a)*d,y+sin(a)*d,rand()*.88,rand()<.65?'#af421d42':'#fffcbe80');
    }
  }
  if(!art) {
    // A small armillary sphere with an inclined meridian and an equatorial ring.
    circle(c,0,0,44,leaf,1.9);circle(c,0,0,40,'#d49851aa',.9,-1.53,2.55);
    circle(c,0,0,51,'#c88c4788',.8,3.52,5.86);
    circle(c,0,0,51,'#c88c47a8',.8,.55,2.61);
    for(let j=0;j<72;++j){
      const a=j/72*tau,r=j%9===0?54:j%3===0?50:48.7;
      stroke(c,leaf,j%9===0?1.55:.85,[46.2*cos(a),46.2*sin(a),r*cos(a),r*sin(a)]);
    }
    c.save(); c.rotate(-.43);
    c.strokeStyle=leaf;c.lineWidth=1.45;
    for (const [a,b] of [[69,15],[16,44]]){
      c.beginPath();c.ellipse(0,0,a,b,0,0,tau);c.stroke();
    }
    stroke(c,'#d69b5280',1,[-74,0,74,0]);
    stroke(c,leaf,1.45,[0,-54,0,-14]);stroke(c,leaf,1.45,[0,14,0,54]);
    for(const j of [-1,1])circle(c,0,54*j,2.7,leaf);
    circle(c,52,-9.9,3.25,paper);circle(c,-38,12.6,2.55,bright);
    c.restore();
    disk(0,0,8.25);
    circle(c,0,0,12.5,'#f3a343aa',1.25);
    star(c,0,-57,3.7,7.6,bright);
  } else {
    // The same horizon encloses a cut-paper mountain seal.
    circle(c,0,0,45,leaf,1.85,2.98,6.56);
    circle(c,0,0,50,'#d5954cbb',.9,3.74,5.55);
    circle(c,0,0,45,leaf,1.5,.52,1.46);
    circle(c,0,0,45,leaf,1.5,1.72,2.66);
    star(c,0,-50,3.5,7,bright);star(c,0,45,2.75,5.5,bright);
    disk(12,-16,12);
    const edge=[-62,14,-43,10,-33,4,-28,6,-12,-20,-7,-10,-4,-11,9,8,18,0,22,4,31,-4,43,9,62,12];
    stroke(c,leaf,2.25,edge);
    stroke(c,leaf,1.3,[-34,10,-23,2,-13,-14,-17,-4,-11,-7,-3,2,-8,1,1,10]);
    stroke(c,leaf,1.45,[-51,17,-38,15,-24,17,-11,13,0,15,12,12,32,14,47,12]);
    stroke(c,leaf,1.4,[17,8,30,1,37,9]);
    for(const p of [[-69,12,-54,12],[-34,22,4,22],[-15,27,19,27],[-2,33,7,33],[10,19,56,19],[38,15,70,15],[-38,-16,-22,-16],[-42,-12,-28,-12]])
      stroke(c,leaf,1.5,p);
    for(let j=0;j<82;j++){
      const x=rand()*48-24,y=rand()*14+18;
      if(abs(x)+y<47)circle(c,x,y,.46,'#fcce7d9e');
    }
  }
}
function role(c,label) {
  c.font='500 32px "Noto Serif SC"'; c.textBaseline='alphabetic';
  c.textAlign='center';c.fillStyle='#ebc995';c.strokeStyle='#ebc995';c.lineWidth=.5;
  [...label].forEach((letter,j)=>{
    c.strokeText(letter,(j-1.5)*46,11); c.fillText(letter,(j-1.5)*46,11);
  });
  for(const d of [-1,1]){
    c.save(); c.scale(d,1);
    const hair=linear(c,111,0,226,0,[[0,'#c68741'],[.48,'#ab6e32b5'],[1,'#dfa75600']]);
    stroke(c,hair,1.15,[117,.5,226,.5]);
    circle(c,99,.5,1.4,'#da9953');
    star(c,109,.5,4.8,3.3,'#ffd791');
    c.restore()
  }
}
// A personalized vermilion intaglio chop. All surnames use the same carved frame.
function chop(c,surname){
  const rand=rng(47);
  c.save(); c.rotate(-.043);c.translate(-17,-17);
  c.beginPath();c.roundRect(-1,-1,36,36,3.3);
  c.fillStyle='#bd3c21';c.fill();
  c.globalCompositeOperation='destination-out';
  c.beginPath();c.roundRect(1.25,1.25,31.5,31.5,2);c.lineWidth=1.25;c.stroke();
  if(surname==='田'){
    stroke(c,'#000',2.7,[6,6,28,6,28,28,6,28],true);
    stroke(c,'#000',2.7,[16.8,6,16.8,28]);
    stroke(c,'#000',2.7,[6,16.7,28,16.7]);
  }else if(surname==='孔'){
    for(const v of [[5.5,6.5,17.5,6.5,12,13,12,27,7.5,27],[5.2,17.5,18,15],[21,6,21,27,28.5,27,28.5,21.5]])
      stroke(c,'#000',2.4,v);
  }else{
    for(const v of [[16,4,17,6],[29,7,7,7,7,21,5.7,28],[11,11,26.5,11,26.5,18,11,18],[9,14.5,29,14.5],[18.8,9,18.8,20],[11,22,27,22,27,28.2,11,28.2,11,22]])
      stroke(c,'#000',1.95,v);
  }
  for(let i=0;i<280;i++)circle(c,rand()*36-1,rand()*36-1,rand()**3*.84,'#000');
  c.restore();
}
async function marks(){
  if(!GlobalFonts.has('Noto Serif SC'))throw new Error('Noto Serif SC required');
  const names=await loadImage(join(__dirname,'../Artwork/Credits.png'));
  return [0,1].map(art=>{
    const {canvas,g}=board(720,480,2);
    const sig=art?[-256,-90,493]:[-250,-73,505];
    g.save();g.translate(360,244);
    g.drawImage(names,0,art*512,1536,512,sig[0],sig[1],sig[2],sig[2]/3);
    g.restore();
    g.save();g.translate(360,95);emblem(g,art);g.restore();
    g.save();g.translate(360,384);role(g,art?'美术设计':'程序开发');g.restore();
    g.save();g.translate(360+(art?218:224),244+(art?43:42));chop(g,art?'田':'唐');g.restore();
    return canvas;
  });
}
module.exports={board,marks,rng,smooth,clamp,linear,stroke,star,circle,wash,role,chop};
