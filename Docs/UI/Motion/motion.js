// SunForge VR · object-space 2D animation, in the 2000 × 1142 composition.
// A design study. The approved atlas and typography are loaded from Items-v1.
// Every frame is a function of (scene, elapsed) so the editor can scrub both ways.
(()=>{
'use strict';
const PI=Math.PI;
const mix=(a,b,t)=>a+(b-a)*t;
const out3=t=>1-(1-clamp(t))**3;
const inc=(t,start,end)=>clamp((t-start)/(end-start));
const settings={
  forge:{intro:'白金卷云',out:'顺风散去',explain:'白金线从左向右卷出云头，云丝顺风飘散。'},
  spring:{intro:'霜花凝结',out:'化雪随风',explain:'冰晶沿霜脉逐簇长出，退场时从左到右化为细雪。'}
};
function shape(g,points){
  g.beginPath();g.moveTo(...points[0]);
  for(let i=1;i<points.length;i++)g.lineTo(...points[i]);
  g.closePath();
}
function face(g,pts,fill,stroke,width=1){
  shape(g,pts);if(fill){g.fillStyle=fill;g.fill()}
  if(stroke){g.strokeStyle=stroke;g.lineWidth=width;g.stroke()}
}
function line(g,pts,color,width){
  g.beginPath();g.moveTo(...pts[0]);for(let i=1;i<pts.length;i++)g.lineTo(...pts[i]);
  g.strokeStyle=color;g.lineWidth=width;g.stroke();
}
function gradient(g,x1,y1,x2,y2,colors){
  const grad=g.createLinearGradient(x1,y1,x2,y2);
  colors.forEach((color,i)=>grad.addColorStop(i/(colors.length-1),color));return grad;
}
function cell(atlas,ice){
  const plate=texture(1536,512),g=plate.getContext('2d');
  g.drawImage(atlas,0,ice?512:0,1536,512,0,0,1536,512);
  g.globalCompositeOperation='destination-in';
  for(const [a,b,c,d] of [[1536,0,.037,.968],[0,512,.21,.78]]){
    const f=g.createLinearGradient(0,0,a,b);
    f.addColorStop(0,'#0000');f.addColorStop(c,'#000');f.addColorStop(d,'#000');f.addColorStop(1,'#0000');
    g.fillStyle=f;g.fillRect(0,0,1536,512);
  }
  return plate;
}
function plate(g,art,ice){g.drawImage(art,-552,ice?-174:-197,1104,368)}
// A path consists of cubic Bézier segments followed optionally by a coiling nib.
// Measure arc length so short curves and extended leads travel at a similar pace.
function penPath(segments,spiral){
  const pts=[segments[0]];
  for(const [x1,y1,x2,y2,x3,y3] of segments.slice(1)){
    const [x0,y0]=pts.at(-1);
    const n=Math.max(12,Math.ceil((Math.hypot(x1-x0,y1-y0)+Math.hypot(x2-x1,y2-y1)+Math.hypot(x3-x2,y3-y2))/3.4));
    for(let i=1;i<=n;i++){
      const v=i/n,u=1-v;
      const at=(a,b,c,d)=>u*u*u*a+3*u*u*v*b+3*u*v*v*c+v*v*v*d;
      pts.push([at(x0,x1,x2,x3),at(y0,y1,y2,y3)]);
    }
  }
  if(spiral){
    const [x,y,rx,ry,turns,direction]=spiral;
    for(let i=1;i<=144;i++){
      const t=i/144,a=turns*TAU*t,f=(1-t)*.94+.06;
      pts.push([x+rx*f*sin(a),y-direction*ry*f*cos(a)]);
    }
  }
  let len=0;
  return pts.map(([x,y],i)=>{
    const a=pts[Math.max(0,i-1)],b=pts[Math.min(i+1,pts.length-1)];
    const dx=b[0]-a[0],dy=b[1]-a[1],d=Math.hypot(dx,dy)||1;
    if(i)len+=Math.hypot(x-a[0],y-a[1]);
    return {x,y,nx:-dy/d,ny:dx/d,l:len};
  });
}
function partial(path,f){
  if(f<=0)return [];
  if(f>=1)return path;
  const end=path.at(-1).l*f;
  let i=1;while(i<path.length-1 && path[i].l<end)i++;
  const a=path[i-1],b=path[i],t=(end-a.l)/(b.l-a.l||1);
  return [...path.slice(0,i),{x:mix(a.x,b.x,t),y:mix(a.y,b.y,t),nx:b.nx,ny:b.ny,l:end}];
}
function brush(g,pts,color,width,offset=0,weight=1){
  if(pts.length<2 || weight<=.001)return;
  const len=pts.at(-1).l;if(len<1)return;
  g.save();g.globalAlpha*=clamp(weight);
  const back=[];
  g.beginPath();
  for(const p of pts){
    const t=p.l/len;
    const pressure=Math.min(1,Math.sqrt(p.l/64),Math.sqrt((len-p.l)/32));
    const swing=.84+.2*sin(p.l*.029+.4)+.075*sin(p.l*.059);
    const thick=.5*width*pressure*swing;
    const off=offset*(1-.9*t*t*t)*Math.min(1,(len-p.l)/19);
    g.lineTo(p.x+p.nx*(off+thick),p.y+p.ny*(off+thick));
    back.push(p.x+p.nx*(off-thick),p.y+p.ny*(off-thick));
  }
  for(let i=back.length-2;i>=0;i-=2)g.lineTo(back[i],back[i+1]);
  g.closePath();g.fillStyle=color;g.fill();g.restore();
}
function buildCloud(){
  const strokes=[];
  function pen(cx,cy){
    return (segments,spiral,time,duration,ink,load,role)=>{
      const path=penPath(segments,spiral).map(p=>({...p,x:p.x+cx,y:p.y+cy}));
      strokes.push({path,time,duration,ink,load,role});
    };
  }
  // Keep the left scroll's characteristic brushwork. Each following pen starts
  // on an existing thread and continues to the right, including the far finial.
  const draw=pen(-318,-25);
  // Three streams travel different distances before arriving at the same scroll.
  draw([[-386,54],[-276,58,-292,-91,-179,-40],[-117,-12,-101,-55,0,-55]],
     [0,0,66,55,1.68,1],0,.58,6.9,50,'eye');
  draw([[-348,-75],[-247,-62,-301,26,-169,8],[-87,-3,-109,-43,0,-43]],
     [0,0,52,43,1.25,1],.038,.569,2.25,24,'hair');
  draw([[-317,111],[-201,75,-225,1,-154,-15],[-81,-31,-82,-69,-47,-59],
        [-19,-93,28,-82,45,-61],[95,-73,117,-42,115,-16],[163,-3,149,55,103,49],
        [88,75,49,75,34,49],[5,83,-39,56,-39,36],[-95,53,-91,-6,-53,-9]],
     null,.08,.65,4.65,38,'scallop');
  draw([[-353,-15],[-274,-88,-218,102,-99,72],[-60,63,-85,41,-28,33],
        [-1,29,15,52,53,38],[82,25,86,6,84,2]],
     null,.12,.524,2.5,28,'hair');
  draw([[-297,24],[-235,-17,-178,86,-108,86]],
     [-108,54,38,32,1.31,-1],.122,.471,4.8,44,'jade');
  draw([[-302,18],[-232,-42,-197,66,-151,48],[-126,39,-129,12,-98,16],
        [-71,1,-54,28,-55,43],[-34,51,-51,84,-65,84],[-89,117,-130,99,-143,88]],
     null,.178,.482,2.9,23,'jadeEdge');
  draw([[-135,-82],[-94,-109,-23,-96,31,-76],[57,-68,45,-25,83,-25]],
     [83,-5,24,20,1.34,1],.208,.479,3.55,35,'small');

  const cross=pen(0,0);
  cross([[-352,-12],[-398,36,-332,78,-267,73],[-202,69,-194,12,-100,53],
         [-42,79,4,73,61,57],[131,37,140,96,209,87],[263,79,273,43,341,52]],
    null,.361,.746,5.6,105,'bridge');
  cross([[-375,-43],[-298,-134,-227,-40,-149,-65],[-75,-88,-55,-45,21,-49],
         [98,-52,109,-118,188,-99],[264,-80,246,-39,307,-41]],
    null,.392,.681,4.2,112,'bridge');
  cross([[-314,5],[-191,-77,-159,55,-45,7],[51,-33,90,31,182,16],[224,7,251,-8,333,3]],
    null,.441,.606,2.7,118,'ribbon');
  cross([[-316,55],[-249,87,-212,54,-139,85],[-77,111,-66,84,-41,84]],
    [-41,65,26,19,1.23,-1],.466,.441,3.67,51,'smoke');
  cross([[-228,-61],[-141,-124,-107,-34,-18,-71],[44,-93,93,-51,170,-93]],
    [170,-70,32,23,1.4,1],.54,.554,3.44,51,'smoke');

  const right=pen(353,0);
  right([[-287,-56],[-243,-124,-142,-104,-101,-68],[-62,-34,-49,-53,0,-53]],
    [0,0,66,53,1.67,1],.723,.583,6.8,55,'eye');
  right([[-241,17],[-148,6,-142,-62,-85,-35],[-55,-19,-33,-41,0,-41]],
    [0,0,52,41,1.25,1],.798,.523,2.7,26,'hair');
  right([[-246,69],[-193,62,-139,103,-127,37],[-151,7,-115,-36,-80,-30],
         [-74,-57,-40,-71,-15,-63],[25,-102,73,-64,78,-42],[107,-53,130,-16,115,7],
         [123,51,84,68,60,45],[49,73,9,72,-5,43],[-61,67,-77,24,-45,11]],
    null,.768,.616,4.7,34,'scallop');
  right([[-204,60],[-157,80,-95,-29,-66,10],[-36,52,76,68,119,25],[142,11,160,-34,194,-19]],
    null,.824,.606,3,48,'hair');
  right([[-105,29],[-70,17,-119,-3,-88,-3]],[-88,15,24,18,1.32,1],.946,.338,3.4,30,'small');
  right([[-194,69],[-93,15,-101,112,20,74],[56,62,63,68,84,68]],
    [84,40,36,28,1.37,-1],.902,.464,4.6,47,'jade');
  right([[-57,80],[7,114,48,84,96,88],[169,85,138,18,183,14],[196,14,202,29,223,4]],
    null,1.021,.346,2.96,44,'jadeEdge');
  right([[74,-16],[110,19,132,-20,148,-26],[172,-39,185,8,209,-15]],
    null,1.115,.247,3.27,26,'tip');
  return strokes;
}


// Continuous 2D noise, shared by the wind and the frost patterns. It is
// sampled once in object space and never regenerated between frames.
function noiseSource(seed){
  const r=rand(seed),data=Float32Array.from({length:65536},()=>2*r()-1);
  const sample=(x,y)=>data[(x&255)+((y&255)<<8)];
  return (x,y)=>{
    const ix=Math.floor(x),iy=Math.floor(y),dx=x-ix,dy=y-iy;
    const f=dx*dx*(3-2*dx),g=dy*dy*(3-2*dy);
    return mix(mix(sample(ix,iy),sample(ix+1,iy),f),
               mix(sample(ix,iy+1),sample(ix+1,iy+1),f),g);
  };
}
const W=1104,H=368;
function fieldAt(top,fn){
  const values=new Float32Array(W*H);
  for(let j=0,k=0;j<H;j++){
    for(let i=0;i<W;i++,k++)values[k]=fn(i-552,j+top);
  }
  return values;
}
// Never sample scene colours. All release masks multiply the original alpha.
// A single transparent buffer can be sought to any time, including backwards.
function revealLayer(art,top){
  // Keep artwork at its original resolution through the hold-to-motion
  // boundary. Only the opacity map needs interpolation.
  const tile=texture(art.width,art.height),q=tile.getContext('2d');
  const matte=texture(W,H),layer=matte.getContext('2d'),mask=layer.createImageData(W,H);
  const bytes=mask.data;
  return (g,values,t,duration,enter=false,rim=0)=>{
    const inv=1/duration;
    for(let i=0,p=3;i<values.length;i++,p+=4){
      const f=(t-values[i])*inv;
      const a=f<=0?0:f>=1?1:f*f*(3-2*f);
      bytes[p]=255*(enter?a:1-a);
    }
    layer.putImageData(mask,0,0);
    q.globalCompositeOperation='copy';q.drawImage(matte,0,0,art.width,art.height);
    q.globalCompositeOperation='source-in';
    q.drawImage(art,0,0);q.globalCompositeOperation='source-over';
    g.drawImage(tile,-552,top,W,H);
    if(!rim)return;
    for(let i=0,p=3;i<values.length;i++,p+=4){
      const u=(t-values[i])*inv*1.72-.37;
      bytes[p]=(u<=0||u>=1)?0:rim*255*16*u*u*(1-u)*(1-u);
      bytes[p-3]=162;bytes[p-2]=222;bytes[p-1]=255;
    }
    layer.putImageData(mask,0,0);
    q.globalCompositeOperation='copy';q.drawImage(matte,0,0,art.width,art.height);
    q.globalCompositeOperation='destination-in';
    q.drawImage(art,0,0);
    q.globalCompositeOperation='source-over';g.drawImage(tile,-552,top,W,H);
  };
}
function windCloud(art){
  const drawCore=revealLayer(art,-197),noise=noiseSource(5307);
  // A sheared wind field makes the gaps curve with the gold hems. The large
  // rolls dissolve more slowly than the fine grains at their trailing ends.
  const field=fieldAt(-197,(x,y)=>{
    const stream=y+19*sin(x*.015+y*.019)+10*sin(x*.028-y*.023)+6*noise(x/63,y/24);
    const curl=noise(x/175,stream/28)*76+noise(x/83,stream/10)*45+
               noise(x/36,stream/4.8)*23+noise(x/22,stream/2.35)*12;
    const u=clamp((x+556+curl-32*y/109)/1124);
    return 3.752+1.066*(.7*u+.3*Math.sqrt(u));
  });
  // Separate filaments directly from the settled painting. Their edges
  // overlap softly. At the start of each release their velocity is zero.
  const r=rand(801),wisps=[],count=24,step=1.066/count;
  const bounds=Array.from({length:count+1},()=>[W,0]);
  for(let i=0;i<field.length;i++){
    const k=(field[i]-3.752)/step,x=i%W;
    for(let n=Math.max(0,Math.floor(k)-1);n<=Math.min(count,Math.floor(k)+2);n++){
      const b=bounds[n];if(x<b[0])b[0]=x;if(x>b[1])b[1]=x;
    }
  }
  for(let n=0;n<=count;n++){
    const start=3.752+n*step,[left,right]=bounds[n],w=right-left+1;
    if(w<1)continue;
    const silk=texture(w,H),q=silk.getContext('2d'),mask=q.createImageData(w,H);
    for(let j=0,k=3;j<H;j++)for(let i=0;i<w;i++,k+=4){
      const t=1-Math.abs(field[j*W+left+i]-start)/(1.88*step);
      mask.data[k]=255*(t>0?t*t*(3-2*t):0);
    }
    q.putImageData(mask,0,0);q.globalCompositeOperation='source-in';
    q.drawImage(art,-left,0,W,H);
    wisps.push({silk,x:left-552,w,start,life:.497+r()*.119,
                drift:160+84*r(),lift:14+42*r(),slope:(r()-.5)*.066});
  }
  const flecks=Array.from({length:98},()=>{
    const ix=Math.floor(90+918*r()),iy=Math.floor(126+r()*138);
    return {x:ix-552,y:iy-197,start:field[iy*W+ix]+.043+.064*r(),
            life:.32+r()*.189,dx:122+136*r(),dy:76*r()-48,size:.49+r()**2*1.48,phase:TAU*r()};
  });
  return (g,t)=>{
    if(t<3.752){plate(g,art,false);return}
    drawCore(g,field,t,.295);
    g.save();
    for(const a of wisps){
      const f=(t-a.start)/a.life;
      if(f<=0||f>=1)continue;
      const dx=a.drift*f*f,dy=-a.lift*f*f*(2-f);
      const opacity=ramp(.038,.347,f)*(1-ramp(.31,1,f));
      g.save();g.globalAlpha*=.486*opacity;
      g.translate(a.x+a.w*.5+dx,dy);g.transform(1+.34*f*f,a.slope*f*f,0,1-.36*f*f,0,0);
      g.drawImage(a.silk,-a.w*.5,-197);
      g.restore();
    }
    // A few grains catch the same moving light as the gold filigree.
    for(const a of flecks){
      const f=(t-a.start)/a.life;
      if(f<=0||f>=1)continue;
      const x=a.x+a.dx*f*f,y=a.y+a.dy*f*f+7*f*sin(f*4.2+a.phase);
      const w=a.size*sin(PI*f);
      g.save();g.globalAlpha*=.81*sin(f*PI);g.translate(x,y);
      g.rotate(.19*sin(f*5+a.phase));g.fillStyle='#fff6c3';
      g.beginPath();g.ellipse(0,0,w*(1+1.75*f),.74*w,0,0,TAU);g.fill();g.restore();
    }
    g.restore();
  };
}
function cloudPlayer(art){
  const paths=buildCloud(),sheet=texture(1536,512),ctx=sheet.getContext('2d');
  const release=windCloud(art);
  const pearl='#fffee9',light='#fff8ca';
  function wetStroke(g,pts,w){
    if(pts.length<2 || w<.05)return;
    g.beginPath();g.moveTo(pts[0].x,pts[0].y);
    for(let j=1;j<pts.length;j++)g.lineTo(pts[j].x,pts[j].y);
    g.strokeStyle='#fff';g.lineWidth=w;g.stroke();
  }
  return (g,t)=>{
    if(t>3.73){release(g,t);return}
    if(t>=1.815){plate(g,art,false);return}
    const visible=[];
    ctx.setTransform(1,0,0,1,0,0);ctx.clearRect(0,0,1536,512);
    ctx.setTransform(1536/1104,0,0,1536/1104,768,197*1536/1104);
    ctx.lineCap='round';ctx.lineJoin='round';
    for(const stroke of paths){
      const {path,time,duration,role,load}=stroke;
      const bridge=role==='bridge'||role==='ribbon'||role==='smoke';
      const phase=(t-time)/duration;
      if(phase<=0)continue;
      const pts=partial(path,mix(clamp(phase),out3(phase),.29));
      if(!pts.length)continue;
      const seat=time+duration;
      const strength=1-ramp(Math.min(1.33,seat+.081),Math.min(1.749,seat+.546),t);
      const coat=ramp(seat-.085,Math.min(1.603,seat+.444),t);
      const wet=t-(bridge ? .088 : .127);
      if(wet>time){
        const pct=clamp((wet-time)/duration);
        const path2=partial(path,pct);
        const spread=ramp(time+.12,seat+.126,t);
        const late=ramp(1.18,1.7,t);
        wetStroke(ctx,path2,load*(.04+spread*1.52)+325*late);
      }
      visible.push({...stroke,pts,strength,coat,bridge,phase});
    }
    ctx.save();ctx.globalCompositeOperation='source-in';plate(ctx,art,false);ctx.restore();
    g.save();
    // Cel-colour underpainting follows the nib with a short delay. The wash
    // is confined to the same stroke, even in an isolated transparent render.
    for(const a of visible){
      if(a.strength<=0)continue;
      const w=a.ink;
      g.save();
      const jade=a.role.startsWith('jade');
      const color=jade?'#8cbdb5':'#ffefcb';
      const pass=partial(a.pts,clamp(a.phase-.2));
      brush(g,pass,color,w*(a.bridge?6.6:4.6),w*1.25,a.strength*ramp(.18,.76,a.phase)*.92);
      if(a.role==='eye'||jade)brush(g,pass,'#fffcf1',w*2.4,-w*.73,a.strength);
      g.restore();
    }
    plate(g,sheet,false);
    for(const a of visible){
      const {pts,ink:w,strength:s,coat,role,phase}=a;
      if(s<=0)continue;
      g.save();
      const heavy=role==='eye'||role==='jade'||role==='scallop'||role==='bridge';
      // The same centreline and brush timing as v06, in warm white metal.
      const edge=gradient(g,-500,-55,490,34,['#c7944a','#eac474','#b9863f','#f6d891','#c99652']);
      const gold=gradient(g,-440,0,450,0,['#ffebae','#fffde7','#ffe19c','#fff8d8','#ffedb4']);
      brush(g,pts,light,w*3.1,0,.23*s);
      brush(g,pts,edge,w+1.6,0,.87*s);
      brush(g,pts,gold,w+.42,0,s);
      brush(g,pts,pearl,Math.max(.92,w*.63),-.13*w,s);
      if(heavy){
        brush(g,pts,'#edbd65',2.18,w*1.42,s*.89);
        brush(g,pts,'#fffef1',1.34,w*1.41,s);
        brush(g,pts,'#fff2bd',1.44,-w*1.63,s*.94);
      }
      if(coat>.001){
        const tipped=partial(pts,coat);
        brush(g,tipped,'#fffcdf',w*.81,.09*w,s);
        brush(g,tipped,'#fff',1.06,.15*w,s);
      }
      const h=pts.at(-1);
      if(phase<1.05&&w>4.1){
        const k=ramp(.06,.28,phase)*(1-ramp(.72,1.05,phase))*s;

        for(let i=1;i<=3;i++){
          const d=4+i*7;
          const x=h.x+h.ny*d+h.nx*(i%2?6:-9), y=h.y-h.nx*d+h.ny*(i%2?6:-9);
          g.globalAlpha=k;g.fillStyle=i===2?'#f9da8d':pearl;g.beginPath();
          g.arc(x,y,(4-i)*.68,0,TAU);g.fill();
        }
      }
      g.restore();
    }
    g.restore();
  };
}


// Frost emerges from a seed in the left crystal. Every new point has a
// fixed base. The advancing tips follow two branching frost veins.
const coldTime=x=>.182+.929*clamp((x+366)/756);
function coldVein(x,branch){
  const u=clamp((x+365)/755);
  const bend=sin(PI*u);
  return 5+6*sin(u*PI*3)+branch*(35+10*sin(15*u+branch))*bend;
}
function frostFields(){
  const n=noiseSource(7384);
  const saw=x=>Math.abs(2*(x-Math.floor(x)) - 1);
  // The long facets lead. The small facets flake off their sides.
  function crystal(x,y){
    const k=y+9*saw(x*.009+y*.013)+5*saw(x*.017-y*.028);
    return .103*saw(.0023*x+.021*k)+.046*saw(.0047*x-.061*k)+
      .027*saw(.014*x+.139*k)+n(x/16,y/3.9)*.008;
  }
  const birth=fieldAt(-174,(x,y)=>{
    const d=Math.min(Math.abs(y-coldVein(x,1)),Math.abs(y-coldVein(x,-1)));
    const dx=Math.max(-368-x,x-390,0);
    const edge=Math.min(Math.abs(y+15),d);
    return Math.min(1.526,coldTime(x)+.009+dx*.00124+
      .00118*d+.00037*edge+crystal(x,y)+.033*n(x/82,y/27));
  });
  const snow=fieldAt(-174,(x,y)=>{
    const u=clamp((x+526)/1052);
    const grain=.05*n(x/64,y/28)+.028*n(x/21,y/9)+.036*n(x/4,y/2)+.024*n(x/1.75,y/1.7);
    return 3.797+1.005*u+crystal(x*.84,-y)*.59+grain+.00042*y;
  });
  return {birth,snow};
}
function coldSpark(g,x,y,r,f){
  if(f<=.001)return;
  g.save();g.globalAlpha*=f;
  glow(g,x,y,r*3.5,r*2.25,'#73dfff',.58);
  g.translate(x,y);g.rotate(-.135);
  g.scale(1.45,.91);star(g,0,0,r,'#f4ffff',1);
  g.rotate(.92);star(g,0,0,r*.45,'#e3feff',.86);g.restore();
}
function crystalBud(g,stem,t){
  const [x,y,X,Y,width,born,life,seat]=stem;
  const f=inc(t,born,born+life),hold=1-ramp(born+life*.66,seat,t);
  if(!f||!hold)return;
  const angle=Math.atan2(Y-y,X-x);
  const r=Math.hypot(X-x,Y-y)*(.84*ramp(0,.88,f)+.16*f);
  const h=width*smooth(f),c=.53+.065*sin(x+y);
  g.save();g.translate(x,y);g.rotate(angle);
  g.globalAlpha*=hold*smooth(f*3.2);
  const a=[0,-h*.19],b=[r*c,-h*.51],p=[r,0],e=[r*(c+.062),h*.5],m=[.083*r,h*.257];
  const top=[.82*r,-h*.286],base=[.87*r,h*.241],cut=[r*(c-.178),-h*.041];
  const hull=[a,b,top,p,base,e,m];
  g.lineJoin='round';
  const grad=(colors)=>gradient(g,0,0,r||1,0,colors);
  face(g,hull,grad(['#428bb24a','#5aaeefab','#97e8f9eb','#ffffff']),'#b4efffeb',1.35);
  face(g,[m,e,base,cut],grad(['#afdafa','#345889bd','#75d2fb','#bad7f9']));
  face(g,[a,b,cut],grad(['#5695c196','#dfffef','#a0cffd']));
  face(g,[b,top,cut],grad(['#12669b','#95cde4','#4274b3','#dbf6ff']));
  face(g,[top,p,cut],'#e2fcffbd');
  face(g,[p,base,cut],'#64b0d687');
  face(g,[e,[r*.68,.061*h],base],'#dcddff99');
  face(g,[a,[r*.17,-.13*h],[.77*r,.12*h],[.36*r,.16*h]],'#ecffff51');
  face(g,[m,[.315*r,.012*h],a],'#7de6fe9e');
  line(g,[a,b,top,p],'#e9fbff',1.12);
  line(g,[m,cut,p],'#dbffffe6',1.35);line(g,[b,cut,e],'#c4f6ffc6',.87);
  // A narrow silver reflection slides up one facet just as the tip seats.
  g.save();shape(g,hull);g.clip();
  const u=(1.68*f-.32)*r;
  face(g,[[u-h*.55,-h],[u-h*.31,-h],[u+h*.38,h],[u-.08*h,h]],'#ffffff80');
  g.restore();
  coldSpark(g,r,0,Math.min(6.1,.17*h),.72*ramp(.19,.64,f)*(1-ramp(.73,1.06,f)));
  g.restore();
}
function stems(){
  const list=[];
  // End crystals finish precisely at the tips in the source silhouette.
  function cluster(x,y,roots,born){
    roots.forEach(([px,py,w,delay],k)=>{
      list.push([x+(k%3-1)*4,y+(k%2)*6,px,py,w,born+delay,.216+.035*(k%3),born+.56]);
    });
  }
  cluster(-337,13,[[-425,-51,25,.064],[-273,-54,27,.111],[-373,-108,43,.016],
      [-448,24,24,.122],[-312,-54,17,.097],[-388,-49,14,.03]],.012);
  cluster(332,19,[[422,-42,22,.046],[288,-61,18,.008],[399,-110,39,.073],
      [488,-5,21,.132],[323,-73,15,.141],[369,-65,16,.035]],1.081);
  // Short interleaved needles rise in waves from existing growth nodes.
  const r=rand(611);
  for(let i=0;i<12;i++){
    const x=-344+i*53+10*r(),d=i%2?1:-1;
    const y=coldVein(x,d)*.61,t=coldTime(x)+.051;
    const len=100+r()*51;
    list.push([x-45,y*.89,x+len,y+19*d+9*sin(i),16+11*r(),t,.157,t+.367]);
    if(i%3!==1)list.push([x-36,y*.88,x+len*.76,y+d*(29+r()*26),8+r()*8,t+.043,.149,t+.341]);
  }
  return list;
}

// Crystalline branching is timed along each parent, so twigs cannot float
// ahead of the freezing front. All branches are deterministic when scrubbing.
function frostFans(){
  const r=rand(57111),groups=[];
  function branch(list,x,y,a,long,w,birth,dur,depth){
    const dx=cos(a)*long,dy=sin(a)*long;
    list.push({x,y,dx,dy,w,birth,dur});
    if(!depth)return;
    const n=depth===2?7:3;
    for(let j=0;j<n;j++)for(const s of [-1,1]){
      const u=(j+1.36)/(n+1.71)+.051*r();
      const l=long*(.29+.192*r())*(1-u*.67);
      const theta=a+s*(.76+r()*.28);
      branch(list,x+u*dx,y+u*dy,theta,l,w*.622,birth+u*dur,dur*.53,depth-1);
    }
  }
  function add(x,y,a,l,t,d){
    const list=[];branch(list,x,y,a,l,2.1,t,d,2);
    groups.push({list,t,d});
  }
  for(let k=0;k<15;k++){
    const s=k%2===0?-1:1,x=-358+k*49+9*r(),y=coldVein(x,s);
    add(x,y,.06+s*(.28+.64*r()),56+61*r(),coldTime(x)+.035,.132+r()*.047);
  }
  for(const s of [-1,1]){
    const x=s*336,y=9,t=s<0?.13:1.126;
    for(let k=0;k<6;k++){
      add(x,y,(k*PI)/3+(r()-.5)*.18,54+r()*58,t+k*.018,.15);
    }
  }
  return groups;
}
function flashFreeze(g,groups,t){
  for(const {list,t:start,d} of groups){
    const alpha=ramp(start,start+.041,t)*(1-ramp(start+d*1.29,start+d*2.75,t))*(1-ramp(1.43,1.698,t));
    if(alpha<=0)continue;
    g.save();g.globalAlpha*=.846*alpha;
    g.lineCap='round';
    for(const v of list){
      const p=inc(t,v.birth,v.birth+v.dur);
      if(!p)continue;
      const x=v.x+v.dx*p,y=v.y+v.dy*p;
      if(v.w>1.5)line(g,[[v.x,v.y],[x,y]],'#57d6ff87',v.w*2.4);
      line(g,[[v.x,v.y],[x,y]],v.w>1.05?'#ecffff':'#a4dbf3e8',v.w);
    }
    g.restore();
  }
}
function iceVeins(g,t){
  const end=clamp((t-.166)/1.025);
  if(!end||t>1.595)return;
  g.save();g.lineJoin='round';
  for(const d of [-1,1]){
    const leading=clamp(end+(d<0?0:-.068)),pts=[];
    for(let i=0;i<=92;i++){
      const u=i/92,x=-366+756*u*leading;
      pts.push([x,coldVein(x,d)+2.12*sin(.162*x+d)+1.82*sin(.076*x+d)]);
    }
    const [x,y]=pts.at(-1);
    g.globalAlpha=ramp(.19,.31,t)*(1-ramp(1,1.296,t))*.69;
    line(g,pts,gradient(g,x-260,0,x,0,['#73cfff00','#5bdef66a','#cafbffac']),4.5);
    line(g,pts,gradient(g,x-290,0,x,0,['#aadfff00','#c7fdff','#ffffff']),1.55);
    glow(g,x,y,18,11,'#bcf4ff',.61);
  }
  g.restore();
}
function frostDust(snow){
  const r=rand(4168);
  const dust=Array.from({length:1290},(_,i)=>{
    const x=(r()-.5)*938,limit=Math.abs(x)>384?42:67;
    const y=6+(r()*2-1)*limit*(.8+.4*r());
    const birth=snow[Math.floor(y+174)*W+Math.floor(x+552)]-.003+.067*r();
    const l=.254+.19*r();
    return {i,x,y,birth,l,theta:r()*TAU,drift:78+r()*161,dy:78*r()-38,
            size:i%53===0?5+r()*5:.54+(r()**3)*2.6,pace:2.3+r()*4.8};
  });
  return (g,t)=>{
    g.save();
    for(const a of dust){
      const f=(t-a.birth)/a.l;
      if(f<=0||f>=1)continue;
      const x=a.x+a.drift*(.38*f+.62*f*f);
      const y=a.y+(a.dy+13*sin(a.theta+4*f))*f+21*f*f;
      const alpha=ramp(0,.18,f)*(1-ramp(.31,1,f)),w=a.size*(1-.52*f);
      g.globalAlpha=alpha;
      const ang=a.theta+f*a.pace;
      if(a.i%53===0){
        g.save();g.translate(x,y);g.rotate(ang*.46);g.scale(1,.92+.08*sin(ang));
        for(let j=0;j<6;j++){
          g.rotate(PI/3);
          line(g,[[0,0],[w,0]],'#d8fcff',1.16);
          line(g,[[.8*w,-.22*w],[.56*w,0],[.8*w,.22*w]],'#ace0ff',1);
        }
        g.restore();
      }else if(w>1.64){
        g.save();g.translate(x,y);g.rotate(ang);
        face(g,[[-1.42*w,0],[0,w*.76],[1.5*w,0],[0,-w*.72]],'#deffff');
        face(g,[[-1.42*w,0],[0,w*.76],[1.5*w,0]],'#73cfff');
        g.restore();
      }else{
        g.fillStyle=a.i%3===1?'#d9faff':'#86ccf6';g.beginPath();g.arc(x,y,w,0,TAU);g.fill();
      }
    }
    g.restore();
  };
}
function icePlayer(art){
  const fronts=frostFields(),paint=revealLayer(art,-174);
  const points=stems(),groups=frostFans(),drift=frostDust(fronts.snow);
  return (g,t)=>{
    if(t<1.713){
      paint(g,fronts.birth,t,.112,true,.78);
      for(const p of points)crystalBud(g,p,t);
      iceVeins(g,t);flashFreeze(g,groups,t);
      coldSpark(g,-336,13,17,ramp(.008,.125,t)*(1-ramp(.141,.366,t)));
      coldSpark(g,333,9,13,ramp(1.112,1.28,t)*(1-ramp(1.29,1.554,t)));
    }else if(t<3.77){
      plate(g,art,true);
    }else{
      paint(g,fronts.snow,t,.146,false,.665);drift(g,t);
    }
  };
}
function makeMotionPainter(atlas){
  const cloud=cloudPlayer(cell(atlas,false)),ice=icePlayer(cell(atlas,true));
  return function paint(g,scene,t,center=false){
    if(t<=0||t>=5.46)return;
    const cold=scene==='spring';
    g.save();
    if(!center)g.translate(1000,cold?718:956);
    if(cold)ice(g,t);else cloud(g,t);
    const label=t<2?4.12+.52*inc(t,1.42,1.84):6.56+.46*inc(t,3.60,3.96);
    if(t>1.42&&t<3.96)typeset(g,cold,label);
    g.restore();
  };
}
window.itemMotion={makePainter:makeMotionPainter,settings};
})();
