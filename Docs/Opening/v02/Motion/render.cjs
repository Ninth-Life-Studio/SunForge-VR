'use strict';
// node render.cjs [stills]   60 fps, 3.5s per person, 0.3s gap and 0.5s tail.
const fs=require('node:fs'),path=require('node:path'),{spawn}=require('node:child_process'),{once}=require('node:events');
const {board,marks,rng,clamp,smooth,circle,star,wash}=require('./marks.cjs');
const backdrop=require('./sky.cjs');
const {sin,cos,abs,hypot,atan2,PI,pow,exp,min,max}=Math;
const work=process.env.SUNFORGE_WORK, dir=path.resolve(__dirname,'..');
const names=['Development','Art'];
const W=1920,H=1080,tw=720,th=480,ox=600,oy=300;
const frame=board(W,H);
const bell=x=>1/(1+x*x)**2;
function material(mark,art,sunX=art?12:0,sunY=art?-16:0){
  const panel=board(tw,th), fog=board(tw,th);
  const rand=rng(824), flakes=[],points=[];
  panel.g.drawImage(mark,0,0,tw,th);
  const paint=panel.g.getImageData(0,0,tw,th), data=paint.data;
  for(let i=0;i<data.length;i+=4){
    const a=data[i+3];
    if(a<1)continue;
    const x=i/4%tw, y=Math.floor(i/4/tw), X=x-360, Y=y-95;
    let dt=.032*sin(x*.039+y*.081)+.018*sin(x*.199-y*.132)+rand()*.014;
    let start,stop;
    const crest=y<163,role=y>331,seal=x>=558&&y>=265&&y<=308;
    if(crest){
      // The centre catches first and the rim closes like a rising sun.
      const u=art?clamp((X+66)/132):abs(atan2(X,-Y))/PI;
      start=hypot(X,Y-(art?0:sunY))<12?.01:.06+.55*u;
      stop=2.73+.32*clamp((X+72)/144);
    } else if(role) {
      start=.53+.24*abs(X)/217;
      stop=2.68+.30*(X+207)/414;
    } else if(seal) {
      start=.89+.22*dt;stop=3.13+.18*dt;
    } else {
      const u=clamp((X+211+(y-242)*.26)/420);
      start=.17+.65*u+dt;
      stop=2.66+.47*u+dt*.74;
      if(rand()<.071&&a>75) {
        // Flakes only leave where the brush actually deposited pigment.
        flakes.push({x:x+ox,y:y+oy,start:stop+.03+rand()*.03,life:.16+rand()*.32,vx:40+rand()*174,
           vy:12+rand()*102,size:.43+rand()**3*1.13,spin:3+rand()*6,s:rand()*5,col:rand()});
      }
    }
    points.push({i,x,y,a,start,stop,r:data[i],g:data[i+1],b:data[i+2],seal,crest,role,shine:rand()});
  }
  panel.g.clearRect(0,0,tw,th);
  // A very low halo sits behind the legible, unblurred mark.
  fog.g.shadowColor='rgba(247,129,31,.68)';fog.g.shadowBlur=21;
  fog.g.drawImage(mark,0,0,tw,th);
  return (c,t)=>{
    c.save();
    const rest=smooth(.86,1.33,t)*smooth(2.94,2.59,t);
    if(rest>0){c.globalAlpha=rest*.35;c.drawImage(fog.canvas,ox,oy);c.globalAlpha=1}
    for(const p of points){
      const {i,a,start,stop,r,g,b,seal,crest,role}=p;
      const age=t-start,left=stop-t;
      const ink=smooth(crest?-.051:-.01,seal?.135:role?.265:.155,age)*smooth(-.203,.024,left);
      if(ink<=0){data[i+3]=0;continue}
      let hot=seal?0:(.84*bell((age-.094)/.095)+.63*bell((left+.055)/.085))*(.37+p.shine);
      let warm=seal?0:smooth(.245,.019,age)+smooth(.114,-.12,left);
      data[i]=r+hot*88;
      data[i+1]=g*(1-warm*.48)+hot*76;
      data[i+2]=b*(1-warm*.81)+hot*36;
      data[i+3]=a*ink;
    }
    panel.g.putImageData(paint,0,0);
    c.drawImage(panel.canvas,ox,oy);
    c.globalCompositeOperation='lighter';
    const on=smooth(0,.28,t)*smooth(3.26,2.67,t);
    wash(c,960+sunX,395+sunY,98,85,'255,123,18',on*(.112+.08*bell((t-.49)/.39)));
    if(t<1.15){
      const k=smooth(.14,.39,t)*smooth(1.09,.79,t);
      wash(c,751+420*clamp((t-.23)/.65),541,110,93,'243,134,36',k*.21);
    }
    for(const f of flakes){
      const age=t-f.start;
      if(age<0||age>f.life)continue;
      const u=age/f.life,phase=f.s+f.spin*age;
      const x=f.x+age*(f.vx+age*71+22*sin(phase)),y=f.y-age*(f.vy+age*41+18*cos(phase));
      const a=smooth(0,.14,u)*smooth(1,.12,u)*smooth(3.50,3.22,t);
      c.globalAlpha=a*.87;
      const r=f.size*(1-.5*u);
      circle(c,x,y,r,f.col>.65?'#ffe3ac':f.col>.19?'#ffb053':'#ef7121');
      if(f.size>1.17)wash(c,x,y,5.5*r,5.5*r,'245,112,18',.45);
    }
    c.restore();
  };
}
function stage(mark,art,theme){
  const sky=theme?.sky || backdrop(art), letter=material(mark,art,theme?.sunX,theme?.sunY);
  const rand=rng(48932+art);
  const air=Array.from({length:359},()=>{
    const x=110+rand()*1670;
    const y=art?632+rand()*276-abs(x-960)*.18:530+((rand()-.5)*769)-.3*(x-960);
    return {x,y,vx:4+rand()*22,vy:3+rand()*28,r:.55+rand()**4*1.66,phase:rand()*6.28,frequency:1.4+rand()*2.6};
  });
  return (c,t)=>{
    c.save();
    const on=smooth(0,.95,t)*smooth(3.5,2.55,t);
    c.globalAlpha=on;c.drawImage(sky,0,0);
    c.globalCompositeOperation='lighter';
    if(theme?.illuminate){
      theme.illuminate(c,t);
    }else if(!art){
      for(const th of [.28+t*.055,3.46+t*.042]){
        const b=-.361, x=960+941*cos(th)*cos(b)-241*sin(th)*sin(b),y=541+941*cos(th)*sin(b)+241*sin(th)*cos(b);
        wash(c,x,y,60,55,'248,142,32',.34);star(c,x,y,4,6,'#d7ab71');
      }
    }else{
      wash(c,415+t*13,608,302,134,'248,157,66',.053);
      wash(c,1463+t*13,539,220,180,'248,158,51',.08);
    }
    for(const f of air){
      const phase=f.frequency*t+f.phase, k=.5+.5*sin(phase);
      const x=f.x+t*f.vx+3*sin(phase), y=f.y-t*f.vy+2*cos(phase);
      c.globalAlpha=on*(.062+.55*k*k)*smooth(192,396,hypot(x-960,y-540));
      const r=f.r*(.55+.52*k);
      circle(c,x,y,r,'#da9e53');
      if(f.r>1.37)wash(c,x,y,5*r,5*r,'242,113,35',.44);
    }
    c.restore();letter(c,t);
  };
}
function reset(){frame.g.fillStyle='#000';frame.g.fillRect(0,0,W,H)}
function save(canvas,file){fs.writeFileSync(file,canvas.toBuffer('image/png'))}
async function main(){
  const m=await marks(), stages=m.map((mark,art)=>stage(mark,art));
  for(const [i,scene] of stages.entries()){
    const key=names[i];reset();scene(frame.g,1.73);
    save(frame.canvas,path.join(dir,key+'.png'));
    save(m[i],path.join(dir,'Artwork',key+'-Mark.png'));
  }
  if(process.argv.includes('stills'))return;
  await encode(stages);
}
async function encode(stages){
  if(!work)throw new Error('Set SUNFORGE_WORK to a scratch directory');
  fs.mkdirSync(work,{recursive:true});
  const encoder=spawn(process.env.SUNFORGE_FFMPEG||'ffmpeg',[
    '-v','error','-y','-f','rawvideo','-pixel_format','rgba','-s','1920x1080','-framerate','60','-i','pipe:0',
    '-vf','scale=out_color_matrix=bt709:out_range=tv:flags=accurate_rnd+full_chroma_int,format=yuv420p',
    '-c:v','libx264','-crf','11','-preset','fast','-threads','8','-g','60','-an','-colorspace','bt709',
    '-color_primaries','bt709','-color_trc','bt709','-movflags','+faststart',path.join(work,'credits.mp4')
  ],{windowsHide:true,stdio:['pipe','ignore','inherit']});
  const done=once(encoder,'close');
  const slot=228, visible=210, tail=30;
  const total=(stages.length-1)*slot+visible+tail;
  for(let f=0;f<total;f++){
    reset();
    const j=Math.floor(f/slot),local=f%slot;
    if(j<stages.length && local<visible)stages[j](frame.g,(local+.5)/60);
    let bytes=frame.g.getImageData(0,0,W,H).data;
    if(!encoder.stdin.write(Buffer.from(bytes.buffer,bytes.byteOffset,bytes.byteLength)))await once(encoder.stdin,'drain');
  }
  encoder.stdin.end();
  if((await done)[0])throw new Error('Credits encode failed');
}
module.exports={stage,encode,save};
if(require.main===module)main().catch(e=>{console.error(e);process.exit(1)});
