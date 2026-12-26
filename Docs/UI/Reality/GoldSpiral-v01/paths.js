// 悬炉铸日 · 炉火金纹 / editable centre-lines. Units are in a 1600 × 900 view.
// "curl" extends the last Bezier along its tangent. A thread always owns its
// own start, travel time and radius. No texture atlas or radial reveal.
(function(root){
'use strict';
const {PI, sin, cos, hypot, atan2, max, min, pow} = Math, tau=2*PI;
const clamp=x=>min(1,max(0,x));
const smooth=x=>clamp(x)**2*(3-2*clamp(x));
const mix=(a,b,t)=>a+(b-a)*t;
function shapes(which){
  let paths=[], angle=0, sx=1, sy=1, delay=0, group=0;
  function set(a,x,y,t,k){angle=a;sx=x;sy=y;delay=t;group=k;}
  function build(t,d,w,strength,commands,curl,style={}){
    const raw=[],c=cos(angle),s=sin(angle);
    let length=0, pivot=null, endTurn=0;
    const append=(x,y,q=0)=>{
      const prev=raw[raw.length-1];
      if(prev)length+=hypot(x-prev.x,y-prev.y);
      raw.push({x,y,l:length,q});
    };
    let [x,y]=commands;
    append(x,y);
    for(let i=2;i<commands.length;i+=6){
      const [a,b,r,u,j,k]=commands.slice(i,i+6);
      const n=max(16,Math.ceil((hypot(a-x,b-y)+hypot(r-a,u-b)+hypot(j-r,k-u))/3.3));
      for(let n0=1;n0<=n;n0++){
        const v=n0/n,m=1-v;
        append(m**3*x+3*m*m*v*a+3*m*v*v*r+v**3*j,m**3*y+3*m*m*v*b+3*m*v*v*u+v**3*k);
      }
      x=j;y=k;
    }
    if(curl){
      const [radius,dir,turns,ratio=.14]=curl;
      const last=raw[raw.length-2];
      const start=atan2(y-last.y,x-last.x)-dir*PI*.5;
      pivot=[x-radius*cos(start),y-radius*sin(start)];
      endTurn=dir;
      const count=Math.ceil(turns*104);
      for(let i=1;i<=count;i++){
        const q=i/count, a=start+dir*turns*tau*q;
        const r=radius*(1-(1-ratio)*q*(1.08-.08*q));
        append(pivot[0]+cos(a)*r,pivot[1]+sin(a)*r,q);
      }
    }
    const count=Math.ceil(length/3.05), pts=[];
    let h=1;
    for(let i=0;i<=count;i++){
      const l=length*i/count;
      while(h<raw.length-1 && raw[h].l<l)h++;
      const v=raw[h-1],b=raw[h],u=clamp((l-v.l)/max(.00001,b.l-v.l));
      const x=mix(v.x,b.x,u), y=mix(v.y,b.y,u);
      pts.push({x:c*x*sx-s*y*sy,y:s*x*sx+c*y*sy,q:mix(v.q,b.q,u)});
    }
    for(let i=0;i<=count;i++){
      const a=pts[max(0,i-1)],b=pts[min(count,i+1)],p=pts[i];
      const k=1/max(.0001,hypot(b.x-a.x,b.y-a.y));
      p.nx=(a.y-b.y)*k;p.ny=(b.x-a.x)*k;
    }
    const seq=paths.length;
    const add=(width,lum,lag,from,to,offset,style0={})=>{
      const points=[];
      const m=max(2,Math.round((to-from)*count));
      for(let j=0;j<=m;j++){
        const u=j/m;
        const p=pts[Math.round(mix(from,to,u)*count)];
        const off=typeof offset==='function'?offset(u,p):offset;
        const x=p.x+p.nx*off,y=p.y+p.ny*off;
        const taper=pow(max(0,sin(PI*u)),.54);
        const force=.87+.13*cos(u*5.6+seq*.89)+.09*sin(u*17.6+seq);
        const vel=width*force*(style0.blade ? pow(max(0,sin(PI*u)),1.65)*(.42+1.1*u) : .12+min(1,taper*1.7)*.88);
        points.push({x,y,r:vel*.5,nx:p.nx,ny:p.ny,q:p.q});
      }
      paths.push({pts:points,length:length*(to-from),start:t+delay+d*from+lag,duration:d*(to-from),
        k:group,lum,seed:(seq*1.634+paths.length*1.919)%tau,width,
        pivot:pivot&&[c*pivot[0]*sx-s*pivot[1]*sy,s*pivot[0]*sx+c*pivot[1]*sy],
        wind:endTurn,style:style0});
    };
    add(w,strength,0,0,1,0,style);
    if(style.silk){
      const sign=Math.sign(style.silk), gap=Math.abs(style.silk);
      add(w*.52,strength*.86,.085,.018,.988,(u,p)=>sign*gap*(.15+.85*pow(sin(PI*u),.72))*(1-p.q*.74),{silkLine:true});
      add(w*.29,strength*.73,.162,.048,.91,(u,p)=>-sign*gap*1.42*sin(PI*u)*(.48+.52*sin(PI*u*1.87)**2)*(1-p.q),{silkLine:true});
    }
    if(style.quill){
      const a=style.quill;
      add(5.25,strength*.56,.062,.12,.48,u=>a*12*sin(PI*u)**1.4,{blade:true});
      add(.82,strength*.82,.164,.106,.55,u=>a*17.2*sin(PI*u),{silkLine:true});
    }
    if(style.beads) add(.95,strength,.24,.15,.79,u=>style.beads*17.3*sin(PI*u),{beads:true});
  }
  const p=build;
  // The preview table has its own vanishing point. These paths live in the
  // tabletop plane. Foreground objects interrupt the moving light.
  if(which>=2){
    set(0,1,1,0,6);
    const b=which===3;
    p(2.15,3.61,1.75,.96,[105,-8,99,93,117,162,89,245,36,397,-96,229,-96,397],[58,-1,1.72],{silk:6.8,lead:true});
    p(2.97,2.44,1.47,.94,[72,280,45,324,-4,314,-4,390],[45,-1,1.52],{silk:5});
    p(2.67,3.06,1.81,.97,[108,127,91,286,214,357,246,258],[70,-1,1.83],{silk:-7.3,lead:true});
    p(3.19,1.93,1.25,.86,[143,263,194,313,251,285,310,165],null,{silk:5.2});
    p(2.46,3.21,1.97,.99,[-111,-15,-191,85,-93,249,-161,360,-213,441,-262,418,-272,537],[52,1,1.46],{silk:-6.2,lead:true});
    p(3.16,2.2,1.4,.94,[-145,327,-185,391,-259,362,-259,406],[33,-1,1.34],{silk:4.9});
    p(3.39,2.14,1.55,.87,[62,289,14,353,84,495,178,465],[44,-1,1.57],{silk:-5.9});
    if(b){
      p(3.05,2.39,1.47,.93,[70,278,-34,407,-124,211,-202,319],[40,-1,1.69],{silk:6.3});
      p(3.27,2.64,1.35,.9,[96,232,52,354,199,418,331,320],null,{silk:-7});
    }else{
      p(3.26,2.32,1.37,.94,[73,293,29,438,199,333,277,407],[44,1,1.59],{silk:-5});
      p(3.35,2.25,1.49,.85,[-136,272,-125,405,-163,443,-266,480],null,{silk:-6});
    }
    return paths;
  }
  // The open solar centre. The three fine hooked flames start at the same spark.
  for(let k=0;k<3;k++){
    set(k*tau/3+.3,1,1,k*.106,0);
    p(.10,1.35,2.4,1,[0,0, 13,7,34,-16,13,-34, -14,-58,-59,-27,-54,10, -50,51,4,80,47,55],null,{silk:5.6});
    p(.39,1.04,4.0,.93,[24,-1, 45,-43,-17,-76,-52,-44],null,{blade:true});
  }
  if(which===0){
    // Two long cloud streams. The far side is intentionally shorter and later.
    for(let side=0;side<2;side++){
      set(side?PI+.066:-.024,side?.945:1,side?.96:1,side?.17:0,1+side);
      p(.65,3.38,2.04,1,[-31,42, -96,-8,-37,-108,75,-116, 192,-124,266,-70,366,-116, 471,-164,447,-291,337,-291],[75,-1,2.02],{silk:7.1,quill:1,lead:true});
      p(1.22,2.15,1.62,.95,[34,-110, 122,-133,156,-210,230,-210],[44,1,1.4],{silk:-5.2});
      p(1.37,1.13,1.2,.80,[72,-119,161,-146,152,-239,280,-266]);
      p(1.6,1.88,1.1,.82,[154,-168, 252,-339,444,-307,542,-371],[34,-1,1.19]);
      p(2.02,1.55,1.7,.8,[200,-224,335,-380,502,-262,644,-391],null,{blade:true});
      p(1.04,3.62,2.28,1,[19,-54, 80,-55,99,2,186,7, 344,30,409,-50,531,-74, 727,-112,788,118,614,145],[92,1,2.1],{silk:-8.4,quill:-1,lead:true});
      p(1.36,2.65,1.68,.95,[66,-39, 144,0,110,93,225,93],[39.5,-1,1.62],{silk:5});
      p(1.95,1.90,1.46,.89,[195,12, 338,33,374,-12,443,38],[46,1,1.31],{silk:5.6});
      p(2.12,2.88,1.82,.94,[279,9, 425,-8,440,-137,528,-161, 653,-193,709,-93,879,-201],null,{silk:6.3,lead:true});
      p(2.32,1.96,1.52,.88,[395,-44, 461,-115,448,-239,540,-247],[43,1,1.64],{silk:-5.1});
      p(2.75,1.8,1.06,.86,[522,-161, 624,-191,628,-296,794,-309],[54,-1,1.42],{silk:5.4});
      p(2.69,1.47,2.65,.92,[508,-70, 624,-113,708,-54,847,-108],null,{blade:true});
      p(2.88,1.83,1.3,.87,[592,-77, 735,-66,768,43,884,11],null,{silk:5.7});
      p(3.19,2.06,1.95,.96,[665,-46, 768,41,729,150,892,195],null,{silk:8.2});
      p(3.25,1.9,1.13,.87,[717,31,752,178,617,204,553,169],[22,-1,1.12]);
      p(2.89,1.57,1.08,.78,[553,-163,617,-172,684,-199,667,-237],[21,-1,1.36]);
      p(1.74,1.18,1.03,.81,[148,45, 194,106,266,133,337,81]);
      p(2.09,1.11,3.8,.86,[258,105, 320,92,347,8,420,16],null,{blade:true});
      p(3.5,1.4,.98,.78,[694,125, 657,205,728,250,858,300]);
      p(3.34,1.46,1.44,.85,[658,-142,744,-128,758,-210,792,-230],[28,-1,1.36],{silk:4});
    }
  }else{
    // Give each feather its own 120-degree sector. Bend the stem as it
    // grows outwards. The tip retains a circular scroll instead of shearing.
    function feather(t,d,w,lum,cmd,curl,style){
      const pts=[];
      for(let j=0;j<cmd.length;j+=2){
        const x=cmd[j],y=cmd[j+1],r=hypot(x,y);
        const th=-3.66*(1-Math.exp(-(r-50)/381));
        pts.push(x*cos(th)-y*sin(th),x*sin(th)+y*cos(th));
      }
      p(t,d,w,lum,pts,curl,style);
    }
    for(let k=0;k<3;k++){
      set(k*tau/3+.93,.82,.82,k*.122,k+1);
      feather(.49,3.30,2.43,1,[52,0, 87,18,144,2,176,-20, 235,-63,310,-60,333,-106],[92,-1,2.12],{silk:8,quill:1,lead:true});
      feather(.88,2.4,1.26,.94,[87,6, 138,21,221,-62,279,-91],[39,-1,1.43],{silk:4.3});
      feather(1.04,2.1,1.2,.86,[118,1, 179,-29,253,-83,299,-116],null,{beads:-.82});
      feather(1.10,3.64,2.19,.99,[137,-3, 218,-17,250,67,351,92, 423,111,484,38,493,-29],[83,-1,1.96],{silk:-7.1,lead:true});
      feather(1.39,2.9,1.47,.92,[191,-19, 235,-9,300,54,361,46],[39,-1,1.38],{silk:5.4});
      feather(1.42,2.38,1.43,.90,[165,-17, 262,-22,298,96,418,82],null,{beads:.72});
      for(let j=0;j<4;j++){
        const v=j/3;
        feather(1.48+.12*j,1.64+.19*v,3.8-1.9*v,.88,[167+v*37,-8+6*v, 245+v*13,67+78*v,327+v*20,138+108*v,435+54*v,91+133*v],null,{blade:true});
      }
      feather(1.94,3.19,2.17,.95,[221,45, 322,204,426,260,537,211, 612,174,623,54,583,-45],[36,1,1.52],{silk:8.2,lead:true});
      feather(2.24,2.51,1.84,.96,[334,88, 455,121,529,35,529,-84, 529,-162,474,-267,393,-277],[46,-1,1.54],{silk:6.4});
      feather(2.95,2.63,1.93,.97,[403,137, 558,150,691,273,861,148],null,{silk:9,lead:true});
      feather(3.13,2.27,1.45,.93,[520,-105, 535,-251,546,-448,451,-536],[90,-1,1.72],{silk:6.1});
      feather(3.2,2.35,1.08,.85,[486,232, 626,217,732,332,976,176],null,{silk:5.3});
    }
  }
  // Attach the roots of the offshoots to the closest older stroke. Delay
  // them until the front has passed their junction. Keep their tips fixed.
  const roots=[];
  for(const a of paths){
    if(!a.k||a.style.silkLine||a.style.beads||a.style.blade||a.start<1.04) {
      if(a.k&&a.style.lead)roots.push(a);
      continue;
    }
    let dx=0,dy=0,dist=42,onset=0;
    const v=a.pts[0];
    for(const b of roots){
      if(a.k!==b.k||b.start>=a.start)continue;
      for(let i=1;i<b.pts.length;i++){
        const q=b.pts[i],d=hypot(q.x-v.x,q.y-v.y);
        const arrive=b.start+(i/(b.pts.length-1))*b.duration;
        if(d<dist&&arrive<a.start+.72){dist=d;dx=q.x-v.x;dy=q.y-v.y;onset=arrive;}
      }
    }
    const dt=max(0,onset+.045-a.start);
    if(a.style.lead||a.width>1.2)roots.push(a);
    const index=paths.indexOf(a);
    for(let j=index;j<paths.length;j++){
      const b=paths[j];
      if(j>index&&!b.style.silkLine&&!b.style.blade&&!b.style.beads)break;
      b.start+=dt;
      for(let i=0;i<b.pts.length;i++){
        const m=1-smooth((i*3.05+(j===index?0:15))/max(70,dist*4));
        if(m===0)break;
        b.pts[i].x+=m*dx;b.pts[i].y+=m*dy;
      }
    }
  }
  return paths;
}
root.ForgePaths=shapes;
})(typeof window==='undefined'?globalThis:window);

