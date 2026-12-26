'use strict';
const path=require('node:path');
const {loadImage}=require('@napi-rs/canvas');
const {board,marks,role,chop,star,circle,stroke,wash,rng,linear,smooth}=require('../../v02/Motion/marks.cjs');
const {atmosphere}=require('../../v02/Motion/sky.cjs');
const {stage,save}=require('../../v02/Motion/render.cjs');
const {spawn}=require('node:child_process');
const {once}=require('node:events');
const {fps,gap,card,extra,credits}=require('./timing.cjs');
const {PI,cos,sin,abs,pow,max}=Math, tau=2*PI;
const root=path.join(__dirname,'..');

// Nine rays over a suspended bronze vessel, with matching cast handles.
function furnace(c){
  const leaf=linear(c,-49,-5,47,12,[[0,'#aa6436'],[.22,'#ffe6aa'],[.54,'#de9748'],[.78,'#fbe0a1'],[1,'#a8652c']]);
  circle(c,0,0,47,leaf,1.5,.22,tau-.22);
  circle(c,0,0,52,'#cb8a40ae',.94,1.06*PI,1.94*PI);
  star(c,0,-52,3.4,7.5,'#ffdb89');
  star(c,0,48,3.7,7,'#ffd991');
  for(let k=0;k<9;k++){
    const a=PI+k*PI/8, r= k===4?28:k%2===0?24:21;
    stroke(c,leaf,k%2===0?1.65:1.1,[17*cos(a),17*sin(a)-12,r*cos(a),r*sin(a)-12]);
  }
  wash(c,0,-12,33,33,'255,128,19',.6);
  circle(c,0,-12,12.5,linear(c,0,-24,0,0,[[0,'#fff8d1'],[.5,'#ffcf74'],[1,'#f3842b']]));
  const rand=rng(132);
  for(let j=0;j<220;j++){
    const a=rand()*tau, r=12*Math.sqrt(rand());
    circle(c,r*cos(a),r*sin(a)-12,rand()*.75,rand()<.45?'#d4622e49':'#fffbbc75');
  }
  for(const sign of [1,-1]){
    c.save();c.scale(sign,1);c.strokeStyle=leaf;
    c.beginPath(); c.moveTo(29,4);c.bezierCurveTo(31,22,19,30,0,30);
    c.lineWidth=2.4;c.stroke();
    c.beginPath(); c.moveTo(22,6);c.bezierCurveTo(22,20,14,25,0,25);
    c.lineWidth=1.3;c.stroke();
    stroke(c,leaf,2.05,[27,4,27,-4,36,-4,36,4,43,4]);
    stroke(c,leaf,1.45,[31,9,42,9,48,5,62,5]);
    stroke(c,leaf,1.25,[41,14,50,14,54,10,68,10]);
    stroke(c,leaf,2.15,[15,29,17,36,19,36,21,26]);
    stroke(c,leaf,1.25,[0,10,14,10,14,16,9,16,9,13]);
    stroke(c,leaf,1.25,[7,16,4,16]);
    c.restore();
  }
  stroke(c,leaf,2.4,[-36,4,36,4]);star(c,0,17,3.3,5.5,'#ffe9a9');
}

async function directorMark(){
  const name=await loadImage(path.join(root,'Artwork/KongXianglong.png'));
  const {g,canvas}=board(720,480,2);
  // Align the ink's optical centre with the names in the other cards.
  const scale=.287;
  g.drawImage(name,360-791*scale,244-536*scale,name.width*scale,name.height*scale);
  g.save();g.translate(360,95);furnace(g);g.restore();
  g.save();g.translate(360,384);role(g,'项目总监');g.restore();
  g.save();g.translate(578,287);chop(g,'孔');g.restore();
  return canvas;
}

// A gilded arc falls into the mist before reaching the caption.
function corona(c){
  const rand=rng(540);
  const cx=960,cy=587,r=432;
  const at=(a,k=0)=>[cx+sin(a)*(r+k),cy-cos(a)*(r+k)];
  wash(c,cx,cy-r,404,120,'250,139,38',.092);
  for (const sign of [-1,1]){
    for(let j=0;j<1160;j++){
      const a=j*.00187*sign,b=a+sign*.00193;
      const k=smooth(2.12,1.30,abs(a))*(.38+.56*pow(cos(4.5*a),10))*(.4+.6*rand());
      c.globalAlpha=k;
      stroke(c,'#ce8839',1.55,[...at(a),...at(b)]);
      c.globalAlpha=k*.56;
      stroke(c,'#b97b42',.9,[...at(a,-9),...at(b,-9)]);
      c.globalAlpha=k*.33;
      stroke(c,'#b98048',.9,[...at(a,21),...at(b,21)]);
      if(j%15===0)stroke(c,'#e8ad63',.91,[...at(a,5),...at(a,11)]);
    }
    for(let j=0;j<4200;j++){
      const a=rand()*2.19*sign,k=(rand()-.51)*250*rand()**3;
      c.globalAlpha=smooth(2.1,1.27,abs(a))*rand()**3*.82;
      circle(c,...at(a,k),.34+rand()**5*1.05,'#e4a54e');
    }
    for(let j=sign===1?0:1;j<3;j++){
      const a=j*sign*tau/9;
      c.globalAlpha=j===2?.55:.89;
      stroke(c,'#b67837',1.14,[...at(a,-20),...at(a,30)]);
      c.save();c.translate(...at(a));c.rotate(a);
      wash(c,0,0,25,45,'255,131,22',.5);
      star(c,0,0,j?4:6,j?10:16,'#ffdc87');circle(c,0,0,1.9,'#fff2cf');c.restore();
    }
  }
  c.globalAlpha=1;
}

// Trace the contours as bundles of fine gold threads, with a taper at both ends.
function silk(c,rand,curve,density=1){
  const p=[];
  let [x,y]=curve;
  for(let j=2;j<curve.length;j+=6){
    const [a,b,d,e,f,h]=curve.slice(j,j+6);
    const n=Math.ceil(14+Math.hypot(a-x,b-y,d-a,e-b,f-d,h-e)/3.5);
    for(let i=0;i<n;i++){
      const t=i/n,v=1-t;
      p.push([x*v**3+3*t*v*v*a+3*t*t*v*d+t**3*f,y*v**3+3*t*v*v*b+3*t*t*v*e+t**3*h]);
    }
    x=f;y=h;
  }
  const count=p.length;
  for(const z of [0,2.8,6.4,11,17,24]){
    let last;
    for(let i=1;i<count-1;i++){
      const u=i/count,k=pow(sin(u*PI),.48),dx=p[i+1][0]-p[i-1][0],dy=p[i+1][1]-p[i-1][1];
      const d=(z*k*(.68+.32*cos(11*u))+.52*rand())/max(1e-6,Math.hypot(dx,dy));
      const pos=[p[i][0]-dy*d,p[i][1]+dx*d];
      const alpha=density*k*(.26+.63*rand())*(.45+.43*cos(19*u+1.5*u*z));
      if(last){
        c.globalAlpha=alpha*(z===0?.87:.47)/(1+z/10);
        stroke(c,'#dea65b',z===0?1.75:1.12,[...last,...pos]);
        if(rand()<.31){
          c.globalAlpha=alpha*.8;
          circle(c,pos[0]+(rand()-.5)*18,pos[1]+(rand()-.5)*18,.54+rand()*.79,'#ffca6d');
        }
      }
      last=pos;
    }
  }
  c.globalAlpha=1;
}
function vapour(c,x,y,s,flip,rot,alpha){
  c.save();c.translate(x,y);c.rotate(rot);c.scale(s*flip,s);
  const rand=rng(4398);
  wash(c,170,8,328,80,'255,154,55',.05*alpha);
  const trace=(path,k=1)=>silk(c,rand,path,alpha*k);
  trace([-322,104, -149,92,-30,57,45,13,98,-18,125,-61,109,-91,88,-132,16,-105,25,-62,32,-32,83,-41,76,-65,73,-79,50,-80,50,-66]);
  trace([-286,145,-104,116,79,48,122,-19,147,-67,231,-79,248,-37,261,-6,214,17,199,-9,188,-31,225,-38,219,-20]);
  trace([32,101,137,61,170,3,269,-8,374,-17,367,38,323,42,291,44,285,12,309,14,319,14,321,22,314,25]);
  trace([397,39,354,76,260,77,205,105,118,147,65,143,31,166],.8);
  trace([22,-112,-22,-137,-57,-111,-66,-81,-72,-53,-37,-38,-24,-59,-8,-81,-41,-90,-41,-70],.68);
  trace([-298,54,-204,53,-117,15,-79,-26,-18,-91,-27,39,32,1],.79);
  trace([261,-81,286,-107,315,-75,303,-62,292,-49,273,-62,285,-72],.63);
  c.restore();
}
function sky(){
  const {canvas,g}=board(1920,1080);
  atmosphere(g,false);corona(g);
  vapour(g,264,607,1.17,1,-.09,.93);
  vapour(g,315,389,.51,1,.025,.62);
  vapour(g,1570,487,.99,-1,.022,.98);
  vapour(g,1593,708,.75,-1,.04,.69);
  const shade=g.createLinearGradient(0,0,1920,0);
  for(const [t,col] of [[0,'#000'],[.124,'#0000'],[.876,'#0000'],[1,'#000']])shade.addColorStop(t,col);
  g.fillStyle=shade;g.fillRect(0,0,1920,1080);
  return canvas;
}
function illuminate(c,t){
  for(const d of [-1,1]){
    const a=d*(.095+t*.412),x=960+432*sin(a),y=587-432*cos(a);
    wash(c,x,y,75,76,'237,134,28',.21);
    star(c,x,y,3.9,5.6,'#d9a457');
  }
  wash(c,350+47*t,621-23*t,184,84,'239,134,37',.065);
  wash(c,1400+33*t,493+12*t,191,91,'254,164,61',.067);
}
// Keep the entrance and the cinder departure at their original speed. The
// lettering is at full opacity between 1.35 and 2.50 s. Stretch that interval
// with continuous velocity, so dust and the tiny corona lights never freeze.
async function encode(stages){
  const work=process.env.SUNFORGE_WORK;
  if(!work)throw new Error('Set SUNFORGE_WORK to a scratch directory');
  require('node:fs').mkdirSync(work,{recursive:true});
  const {g}=board(1920,1080);
  const encoder=spawn(process.env.SUNFORGE_FFMPEG||'ffmpeg',[
    '-v','error','-y','-f','rawvideo','-pixel_format','rgba','-s','1920x1080','-framerate',String(fps),'-i','pipe:0',
    '-vf','scale=out_color_matrix=bt709:out_range=tv:flags=accurate_rnd+full_chroma_int,format=yuv420p',
    '-c:v','libx264','-crf','11','-preset','fast','-threads','8','-g',String(fps),'-an','-colorspace','bt709',
    '-color_primaries','bt709','-color_trc','bt709','-movflags','+faststart',path.join(work,'credits.mp4')
  ],{windowsHide:true,stdio:['pipe','ignore','inherit']});
  const done=once(encoder,'close');
  const slot=card+gap, hold=extra/fps;
  for(let f=0;f<credits;f++){
    g.fillStyle='#000';g.fillRect(0,0,1920,1080);
    const j=Math.floor(f/slot),local=f%slot;
    if(j<stages.length && local<card){
      const t=(local+.5)/fps;
      stages[j](g,t-hold*smooth(1.35,2.5+hold,t));
    }
    const bytes=g.getImageData(0,0,1920,1080).data;
    if(!encoder.stdin.write(Buffer.from(bytes.buffer,bytes.byteOffset,bytes.byteLength)))await once(encoder.stdin,'drain');
  }
  encoder.stdin.end();
  if((await done)[0])throw new Error('Credits encode failed');
}
async function main(){
  const [dev,art]=await marks(), director=await directorMark();
  const directorScene=stage(director,0,{sky:sky(),sunX:0,sunY:-12,illuminate});
  const still=board(1920,1080);
  still.g.fillStyle='#000';still.g.fillRect(0,0,1920,1080);
  directorScene(still.g,1.73);
  save(still.canvas,path.join(root,'Director.png'));
  save(director,path.join(root,'Artwork/Director-Mark.png'));
  if(!process.argv.includes('stills'))await encode([stage(dev,0),stage(art,1),directorScene]);
}
main().catch(e=>{console.error(e);process.exit(1)});
