// Procedural motion study. All animation is a function of time, including sparks.
(function(root){
'use strict';
const {cos,sin,pow,PI,hypot,min,max,abs,atan2,sqrt,floor}=Math,TAU=PI*2;
const clamp=x=>min(1,max(0,x)), mix=(a,b,t)=>a+(b-a)*t;
const ease=x=>clamp(x)**2*(3-2*clamp(x));
const rand=n=>{const v=sin(n*83.31+33)*3473.27;return v-floor(v)};
const sets=[ForgePaths(0),ForgePaths(1),ForgePaths(2),ForgePaths(3)];
const duration=7.6;
function ForgeView(canvas,newCanvas,room){
 const ctx=canvas.getContext('2d'),W=canvas.width,H=canvas.height,scale=W/1600;
 const sheet=newCanvas(W,H),bg=sheet.getContext('2d');
 const light=(g,x,y,r,stops)=>{
  const d=g.createRadialGradient(x,y,0,x,y,r);
  stops.forEach(([s,c])=>d.addColorStop(s,c));g.fillStyle=d;g.fillRect(x-r,y-r,2*r,2*r);
 };
 bg.fillStyle='#020509';bg.fillRect(0,0,W,H);
 light(bg,.49*W,.46*H,.62*W,[[0,'#13232d'],[.57,'#0a141b'],[1,'#04070b']]);
 light(bg,.18*W,.78*H,.5*W,[[0,'#13414944'],[1,'#061a2800']]);
 light(bg,.8*W,.13*H,.6*W,[[0,'#3546442e'],[1,'#03101900']]);
 for(let i=0;i<99;i++){
  const x=W*rand(i+41),y=H*rand(i+313),r=(.024+.17*rand(i))*W;
  light(bg,x,y,r,[[0,i%2?'#4369760e':'#0000001b'],[1,'#00000000']]);
 }
 const grain=bg.getImageData(0,0,W,H);
 let seed=147;
 for(let i=0;i<grain.data.length;i+=4){
  seed=Math.imul(seed,1664525)+1013904223|0;
  const v=seed/2147483648*2.85;
  for(let j=0;j<3;j++)grain.data[i+j]+=v;
 }
 bg.putImageData(grain,0,0);
 function sprite(white){
   const f=newCanvas(160,160),g=f.getContext('2d');
   light(g,80,80,80,white?[[0,'#fffee2'],[.048,'#fff6b8eb'],[.12,'#ffca63aa'],[.28,'#ff831937'],[.56,'#ff751412'],[1,'#ff560000']]:
     [[0,'#ffde8fce'],[.13,'#ffac4b96'],[.35,'#ff921931'],[.7,'#ff731116'],[1,'#ff570000']]);
   return f;
 }
 const spark=sprite(true),haze=sprite(false);
 function glow(x,y,r,alpha=.8,s=spark){
   if(alpha<=.004)return;
   ctx.globalAlpha=min(1,alpha);ctx.drawImage(s,x-r,y-r,2*r,2*r);
 }
 function point(x,y,r,alpha,col='#fff3c2'){
   if(alpha<=.008)return;
   ctx.fillStyle=col;ctx.globalAlpha=min(1,alpha);ctx.beginPath();ctx.arc(x,y,r,0,TAU);ctx.fill();
 }
 function pin(x,y,r,f,a){
   if(f<.04)return;
   glow(x,y,r*3.4,f*.52);glow(x,y,r*.72,f);
   ctx.save();ctx.translate(x,y);ctx.rotate(a);
   ctx.globalAlpha=min(1,f*.97);ctx.fillStyle='#ffefba';
   for(let k=0;k<2;k++){
     ctx.beginPath();ctx.moveTo(-r,0);ctx.lineTo(0,.64);ctx.lineTo(r,0);ctx.lineTo(0,-.64);ctx.fill();
     ctx.rotate(PI/2);r*=.56;
   }ctx.restore();
 }
 function draw(seconds,id,weight=1,inRoom=false){
   const time=seconds, plume=id===1,fit=plume?.47:.567;
   ctx.globalAlpha=1;ctx.globalCompositeOperation='source-over';
   if(inRoom&&room&&room.width){
     ctx.drawImage(room,0,0,W,H);ctx.fillStyle='rgba(14,16,25,.17)';ctx.fillRect(0,0,W,H);
   }else{ctx.drawImage(sheet,0,0,W,H);inRoom=false;}
   ctx.save();ctx.scale(scale,scale);
   if(inRoom){
     ctx.beginPath();ctx.moveTo(374,22);ctx.lineTo(1430,22);ctx.lineTo(1430,378);ctx.lineTo(1305,380);ctx.lineTo(1262,483);ctx.lineTo(374,483);ctx.closePath();ctx.clip();
     ctx.translate(892,251);ctx.scale(fit,fit);weight*=plume?1.35:1.19;
   }else ctx.translate(800,450);
   ctx.globalCompositeOperation='lighter';
   const life=ease(time/.27)*(1-ease((time-6.57)/.96)),pulse=(.86+.14*cos(4.5*time))*life;
   if(!inRoom){
     for(let i=0;i<238;i++){
       const q=rand(i), x=1700*rand(i+344)-850+7*sin(i+time*q), y=980*rand(i+236)-480-time*q*4;
       const a=life*.42*(.5+.5*sin(q*time*2+5*i));
       point(x,y,.35+q*.93,a,'#fcb65d');
       if(i%9===0)glow(x,y,8,a*.42);
     }
   }
   const flare=(.83*ease(time/.18)*(1-ease((time-.22)/.63))+.22)*life;
   glow(0,0,245,flare*.85,haze);glow(0,0,74,flare);
   const dots=[],tips=[];
   const roll=plume?-.98+.97*ease(time/3.12)+.48*ease((time-3.16)/3.52):0;
   const coreAlpha=life*(1-ease((time-5.1)/1.3));
   function makePoint(p,a,b,cosA,sinA,wind,radial){
     let x=p.x,y=p.y,nx=p.nx,ny=p.ny;
     if(a.pivot&&p.q>0){
       const [u,v]=a.pivot,t=wind*ease(p.q*1.38);
       const co=cos(t),si=sin(t),dx=x-u,dy=y-v;
       x=u+co*dx-si*dy;y=v+si*dx+co*dy;
       nx=p.nx*co-p.ny*si;ny=p.ny*co+p.nx*si;
     }
     if(a.k===6){
       const inv=1/(1-.00066*y),d=.188*inv;
       const tx=ny+nx*.00066*x*inv,ty=-nx*d;
       const k=1/max(.0001,hypot(tx,ty));
       return {x:839+(x+11)*inv,y:744+d*y,u:-ty*k,v:tx*k,w:p.r*weight*inv*.74};
     }
     const py=(sinA*x+cosA*y)*radial;
     const edge=inRoom&&abs(py)*fit>184;
     return {x:(cosA*x-sinA*y)*radial,y:edge?Math.sign(py)*(184+41*Math.tanh((abs(py)*fit-184)/41))/fit:py,
          u:cosA*nx-sinA*ny,v:sinA*nx+cosA*ny,w:p.r*weight};
   }
   function stroke(a){
     const elapsed=time-a.start;
     if(elapsed<=0)return;
     const core=!a.k, z=elapsed/a.duration;
     // The leading point never backs up. The tail travels in the same direction.
     const head=clamp(z+.036*sin(TAU*clamp(z)));
     const cut=core?5.12:plume?5.16:5.08;
     const tail=clamp((time-cut-.24*(a.start-.25)+.08*sin(a.seed))/(core?1.06:1.44));
     if(tail>=head)return;
     const turn=core?(-1.88+1.18*time):roll;
     const radial=a.k===6?1:core?(.42+.56*ease(time/1.44)+.05*sin(3*time)):
          plume?.82+.18*ease(time/3.1)+.03*ease((time-3)/2.1):1;
     const spin=a.k===6?0:core?turn:plume?turn*1.2:.011*sin(1.54*time+a.k);
     const spinCurl=a.wind*(-1.34*(1-ease((z-.42)/.71))+.18*sin(3*elapsed+a.k));
     const co=cos(spin),si=sin(spin);
     const pts=a.pts,n=pts.length-1;
     const at=f=>{
       const j=min(n-1,floor(f*n)),h=f*n-j,v=pts[j],w=pts[j+1];
       const p={x:mix(v.x,w.x,h),y:mix(v.y,w.y,h),nx:mix(v.nx,w.nx,h),ny:mix(v.ny,w.ny,h),r:mix(v.r,w.r,h),q:mix(v.q,w.q,h)};
       return makePoint(p,a,f,co,si,spinCurl,radial);
     };
     const line=[at(tail)];
     for(let j=floor(tail*n)+1;j<head*n;j++)line.push(makePoint(pts[j],a,j/n,co,si,spinCurl,radial));
     const tip=at(head);line.push(tip);
     const fade=life*ease(z*14)*(1-ease((tail-.82)/.18));
     const lum=fade*a.lum*(.91+.09*cos(a.seed+elapsed*2.7));
     const hot=1-ease((z-.9)/.25),primary=a.style.lead;
     const cutLen=max(1,line.length-1);
     if(a.style.beads){
       for(let j=3;j<n;j+=4){
         if(j/n<tail||j/n>head)continue;
         const v=at(j/n);point(v.x,v.y,.85,lum*.71,'#ffd685');
       }
       return;
     }
     const area=(pad,col,alpha)=>{
       if(alpha<=.006)return;
       ctx.beginPath();
       for(let k=0;k<2;k++){
         const sign=k?-1:1;
         for(let i=0;i<=cutLen;i++){
           const j=k?cutLen-i:i,p=line[j];
           const f=sign*(p.w+pad)*p.f;
           ctx.lineTo(p.x+p.u*f,p.y+p.v*f);
         }
       }
       ctx.closePath();ctx.globalAlpha=min(1,alpha);ctx.fillStyle=col;ctx.fill();
     };
     for(let j=0;j<=cutLen;j++)line[j].f=(tail>0?ease(j/8):1)*(1-.54*hot*ease((j-cutLen+5)/5));
     if(!a.style.silkLine){
       if(inRoom){
         ctx.globalCompositeOperation='source-over';
         area(1.35,'#702e08',lum*.45);
         ctx.globalCompositeOperation='lighter';
       }
       area(2.8,'#ff8614',lum*(plume?.084:.066));
       area(.94,'#ff9922',lum*.21);
     }
     const living=(a.style.silkLine?.68:(a.style.blade?.81:.77))+.12*hot;
     area(0,a.style.silkLine?'#ffb44e':plume?'#ffad37':'#ffca68',lum*living);
     // Narrow bands of white gold chase one another down each centre-line.
     if(a.style.lead && !core){
       // Woven highlights, spaced in screen units on the two sides of a strand.
       for(const side of [-1,1]){
         ctx.beginPath();
         for(let j=0;j<=cutLen;j++){
           const v=line[j],u=mix(tail,head,j/cutLen),k=sin(PI*u);
           const ripple=sin(18.2*u-3.8*time+a.k);
           const d=side*(8+10*ripple)*k;
           ctx.lineTo(v.x+v.u*d,v.y+v.v*d);
         }
         ctx.globalAlpha=lum*.42;ctx.strokeStyle='#ffb843';ctx.lineWidth=.8*weight;ctx.stroke();
       }
       // Tiny tapered lozenges with a broken dotted hairline along the back.
       for(let i=0;i<24;i++){
         const f=.16+i*.0087;
         if(f<=tail||f>=head)continue;
         const r=at(f),h=(a.k===6?.42:1)*(15+13*sin(PI*i/23));
         const x=r.x+r.u*h,y=r.y+r.v*h;
         const shine=.69+.31*cos(i*.61-3.38*time);
         const fac=lum*shine*ease((head-f)*22)*ease((f-tail)*22);
         if(i===9||i===16){
           ctx.save();ctx.translate(x,y);ctx.rotate(atan2(-r.u,r.v));
           ctx.beginPath();ctx.moveTo(-6,0);ctx.lineTo(0,-2.3);ctx.lineTo(6,0);ctx.lineTo(0,2.3);ctx.closePath();
           ctx.globalAlpha=fac;ctx.strokeStyle='#ffcd70';ctx.lineWidth=.94;ctx.stroke();ctx.restore();
           glow(x,y,7,fac*.47);
         }else if(abs(i-9)>1&&abs(i-16)>1)point(x,y,.94,fac,'#ffcf73');
       }
     }
     if(!a.style.blade&&!a.style.silkLine){
       const pos=elapsed*.83-a.seed*.055;
       const dash=pos-floor(pos);
       for(let j=0;j<line.length;j+=4){
         const v=line[j],f=mix(tail,head,j/cutLen);
         const d=min(abs(dash-f),1-abs(dash-f));
         const glint=(.1+.9*pow(max(0,1-9.5*d),2))*sin(PI*f);
         if(d<.12||j%12===0)glow(v.x,v.y,12+3*weight,glint*lum*.46,haze);
       }
       if(dash<head&&dash>tail){
         const p=at(dash);dots.push([p.x,p.y,7,lum*sin(PI*dash)*.71]);
       }
       const strength=lum*hot*(primary?1.2:.66);
       if(strength>.025){
         // Bright liquid crescent immediately behind each active pen.
         ctx.lineCap='round';ctx.lineJoin='round';
         for(let l=0;l<5;l++){
           ctx.beginPath();
           const run=min(.27,105/a.length);
           for(let k=0;k<=8;k++){
             const f=head-(l+k/8)*run/5;
             if(f<=tail)break;
             const v=at(f);ctx.lineTo(v.x,v.y);
           }
           ctx.lineWidth=(primary?1.58:1.17)*weight;
           ctx.strokeStyle='#ffe8a0';ctx.globalAlpha=clamp(strength*(1-l*.2)*.86);ctx.stroke();
         }
         for(let i=0;i<12;i++){
           const h=head-i*4.4/a.length;
           if(h<tail)break;
           const r=at(h);
           glow(r.x,r.y,primary?22:12,strength*(1-i/12)*.21,haze);
           point(r.x,r.y,(.45+.83*weight)*(1-i/16),strength*(1-i/12),'#fffacc');
         }
         tips.push([tip.x,tip.y,(primary?22:10)*(.78+.22*cos(time*9+a.seed)),strength,atan2(-tip.u,tip.v)]);
       }
       // Stable seeds. Embers are born at the moving front, not in the empty field.
       const count=primary?119:26;
       for(let j=0;j<count;j++){
         const seed=j+121*a.seed;
         const b=rand(seed)*.97;
         const life0=.31+rand(seed+57)*.65;
         const age=(elapsed-b*a.duration)/life0;
         if(age<=0||age>=1)continue;
         const h=clamp(b+.036*sin(TAU*b));
         if(h<tail)continue;
         const v=at(h),distance=(rand(seed+41)-.5)*age*94;
         const x=v.x+distance*v.u+age*12*(rand(seed+87)-.5);
         const y=v.y+distance*v.v-age*age*22;
         const bright=lum*pow(1-age,.82)*(.69+.31*cos(17*age+j));
         point(x,y,.52+rand(seed+37)*1.01,bright,'#ffe08b');
         if(j%3===0)glow(x,y,7,bright*.88);
       }
       if(tail>0)for(let j=0;j<24;j++){
         const f=tail-rand(j+a.seed)*.24;
         if(f<=0)continue;
         const v=at(f),q=(tail-f)*4;
         point(v.x+57*q*sin(31*j),v.y-46*q*rand(j),.57+.62*rand(j+73),lum*(1-q),'#ffcd62');
       }
     }
   }
   // A broken corona spins up around the first seed, then yields to the arms.
   ctx.save();
   const dawn=ease((time-.21)/1.08),settle=1-.65*ease((time-1.54)/1.96);
   const rim=coreAlpha*dawn*settle;
   ctx.rotate(time*.39+.28*dawn);
   for(let i=0;i<3;i++){
     ctx.rotate(TAU/3);
     for(let j=0;j<2;j++){
       const r=(72+6*j)*(.34+.66*dawn);
       ctx.beginPath();ctx.arc(0,0,r,-.34,-.34+dawn*(1.55-.35*j));
       ctx.lineWidth=(1.46-j*.54)*weight;ctx.strokeStyle='#ffbf5c';ctx.globalAlpha=rim;ctx.stroke();
     }
     for(let k=0;k<16;k++){
       const theta=.108*k+.28,r=(.34+.66*dawn)*(k===7?93:86);
       point(r*cos(theta),r*sin(theta),k===7?2.2:1,rim*.94,'#ffdb8a');
     }
   }
   ctx.restore();
   for(const a of sets[id])stroke(a);
   for(const v of dots)glow(...v);
   for(const v of tips)pin(...v);
   pin(0,0,24+37*flare,coreAlpha,-.17+time*.12);
   glow(0,0,12+2*sin(time*3.37),coreAlpha);
   // Trailing glints on the settled gold.
   for(let j=0;j<9;j++){
     const a=sets[id][9+floor(rand(j+11)*(sets[id].length-10))];
     const v=a.pts[floor(.35*a.pts.length)],b=pow(max(0,cos(time*3+j*4.2)),16);
     const ang=plume?roll*1.2:.011*sin(time*1.54+a.k);
     const f=ease((time-a.start-a.duration*.4)*4)*(1-ease((time-5.35)/.5));
     const sc=plume?.82+.18*ease(time/3.1)+.03*ease((time-3)/2.1):1;
     pin(sc*(v.x*cos(ang)-v.y*sin(ang)),sc*(v.y*cos(ang)+v.x*sin(ang)),13,life*b*f*.74,.28);
   }
   ctx.restore();
   if(inRoom){
     ctx.save();ctx.scale(scale,scale);ctx.globalCompositeOperation='lighter';
     ctx.beginPath();
     const mask=[[504,748],[1154,746],[1342,901],[390,901]];
     for(const [x,y] of mask)ctx.lineTo(x,y);
     ctx.closePath();ctx.clip();ctx.beginPath();ctx.rect(0,0,1600,900);
     for(const object of [
       [[695,739],[903,738],[953,802],[840,813],[732,820],[698,774]],
       [[1011,735],[1105,736],[1090,793],[1080,803],[1012,802],[1003,788]]
     ]){
       ctx.moveTo(...object[0]);for(const p of object.slice(1))ctx.lineTo(...p);ctx.closePath();
     }
     ctx.moveTo(677,807);ctx.ellipse(574,807,103,40,-.05,0,TAU);
     ctx.clip('evenodd');
     dots.length=0;tips.length=0;weight*=.91;
     for(const a of sets[id+2])stroke(a);
     for(const v of dots)glow(...v);
     for(const [x,y,r,f,angle] of tips)pin(x,y,.65*r,.85*f,angle);
     ctx.restore();
   }
 }
 return {draw,duration};
}
root.ForgeView=ForgeView;
})(typeof window==='undefined'?globalThis:window);

