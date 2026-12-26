/** Prepare typographic planes for the title compositor. Run from v01. */
'use strict';
const {createCanvas,loadImage}=require('@napi-rs/canvas');
const fs=require('node:fs'),path=require('node:path');
const work=process.env.SUNFORGE_WORK;
const W=1920,H=1080;
function lettering(c,text,x,y,size,track,font,col,weight=400){
  c.save(); c.fillStyle=col; c.font=weight+' '+size+'px "'+font+'"';
  c.textBaseline='alphabetic';
  let widths=Array.from(text,s=>c.measureText(s).width);
  x-= (widths.reduce((k,v)=>v+k,0)+track*(widths.length-1))*.5;
  for(let i=0;i<text.length;++i){ c.fillText(text[i],x,y);x+=track+widths[i]; }
  c.restore();
}
function facet(c,x,y,r,h,color){
  c.fillStyle=color; c.beginPath(); c.moveTo(x,y-h); c.lineTo(x+r,y); c.lineTo(x,y+h);c.lineTo(x-r,y);c.closePath();c.fill();
}
async function make(name,paint) {
  const s=2, board=createCanvas(W*s,H*s), c=board.getContext('2d');
  c.scale(s,s);c.imageSmoothingEnabled=true;c.imageSmoothingQuality='high';
  await paint(c);
  const out=createCanvas(W,H),ct=out.getContext('2d');ct.imageSmoothingEnabled=true;ct.imageSmoothingQuality='high';
  ct.drawImage(board,0,0,W,H);
  fs.writeFileSync(path.join(work,name+'.rgba'),ct.getImageData(0,0,W,H).data);
}
(async()=>{
  const cn='Noto Serif SC',latin='Palatino Linotype';
  const mark=await loadImage('Artwork/NinthLife.png'), brush=await loadImage('Artwork/SunForge-Gold.png');
  await make('studio',c=>{
    c.drawImage(mark,738,227,444,444);
    lettering(c,'九条命工作室',960,731,46,9,cn,'#f8f0e2',500);
    lettering(c,'NINTH LIFE STUDIO',960,790,19.2,6,latin,'#d9cbb9');
  });
  await make('title',c=>{
    // 2172 × 724. Sun glint anchored to the horizontal stroke of 日.
    c.drawImage(brush,358,289,1200,400);
  });
  await make('roman',c=>{
    lettering(c,'SUNFORGE',960,777,39,18,latin,'#efd49a');
    for(const s of [-1,1]){
      const x=960+s*216;
      facet(c,x,763.5,3,5,'#ffd892');
      const g=c.createLinearGradient(x,0,x+105*s,0);g.addColorStop(0,'#d9ad63');g.addColorStop(1,'rgba(178,119,40,0)');
      c.fillStyle=g;c.fillRect(x+11*s,763,98*s,1.25);
      c.fillStyle='#c3955b';c.fillRect(x-10*s,763,4*s,1);
    }
  });
  await make('credits',c=>{
    const names=[['程序开发','唐世一'],['美术设计','田原野']];
    // Add ['游戏策划','姓名'] only once confirmed.
    for(let i=0;i<names.length;i++){
      const x=960+(i-(names.length-1)*.5)*358;
      lettering(c,names[i][0],x,498,25,6,cn,'#dcb879',500);
      lettering(c,names[i][1],x,598,55,9,cn,'#fcf4e4',500);
      if(i>0){
        const d=x-179;
        for(const s of [-1,1]){
          const g=c.createLinearGradient(0,536,0,536+84*s);
          g.addColorStop(0,'#dfb367');g.addColorStop(1,'rgba(187,124,58,0)');
          c.fillStyle=g;c.fillRect(d-.5,536+11*s,1,82*s);
        }
        facet(c,d,536,3.5,8,'#efb564');
      }
    }
  });
})().catch(e=>{console.error(e);process.exit(1)});
