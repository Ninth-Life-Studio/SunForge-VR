// 《悬炉铸日》引路人 · 剪映白话配音，24 fps。时间相对同号 SW_Guide 音频。
// 每行依次为字句、起沙、散开、样式、句内跟读入点、粒子种子、可选竖排坐标。
// 0 普通，2 暮色竖排，3、4 居中邀请的上、下两行。竖排先右后左。
const clips = [
 {duration:12.68, rows:[
  ["你好啊，地球人！", .04, 1.78, 0, [[4,.97]], 0],
  ["我是你的引路人", 2.08, 3.37, 0, [], 1],
  ["今天来，是想请你帮个忙", 3.68, 5.92, 0, [[4,4.63]], 2],
  ["不过嘛……你见过天宫的日出吗？", 6.33, 9.57, 0, [[5,7.30]], 3],
  ["来，换你敲门啦！", 9.98, 11.76, 0, [[2,10.47]], 4]
 ]},
 {duration:2.40, bright:true, rows:[
  ["好看吧？", .06, 1.48, 0, [], 5]
 ]},
 {duration:4.41, bright:true, rows:[
  ["要是人间也能看见", .02, 3.53, 0, [[4,.82]], 6, [713,56]],
  ["就好了", 2.61, 3.76, 0, [], 7, [662,96]]
 ]},
 {duration:9.24, bright:true, rows:[
  ["人间的太阳，早就熄了", .06, 2.56, 0, [[6,1.39]], 8],
  ["我们在天宫开炉，想给他们铸一轮新的", 2.87, 5.98, 0, [[8,4.27]], 9],
  ["你眼前的，就是头一炉", 6.31, 8.44, 0, [[5,7.35]], 10]
 ]},
 {duration:4, bright:true, rows:[
  ["可惜，光还没照到人间，它就烧尽了", .06, 3.48, 0, [[3,1.06],[11,2.49]], 11]
 ]},
 {duration:8.64, rows:[
  ["他们那儿的灯，已经好久没熄过了", .20, 3.24, 0, [[7,1.36]], 12],
  ["可现在，连灯油都快用完了", 3.62, 6.38, 0, [[4,4.56]], 13],
  ["我想再试一次", 6.65, 7.97, 0, [], 14]
 ]},
 {duration:5.30, rows:[
  ["你愿意和我一起", .12, 3.48, 3, [], 15],
  ["再铸一轮太阳吗？", 1.38, 3.83, 4, [], 16]
 ]}
];
const clamp=x=>Math.min(1,Math.max(0,x)), smooth=x=>(x=clamp(x),x*x*(3-2*x));
const ease=(a,b,t)=>smooth((t-a)/(b-a));
const {sin, cos, PI}=Math;
function rng(s){return ()=>((s=(Math.imul(s,1664525)+1013904223)>>>0)/4294967296)}
function board(w,h){let c=document.createElement("canvas");c.width=w;c.height=h;return c}
function pen(c){return c.getContext('2d',{willReadFrequently:true})}
const cv=document.getElementById("sand"),ctx=pen(cv);
function fog(w,h,stops){
 const c=board(w,h),k=pen(c); k.translate(w/2,h/2); k.scale(w*.5,h*.5);
 const g=k.createRadialGradient(0,0,0,0,0,1);
 for(let [t,col] of stops) g.addColorStop(t,col);
 k.fillStyle=g;k.fillRect(-1,-1,2,2);return c;
}
const halo=fog(88,88,[[0,'#fffade'],[.055,'#ffdf8def'],[.19,'#ffaf4881'],[.45,'#ff8d272d'],[1,'#ff7a1000']]);
const veil=fog(700,180,[[0,'#0a0a11eb'],[.43,'#0f090cbe'],[.76,'#0b090c4c'],[1,'#08081100']]);
const ember=fog(500,240,[[0,'#ffcb724a'],[.36,'#ff993c1f'],[1,'#dc6c0900']]);
const dots=['#ffc05c','#ffdfa1','#fff0bc','#fff6da','#ffe39b','#ffe7a9','#f8c582','#e8dfcd'];
function blit(pic,x,y,w,h,a){if(a>.004){ctx.globalAlpha=clamp(a);ctx.drawImage(pic,x-w/2,y-h/2,w,h)}}
function grain(x,y,r,a,p,star){
 if(a<.028||x<0||x>1080)return;
 if(star)blit(halo,x,y,r*13,r*12,a*.69);
 ctx.globalAlpha=clamp(a);ctx.fillStyle=dots[p];ctx.fillRect(x-r*.56,y-r*.45,r*1.12,r*.9)
}
function phrase([text,start,out,mode,cuts,seed,etch]){
 const unique=mode===4, ask=mode===3, solemn=unique||ask, pale=mode===2;
 const fresh=!solemn, upright=!!etch;
 const rand=rng(21610+seed*1307), n=text.length;
 const sky=!!etch&&!pale;
 const size=unique?46:ask?34:sky?28:30;
 const spacing=sky?2.2:upright?5.75:unique?7:ask?5:2;
 const xs=[],atoms=[];let advance=0;
 for(let [i,ch] of [...text].entries()){
  const wid=ch==='，'?(upright?.31:.51):ch==='…'?(upright?.56:.74):1;
  xs.push(advance+wid*size/2);advance+=size*wid+spacing;
 }
 const width=Math.ceil(advance-spacing),pad=6,w=upright?size+16:width+pad*2,h=upright?width+pad*2:size+16;
 const x=upright?etch[0]:540;
 const y=upright?etch[1]+h*.5:unique?479:ask?392:676;
 const bx=Math.round(x-w*.5),by=Math.round(y-h*.5);
 const src=board(w*3,h*3);const p=pen(src);p.scale(3,3);
 p.font=(sky?'630':fresh?(upright?'540':'500'):unique?'680':ask?'530':'610')+' '+size+'px "Noto Serif SC","SimSun","Songti SC",serif';
 if(etch){p.font='normal '+(size+2)+'px "KaiTi","STKaiti","Noto Serif SC","SimSun",serif';p.lineWidth=.36;p.strokeStyle='#fff'}
 p.textAlign='center';p.textBaseline='middle';p.fillStyle='#fff';
 const chunks=[[0,start],...cuts,[n,out]];
 for(let j=0;j<chunks.length-1;j++){
   const [first,t]=chunks[j],end=chunks[j+1][0];
   let span=fresh?(upright?.16+.048*(end-first):.12+.025*(end-first)):(unique?.81:ask?.48:.225+.046*(end-first));
   for(let i=first;i<end;i++){
    const ch=text[i];if(upright){
       if(ch==='…'){
        for(let a=-1;a<=1;a++){p.beginPath();p.arc(w/2,pad+xs[i]+a*size*.205,size*.042,0,2*PI);p.fill()}
       }else if(ch!=='，'){p.fillText(ch,w/2,pad+xs[i]-size*.028);if(etch)p.strokeText(ch,w/2,pad+xs[i]-size*.028)}
     }else if(ch==='…'){
      for(let a=-1;a<2;a++){p.beginPath();p.arc(pad+xs[i]+a*size*.235,h/2,size*.046,0,2*PI);p.fill()}
    }else p.fillText(ch,pad+xs[i]+(ch==='，'?size*.225:0),h/2-size*.028);
    atoms.push({a:pad+xs[i]-size*.5,b:pad+xs[i]+(ch==='，'?(upright?.155:.255):ch==='…'?(upright?.28:.37):.5)*size+.5*spacing,t,span,L:pad+xs[first]-size*.5,R:pad+xs[end-1]+size*.5})
   }
 }
 const glyph=board(w,h), ink=pen(glyph);
 ink.imageSmoothingQuality='high';ink.drawImage(src,0,0,w,h);
 const pixels=ink.getImageData(0,0,w,h),buf=pixels.data,points=[],cloud=[];
 const tw=fresh?(upright?.23+.014*n:.18+.009*n):upright?(.39+.025*n):unique?.72:pale?.40:.36+.017*n;
 for(let i=0;i<w;i++){

   for(let j=0;j<h;j++){
    const k=4*(j*w+i),a=buf[k+3];if(!a)continue;
    const along=upright?j:i,across=upright?i:j;
    const atom=atoms.find(a=>a.b>=along+.5)||atoms[n-1];
    const u=(along-pad)/width,v=(across-size*.5-8)/size;
    const filigree=.55*sin(.073*along+2.7*v)+.27*cos(.20*along-5.2*v)+.18*sin(.44*i+1.03*j);
    const r=rand(),zz=rand();const sweep=(along-atom.L)/(atom.R-atom.L);
    const t0=atom.t+(fresh?.077:.132)+sweep*atom.span+filigree*.071+(r-.5)*.16-v*.052;
    const t1=out+.052+tw*u+filigree*.081+(zz-.5)*.22-v*.1;
    const tint=clamp(.38+(upright?u*.25-.12:v*.78)+.13*sin(along*.056-3*v)+.15*(zz-.5));
    const color=sky?[51+26*tint,33+14*tint,23+11*tint]:fresh&&!pale?[255,249-17*tint,226-46*tint]:pale?[247,238-27*tint,228-35*tint]:unique?[255,248-40*tint,215-109*tint]:[255,253-33*tint,231-74*tint];
    buf[k]=color[0];buf[k+1]=color[1];buf[k+2]=color[2];
    points.push({k:k+3,t0,t1,a});
    if(rand()>(fresh?(upright?.43:.29):.57)*a/255)continue;
    cloud.push({x:bx+i+rand(),y:by+j+rand(),z:v,at:t0+(rand()-.5)*.19,dt:t1+(rand()-.5)*.15,r:.63+rand()**2*1.26,life:.34+rand()*.57,len:39+rand()**1.21*180,phi:rand()*PI*2,layer:rand(),b:rand(),col:pale?(rand()<.67?7:6):Math.floor(rand()*6)});
   }
 }
 const wash=board(w+84,h+84),sh=pen(wash);
 return {sky,fresh,upright,text,start,out,x,y,w,width,bx,by,h,points,cloud,pixels,glyph,ink,wash,sh,solemn,unique,ask,pale,tw,finish:out+tw+1.15};
}

// 金屑聚散对应同一份字形采样。入场和退场的风始终往右走。
function fly(f,t){
 const {cloud,start,out,unique,solemn,pale}=f;
 const time=t-start,drift=solemn?1.17:1;
 for(let p of cloud){
  const now=t<p.at+.12?p.at-t:t>=p.dt-.05?t-p.dt:99;
  if(now===99)continue;
  let incoming=t<p.at+.12;
  const dur=incoming?p.life*(f.fresh?.60:.84)*drift:p.life*(f.fresh?.70:1.05)*drift;
  let q=now/dur;if(q>1||q<-.22) continue;
  const u=clamp(q);
  let a=(incoming?smooth((q+.19)*5.4):smooth((q+.13)*5))*(1-smooth((q-.19)/.81));
  const dx=(incoming?-1:1)*(incoming?.78:1.13)*p.len*u**1.27*(f.fresh?.66:f.upright?.83:1);
  const x=p.x+dx;
  const roll=(sin((x+(f.upright?p.y*.82:0))*.025+p.layer*2.6-t*3.4)*15+cos(x*.013+t*4.1)*9+p.z*11);
  const y=p.y+(f.upright&&incoming?-u*(f.fresh?66:94):0)+(roll+sin(p.phi+u*4)*p.layer*24)*sin(u*2.37)+(incoming?1:-1)*u*(u*43*p.b+11);
  a*=.61+.38*sin(7*u+p.phi+t*4)**2;
  if(f.sky&&p.b<.64){
     ctx.globalCompositeOperation='source-over';ctx.globalAlpha=clamp(a*(1-u*.5)*.84);ctx.fillStyle=p.b<.35?'#543421':'#975c22';ctx.fillRect(x-.5*p.r,y-.4*p.r,1.13*p.r,.95*p.r);ctx.globalCompositeOperation='lighter';
   }else grain(x,y,p.r*(.8+.45*u)*(unique?1.14:1),a*(f.fresh?.82:1),p.col,p.b>(f.fresh?.981:.957));
 }
}
// 低密度的沙线，分三股涡流卷起，细沙沿同一个方向接力。
const streams=[];
function stream(from,to,t,d,k=1,lift=0){
 const rand=rng(6193+Math.floor(t*193)),a=[];
 for(let j=0;j<Math.floor(670*k);j++){
  const ribbon=j%3, intensity=rand(),r=rand();
  a.push({ribbon,dx:rand()*.5-.25,spread:(rand()-.5)*(.08+r**4)*57,grad:rand()*.12-.06,
    phase:rand()*6.28,size:.68+1.3*rand()**2,hot:intensity>.951,shade:Math.floor(rand()*6),intensity});
 }
 streams.push({from,to,t,d,k,a,lift});
}
// Each sound and its particles share a local clock. Waiting at the ring
// can't leak particles from the start of the next clip.
const letters = clips.map(clip => clip.rows.map(phrase));
const streamsByClip = letters.map(group => {
 streams.length = 0;
 for (const f of group) {
   if (f.upright) {
     stream([f.x-79,f.by-49],[f.x+7,f.by+Math.min(f.h*.54,118)],f.start-.16,.71,f.pale?.24:.45,16);
   } else if (f === group[0] && !f.solemn) {
     stream([f.bx-70,f.y+9],[f.x,f.y],f.start-.19,.64,.30,-4);
   }
 }
 if (group[0].ask) {
   const action=group[1];
   stream([136,488],[625,397],group[0].start-.23,1.19,1.12,17);
   stream([245,401],[718,483],action.start-.66,1.72,1.55,-44);
   stream([255,552],[701,471],action.start-.37,1.47,1.09,21);
   stream([376,482],[977,331],action.out-.15,1.57,1.26,-28);
 }
 return streams.slice();
});

function current(s,t){
 let u=(t-s.t)/s.d;if(u<-.32||u>1.37)return;
 for(let p of s.a){
  let q=(u+p.dx*.75)*(1+p.grad);if(q<0||q>1)continue;
  const e=sin(PI*q);
  let x=s.from[0]+(s.to[0]-s.from[0])*q;
  let y=s.from[1]+(s.to[1]-s.from[1])*smooth(q)+e*(sin(q*6+p.ribbon*.84+t*1.9)*12+p.spread*1.25-s.lift+5*(p.ribbon-1))+p.spread*.39;
  let a=(.48+.49*p.intensity)*e*(.30+.7*sin(p.phase+t*5)**2);
  grain(x,y,p.size,a,p.shade,p.hot);
 }
}
function lettering(f,t,bright){
 const {points,pixels,glyph,ink,sh,wash,bx,by,x,y,h,w,width,start,out,tw,solemn,unique,ask,pale}=f;
 const env=ease(start-.08,start+.31,t)*(1-ease(out,out+tw+.24,t));
 if(env<.002)return;
 const buf=pixels.data;
 for(let p of points)buf[p.k]=p.a*ease(p.t0-.058,p.t0+.094,t)*(1-ease(p.t1-.072,p.t1+.097,t));
 ink.putImageData(pixels,0,0);
 // 局部压暗，空隙处保持透明。逆光时允许单独读出每一笔。
 let mat=0;
 for(const point of points)if(buf[point.k]>55)mat+=1;
 const m=clamp(mat/points.length*1.4);
 if(f.sky){
   blit(ember,x,y,106,h*1.45,env*m*.54);
 }else if(f.upright){
   blit(veil,x,y-(1-m)*h*.26,134,(h*1.4+62)*(.6+.4*m),env*m*(bright?.76:.48));
 }else blit(veil,x-(1-m)*w*.22,y+2,(w*1.43+79)*(.62+.38*m),h*2.5,env*m*(bright?.82:solemn?.37:.55));
 sh.clearRect(0,0,wash.width,wash.height);
 sh.shadowColor=f.sky?'#ffde9db0':'#060407';sh.shadowOffsetY=f.sky?0:2;
 for(let b of (f.sky?[6,2]:[14,5,2])){sh.shadowBlur=b;sh.drawImage(glyph,42,42)}
 sh.shadowOffsetY=0;sh.shadowColor=unique?'#fa9b45d0':'#f7ae573b';sh.shadowBlur=unique?13:5;sh.drawImage(glyph,42,42);
 ctx.globalAlpha=1;ctx.drawImage(wash,bx-42,by-42);
 ctx.globalAlpha=1;
}
function silk(f,t){
 const {start,out,tw,solemn,unique,ask,pale,x,y,w,h}=f;
 const n=f.fresh?(f.upright?67:31):unique?240:116;
 let e=ease(start+.11,start+.85,t)*(1-ease(out+.08,out+tw+.24,t));
 if(e<.012)return;
 let b=t-start;
 for(let i=0;i<n;i++){
  const v=sin(i*3.2+t*.47+f.start);
  const pos=((i*.61803+b*(.095+.045*sin(i*5.43)))%1);
  let x1=x+(pos-.5)*(w+102);
  let y1=y+cos(i*33.416+b*.63)*h*.59+v*14-(unique?9:0);
  if(f.upright){x1=x+cos(i*33.416+b*.63)*w*.58+v*14;y1=y+(pos-.5)*(h+66)}
  let alpha=(.12+.78*sin(b*1.9+i*.73)**8)*sin(PI*pos);
  grain(x1,y1,.7+.82*(.5+v*.5),e*alpha*(f.fresh?.72:pale?.68:1.16),pale?7:i%5,i%11===2);
 }
}
// 最后一抹日光沉到字后，保留细碎弧光
function lastLight(t,action){
 const {start,out}=action;
 const b=ease(start-.46,start+.78,t)*(1-ease(out-.41,out+.89,t));
 if(b<=0)return;
 ctx.globalCompositeOperation='lighter';
 blit(ember,540,472,418,210,b*.21);
 const rand=rng(7394);
 for(let i=0;i<1250;i++){
  let pos=rand(),side=rand()>.5?1:-1;
  const theta=pos*2.74-.12;
  let split=rand(),turn=sin(t*.74+pos*9+side*.83);
  let rad=141+rand()**3*split*24+(i%7===0?7:0);
  let x=540+side*rad*sin(theta+.13);
  let y=459-rad*cos(theta+.13)+2*turn;
  let scatter=(1-b)*rand();
  x+=(t<out-.9?-1:1)*scatter*130;
  y+=sin(i+scatter*4)*scatter*65;
  const alpha=b*(.12+.56*rand())*(.18+.82*turn*turn)*(1-ease(.58,1,pos));
  grain(x,y,.56+rand()**4*1.33,alpha,i%5,i%29===2);
 }
 blit(halo,540,319,49,42,b*.6);blit(halo,540,319,153,3,b*.52);
 ctx.globalCompositeOperation='source-over';
}
function paint(index,t){
 ctx.globalCompositeOperation='source-over';ctx.globalAlpha=1;ctx.clearRect(0,0,1080,912);
 const group=letters[index], clip=clips[index];
 const visible=group.filter(f=>t>=f.start-.58 && t<=f.finish);
 if(group[0].ask)lastLight(t,group[1]);
 for(let f of visible)lettering(f,t,clip.bright);
 ctx.globalCompositeOperation='lighter';
 for(let s of streamsByClip[index])current(s,t);
 for(let f of visible){fly(f,t);silk(f,t)}
 ctx.globalAlpha=1;ctx.globalCompositeOperation='source-over';
 // Short pauses between spoken phrases may leave a few drifting grains.
 // Bring the very last frame to transparent before switching textures.
 const end=(Math.ceil(clip.duration*24)-1)/24;
 if(t>end-.18){
   ctx.globalCompositeOperation='destination-out';
   ctx.globalAlpha=ease(end-.18,end,t);
   ctx.fillStyle='#000';ctx.fillRect(0,0,cv.width,cv.height);
   ctx.globalCompositeOperation='source-over';ctx.globalAlpha=1;
 }
 // A single texture upload for both vertical columns or both lines of the request.
 if(group[0].ask)return 2;
 return group[0].upright && (clip.horizontalAt===undefined || t<clip.horizontalAt) ? 1 : 0;
}
window.paint=paint;
window.clipLengths=clips.map(c=>c.duration);
