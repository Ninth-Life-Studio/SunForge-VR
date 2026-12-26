'use strict';
const {board,rng,clamp,smooth,star,stroke,circle,wash}=require('./marks.cjs');
const {sin,cos,PI,pow,exp,sqrt,abs,floor,min,max,hypot}=Math;
const tau=2*PI, W=1920,H=1080;
const random=rng(42949),field=Float32Array.from({length:65536},()=>random()-.5);
function noise(x,y){
  const i=floor(x), j=floor(y);
  let u=x-i,v=y-j; u=u*u*(3-2*u);v=v*v*(3-2*v);
  const a=i&255,b=(i+1)&255,k=(j&255)*256,l=((j+1)&255)*256;
  return ((1-u)*field[k+a]+u*field[k+b])*(1-v)+((1-u)*field[l+a]+u*field[l+b])*v;
}
function fbm(x,y){
  return noise(x,y)*.55+noise(x*2.23+7,y*2.07+87)*.28+noise(x*5,y*4.84)*.14+noise(x*11,y*12)*.07+noise(x*28,y*25)*.04;
}
function atmosphere(c,art) {
  const rand=rng(121);
  const data=c.createImageData(W,H), pixels=data.data;
  for(let y=0;y<H;y++)for(let x=0;x<W;x++){
    let u=x/W, v=y/H;
    const i=4*(y*W+x),dx=u-.5,dy=v-.5;
    const n=fbm(u*5+21,v*4+5),w=fbm(u*8+14+2*n,v*8+3*n);
    const grain=(rand()-.5)*2.3, k=fbm(15*u+3*w,26*v+3*n+36);
    const l=art?.21*dx*dx-.16*dx+.14:-.48*dx;
    const cloud=clamp(.48+.93*w+.53*n+.42*k+.16*fbm(u*137,v*89));
    const band=exp(-(((v-.5-l-.14*n)*4.75)**2));
    const vignette=smooth(1.17,.46,hypot(dx*1.67,dy*1.89))*(.28+.72*smooth(.09,.31,hypot(dx,.58*dy)));
    let a=vignette*((art?144:109)*band*cloud**2.36+11*cloud+grain);
    const center=exp(-((dx*5)**2+(dy*3.5)**2));
    let b=clamp(band*.45+w+.34)*2.5;
    pixels[i]=.8+a+4*center;
    pixels[i+1]=.55+a*(art?.709:.627)+2*center;
    pixels[i+2]=.52+a*(art?.415:.34)+b*.42;
    pixels[i+3]=255;
  }
  c.putImageData(data,0,0);
}
// Traces of a celestial globe. The letters retain an undisturbed black field.
function observatory(c) {
  const rand=rng(8881),cx=960,cy=541;
  const opacity=(x,y)=>smooth(1100,620,hypot(x-cx,(y-cy)*1.6))*smooth(285,522,hypot(x-cx,(y-cy)*1.15));
  function ellipse(a,b,beta,t){
    return [cx+a*cos(t)*cos(beta)-b*sin(t)*sin(beta),cy+a*cos(t)*sin(beta)+b*sin(t)*cos(beta)];
  }
  for(const [r,q,h,amt,width] of [[941,241,-.361,.54,1.55],[942,250,-.361,.22,.82],[961,279,-.361,.12,.8],[887,329,-.361,.25,.72],[628,628,0,.33,.92],[639,639,0,.19,.84],[708,708,0,.11,1.3],[619,619,0,.12,.8],[825,172,-.496,.3,.84],[1266,381,.265,.19,.92],[1422,404,.265,.13,.9]]){
    let p=ellipse(r,q,h,0);
    for(let j=1;j<=1500;j++){
      let t=tau*j/1500,n=ellipse(r,q,h,t);
      let k=amt*opacity(...n)*(.64+.39*cos(5*t)+rand()*.4);
      if(k>.01) {
        c.globalAlpha=clamp(k);
        stroke(c,'#b17e41',width,[...p,...n]);
        if((j%3===0&&q===241)||(j%2===0&&r===639)){
          const delta=j%30===0?18:j%6===0?10:5;
          let a=ellipse(r+delta,q+delta,h,t);
          stroke(c,'#d19c53',.96,[...n,...a]);
        }
      }
      p=n;
    }
  }
  for (let i=0;i<6600;i++){
    const t=rand()*tau;let x,y;
    if(i<4150){
      const z=(rand()-.5)*rand()**3*142;
      [x,y]=ellipse(941+z,241+z,-.361,t);
    }else{x=rand()*1920;y=rand()*1080}
    c.globalAlpha=clamp(opacity(x,y)*(.08+rand()**3*.68));
    if(c.globalAlpha>.01)circle(c,x,y,.38+1.14*rand()**5,'#e2ac61');
  }
  c.globalAlpha=1;
  const groups=[
    [[201,507],[304,458],[364,474],[414,417],[477,428],[460,488],[364,474]],
    [[1413,590],[1488,623],[1528,592],[1595,618],[1643,562],[1704,574]],
    [[1191,207],[1267,183],[1292,216],[1383,175]],
    [[458,871],[501,824],[578,865],[651,820]]
  ];
  for(const group of groups){
    c.globalAlpha=.2;stroke(c,'#c1935e',1.1,group.flat());
    for(const [x,y] of group) {
      const r=1.6+rand()**3*2.3;
      c.globalAlpha=.76*opacity(x,y);
      wash(c,x,y,r*7,r*7,'250,125,30',.47);
      circle(c,x,y,r,'#eaba75');
      if(r>3)circle(c,x,y,r+4.5,'#d09b50',.92);
    }
  }
  c.globalAlpha=1;
  for(const [x,y] of [[399,813],[1496,246],[374,773],[1562,179]]){
    wash(c,x,y,65,65,'231,115,28',.35);
    star(c,x,y,5.7,8.1,'#f1bc70');circle(c,x,y,2.1,'#fff2ca');
  }
}
function landscape(c){
  const rand=rng(325);
  // Broken ridges, mineral flecks and parallel dry-brush marks on the lit slope.
  const d=c.getImageData(0,0,W,H),p=d.data;
  const sides=[
    [[0,452],[96,490],[190,462],[329,549],[389,511],[442,563],[520,556],[632,661],[823,705],[1048,746],[1226,683],[1300,675],[1470,541],[1592,501],[1650,457],[1701,492],[1854,397],[1920,410]],
    [[0,495],[142,590],[251,512],[307,576],[404,625],[461,573],[540,650],[591,640],[747,734],[928,760],[1177,720],[1250,676],[1280,691],[1373,629],[1492,480],[1560,551],[1584,533],[1630,605],[1790,456],[1920,469]],
    [[0,441],[73,499],[173,535],[235,629],[264,618],[352,660],[391,687],[476,648],[601,723],[709,716],[760,764],[971,810],[1279,760],[1365,701],[1410,669],[1464,675],[1523,581],[1559,612],[1610,579],[1704,486],[1781,554],[1875,427],[1920,461]],
    [[0,532],[149,640],[232,651],[338,752],[475,755],[543,786],[722,824],[833,873],[1024,858],[1265,781],[1371,798],[1465,756],[1567,758],[1692,646],[1830,663],[1920,555]]
  ];
  sides.forEach((pts,k)=>{
    let m=1;
    for(let x=0;x<W;x++){
      while(x>pts[m][0])m++;
      const [l,yl]=pts[m-1],[r,yr]=pts[m],t=(x-l)/(r-l),z=28*k+93;
      const peak=(1-t)*yl+t*yr;
      const fade=smooth(0,240,min(x,W-x))*smooth(948,700,peak)*(.14+.86*smooth(190,520,abs(x-960)));
      const bot=peak+fbm(x/69,z)*58+fbm(x/14,z)*12+fbm(x/3,17+z)*5;
      const rim=pow(clamp(.48+fbm(x/85,z+31)*1.9),1.9);
      const lit=clamp(.62+.49*(yr-yl)/(r-l)*(x<980?1:-1));
      const gain=[.35,.97,.84,.51][k]*fade;
      for(let y=max(0,floor(bot)-55);y<min(bot+370,H);y++){
        const u=y-bot,id=4*(y*W+x);
        const v=fbm((x+u*(x<960?-.46:.61)+12*noise(x/22,y/29))/14,y/75+k*14);
        const g=rand(),below=u>0;
        const lost=below?smooth(0,162,u):0;
        const shade=below?(1-.86*fade*(1-lost)):1;
        const paint=below?clamp(.24+v+noise(x/3.5,z+.022*y)*.35+g*.35)*(1-lost)*(12+89*lit*rim):15*smooth(-55,3,u);
        const lining=(22+145*rim+63*lit)*(exp(-abs(u)*1.25)+.093*exp(-abs(u)*.13));
        const fire=g>.958&&rand()<exp(-abs(u)*.095)?rand()*130:0;
        const a=gain*(paint+lining+fire);
        p[id]=p[id]*shade+a;p[id+1]=p[id+1]*shade+.716*a;p[id+2]=p[id+2]*shade+.414*a;
      }
    }
  });
  c.putImageData(d,0,0);
  for(let i=0;i<600;i++){
    const x=rand()*1700+110,y=760+(rand()-.5)*185-abs(x-960)*.11;
    let k=rand()**3*.19*smooth(0,420,min(x,W-x));c.globalAlpha=k;
    stroke(c,'#ecc284',.65+rand()**2*.7,[x,y,x+rand()**4*161,y-.1]);
  }
  c.globalAlpha=1;
  // A distant flock above the mist. Small enough to leave the name dominant.
  for(const [x,y,size,a] of [[1278,481,.64,-.12],[1327,428,1,-.31],[1361,447,.91,.28],[1418,384,.65,-.13],[1451,400,.43,-.23],[1404,420,.51,.06]]){
    c.save(); c.translate(x,y);c.rotate(a);c.scale(size,size);
    c.fillStyle='rgba(239,188,102,.56)';
    c.beginPath();c.moveTo(-16,-5);c.quadraticCurveTo(-8,-6,0,0);
    c.quadraticCurveTo(5,-10,14,-11);c.quadraticCurveTo(5,-6,1,4);
    c.quadraticCurveTo(-5,-3,-16,-5);c.fill();c.restore();
  }
}
module.exports=function backdrop(art){
  let {canvas,g}=board(W,H);atmosphere(g,art);if(art)landscape(g);else observatory(g);
  return canvas;
};
module.exports.atmosphere=atmosphere;
