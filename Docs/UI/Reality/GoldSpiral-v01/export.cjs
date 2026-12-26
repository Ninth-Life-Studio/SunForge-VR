// node export.cjs A [room]  or  node export.cjs B [room]
// Requires @napi-rs/canvas and ffmpeg on PATH (or set SUNFORGE_FFMPEG).
'use strict';
const fs=require('node:fs'),path=require('node:path');
const {spawn}=require('node:child_process'),{once}=require('node:events');
const {createCanvas,loadImage}=require('@napi-rs/canvas');
require('./paths.js');require('./draw.js');
const id=process.argv[2]==='B'?1:0, room=process.argv[3]==='room';
const stem=(id?'B-SolarPlumes':'A-CloudScroll')+(room?'-Room':'');
const w=1920,h=1080,fps=60;
async function main(){
  const back=room?await loadImage(path.resolve(__dirname,'../v01/Room.png')):null;
  const canvas=createCanvas(w,h),view=ForgeView(canvas,createCanvas,back);
  const file=path.join(__dirname,stem+'.mp4');
  const proc=spawn(process.env.SUNFORGE_FFMPEG||'ffmpeg',['-nostdin','-loglevel','error','-y',
    '-f','rawvideo','-pix_fmt','rgba','-s',w+'x'+h,'-r',''+fps,'-i','pipe:0',
    '-an','-vf','scale=out_color_matrix=bt709:flags=lanczos+accurate_rnd,format=yuv420p',
    '-c:v','libx264','-preset','fast','-threads','5','-crf','15','-g','60','-colorspace','bt709',
    '-color_primaries','bt709','-color_trc','bt709','-movflags','+faststart',file],
    {stdio:['pipe','ignore','inherit'],windowsHide:true});
  const finished=once(proc,'close');
  for(let frame=0;frame<Math.round(view.duration*fps);frame++){
    view.draw(frame/fps,id,1,room);
    if(!proc.stdin.write(Buffer.from(canvas.data())))await once(proc.stdin,'drain');
    if(!room&&frame===Math.round((id?4.32:4.38)*fps)){
      fs.writeFileSync(path.join(__dirname,stem+'.jpg'),canvas.toBuffer('image/jpeg',96));
    }
  }
  proc.stdin.end();
  if((await finished)[0]!==0)throw Error('Encoding failed');
  console.log(stem,fs.statSync(file).size);
}
main().catch(e=>{console.error(e);process.exitCode=1});
