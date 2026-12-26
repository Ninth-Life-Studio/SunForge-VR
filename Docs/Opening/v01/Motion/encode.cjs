/** Render clean video plates in the scratch directory. */
'use strict';
const {spawn}=require('node:child_process'),path=require('node:path'),fs=require('node:fs');
const work=process.env.SUNFORGE_WORK,ff=process.env.SUNFORGE_FFMPEG||'ffmpeg';
const wait=p=>new Promise((resolve,reject)=>{p.on('error',reject);p.on('exit',c=>c===0?resolve():reject(Error('Exit '+c)))});
async function encode(name) {
 const render=spawn(path.join(work,'forge.exe'),[name],{cwd:work,stdio:['ignore','pipe','inherit'],windowsHide:true});
 const encode=spawn(ff,['-y','-v','error','-f','rawvideo','-pix_fmt','rgb24','-s','1920x1080','-framerate','60','-i','-',
  '-vf','scale=out_color_matrix=bt709:out_range=tv:flags=accurate_rnd+full_chroma_int,format=yuv420p','-c:v','libx264',
  '-threads','9','-preset','fast','-crf','13','-g','60','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-an',path.join(work,name+'.mp4')],
  {stdio:['pipe','inherit','inherit'],windowsHide:true});
 render.stdout.pipe(encode.stdin);
 await Promise.all([wait(render),wait(encode)]);
 console.log(name,fs.statSync(path.join(work,name+'.mp4')).size);
}
(async()=>{for(let n of ['mark','full'])await encode(n);})().catch(e=>{console.error(e);process.exit(1)});
