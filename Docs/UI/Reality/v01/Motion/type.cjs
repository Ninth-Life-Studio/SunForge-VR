// Rebuild the antialiased title mask with Node and @napi-rs/canvas on Windows.
const {createCanvas,GlobalFonts}=require('@napi-rs/canvas');
const fs=require('node:fs'),path=require('node:path');
if(!GlobalFonts.has("Noto Serif SC"))throw Error("Install Noto Serif SC before regenerating the title.");
const W=510,H=204, k=4;
const large=createCanvas(W*k,H*k), g=large.getContext('2d');
g.scale(k,k);g.translate(W/2,0);
g.fillStyle='white'; g.textBaseline='alphabetic';g.textAlign='center';
g.font='500 76px "Noto Serif SC"';
Array.from("现实世界").forEach((letter,i)=>g.fillText(letter,(i-1.5)*100,175));
function diamond(x,y,a,b){
  g.beginPath();g.moveTo(x-a,y);g.lineTo(x,y-b);g.lineTo(x+a,y);g.lineTo(x,y+b);g.closePath();g.fill();
}
function stroke(x,y,x2,y2,w){g.lineWidth=w;g.beginPath();g.moveTo(x,y);g.lineTo(x2,y2);g.stroke();}
g.strokeStyle='white'; g.lineCap='round';
// Solar mark. Nine interrupted radial ticks recall the nine pillars on the title card.
g.save(); g.translate(0,65);
g.lineWidth=1.9;g.beginPath();g.arc(0,0,22,Math.PI+.14,2*Math.PI-.14);g.stroke();
g.lineWidth=1.15;g.beginPath();g.arc(0,0,27,Math.PI+.28,Math.PI*1.34);g.stroke();
g.beginPath();g.arc(0,0,27,Math.PI*1.66,Math.PI*2-.28);g.stroke();
for(let i=-4;i<=4;i++){
  g.save();g.rotate(i*.294);
  if(i===0)diamond(0,-36,2.3,8.4);
  else stroke(0,-31,0,i%2===0?-36.6:-33.6,1.6);
  g.restore();
}
diamond(0,-6.5,4.6,6.8);
diamond(0,1,52,1.25);
diamond(0,7,16,.93);diamond(0,12,7,.87);
for(let s of [-1,1]){
  diamond(64*s,1,3,3.1);
  const f=g.createLinearGradient(74*s,0,183*s,0);
  f.addColorStop(0,'#fff');f.addColorStop(1,'rgba(255,255,255,0)');
  g.strokeStyle=f; stroke(74*s,1,184*s,1,1.28);
}
g.restore();
const plate=createCanvas(W,H),ctx=plate.getContext('2d');
ctx.imageSmoothingQuality='high';ctx.drawImage(large,0,0,W,H);
// The data URL also works offline through file:// without tainting the mask canvas.
fs.writeFileSync(path.join(__dirname,'type.js'),"globalThis.sunForgeLocation = '"+plate.toDataURL()+"';\n");

