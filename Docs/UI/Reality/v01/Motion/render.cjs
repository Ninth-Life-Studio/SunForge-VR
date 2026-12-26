// node Motion/render.cjs <output folder> [soft|even] [frames|video]
const {createCanvas,loadImage}=require('@napi-rs/canvas');
const fs=require('node:fs'),path=require('node:path'),{spawn}=require('node:child_process'),{once}=require('node:events');
require('./type.js');require('./reality.js');
const out=path.resolve(process.argv[2]),kind=process.argv[3]||'soft',mode=process.argv[4]||'video';
const W=1920,H=1080,fps=60;
(async()=>{
  fs.mkdirSync(out,{recursive:true});
  const [room,plate]=await Promise.all([loadImage(path.join(__dirname,'../Room.png')),loadImage(sunForgeLocation)]);
  const scene=makeSunForgeScene(createCanvas,room,plate);
  const frame=createCanvas(W,H),g=frame.getContext('2d');
  const still=createCanvas(1280,720),ctx=still.getContext('2d');
  ctx.imageSmoothingQuality='high';
  if(mode==='frames'){
    const board=createCanvas(1440,1080),b=board.getContext('2d');
    b.imageSmoothingQuality='high';
    const stamps=[.5,1.2,2,3.28,3.58,4.74,5.69,5.94,6.16,6.40,6.63,6.91];
    for(let i=0;i<stamps.length;i++){
      scene.draw(g,stamps[i],kind);
      if(i<3)b.drawImage(frame,(i%3)*480,0,480,270);
      else b.drawImage(frame,560,225,800,450,(i%3)*480,Math.floor(i/3)*270,480,270);
      ctx.drawImage(frame,0,0,1280,720);
      const name=i===5?'Still':i===7?'Embers':'Frame'+i;
      fs.writeFileSync(path.join(out,name+'.jpg'),still.toBuffer('image/jpeg',95));
    }
    fs.writeFileSync(path.join(out,'Review.jpg'),board.toBuffer('image/jpeg',95));
    return;
  }
  const ff=spawn(process.env.SUNFORGE_FFMPEG||'ffmpeg',[
    '-hide_banner','-v','error','-y','-f','rawvideo','-pix_fmt','rgba','-s','1920x1080','-framerate',String(fps),'-i','pipe:0',
    '-vf','scale=out_color_matrix=bt709,format=yuv420p','-colorspace','bt709','-c:v','libx264','-preset','fast','-crf','15',
    '-threads','8','-an','-movflags','+faststart',path.join(out,kind+'.mp4')
  ],{windowsHide:true,stdio:['pipe','ignore','inherit']});
  const finished=once(ff,'close');
  for(let i=0;i<8.5*fps;i++){
    const time=i/fps;
    scene.draw(g,time,kind);
    if(!ff.stdin.write(frame.data()))await once(ff.stdin,'drain');
  }
  ff.stdin.end();
  const [code]=await finished;
  if(code!==0)throw Error("Video export failed: "+code);
})().catch(e=>{console.error(e);process.exit(1)});

