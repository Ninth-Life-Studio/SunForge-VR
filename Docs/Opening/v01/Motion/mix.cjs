/** Mix only the supplied sound effects. No music or voice track. */
'use strict';
const path=require('node:path'),{execFileSync}=require('node:child_process');
const work=process.env.SUNFORGE_WORK,ff=process.env.SUNFORGE_FFMPEG||'ffmpeg';
function mix(solo){
  const offset=solo?0:2800, len=solo?5:12, sources=[],chains=[],labels=[];
  function stem(key,delay,chain){
    sources.push('-i',path.join('Sound',key+'.wav'));
    const k=labels.length+1;
    labels.push('[s'+k+']');
    chains.push('['+k+':a]aformat=sample_fmts=fltp:sample_rates=48000:channel_layouts=stereo,'+chain+',adelay='+delay+':all=1[s'+k+']');
  }
  if(!solo)stem('StudioCat',60,'highpass=f=33,volume=19dB,afade=t=in:d=0.19,afade=t=out:st=2.18:d=0.59');
  stem('Forge',offset+45,'highpass=f=29,volume=14dB,acompressor=threshold=0.085:ratio=4:attack=1:release=105:makeup=1.55,afade=t=in:d=0.06,afade=t=out:st=2.74:d=0.97');
  stem('Fire',offset+235,'atrim=start=0.8,asetpts=PTS-STARTPTS,highpass=f=34,volume=18dB,afade=t=in:d=0.42,afade=t=out:st=3.62:d=1.04');
  if(!solo)stem('Embers',offset+2830,'highpass=f=40,volume=18dB,afade=t=in:d=1.1,afade=t=out:st=3.52:d=1.96');
  stem('Ash',offset+2390,'highpass=f=86,volume=21dB,acompressor=threshold=0.05:ratio=7:attack=0.28:release=56:detection=peak:makeup=1.45,afade=t=in:d=0.37,afade=t=out:st=1.67:d=0.87,stereotools=balance_out=0.12');
  chains.push(labels.join('')+'amix=inputs='+labels.length+':normalize=0,volume=4.5dB,alimiter=limit=0.74:attack=4:release=103:level=0:latency=1,apad,atrim=duration='+len+'[mix]');
  execFileSync(ff,['-hide_banner','-v','error','-y','-i',path.join(work,(solo?'mark':'full')+'.mp4'),...sources,'-filter_complex',chains.join(';'),
    '-map','0:v:0','-map','[mix]','-c:v','copy','-c:a','aac','-b:a','256k','-ar','48000','-movflags','+faststart','-metadata','title='+(solo?'悬炉铸日 · SunForge':'九条命工作室 · 悬炉铸日'),'SunForge-'+(solo?'Logo':'Opening')+'.mp4'],{stdio:'inherit',windowsHide:true});
}
mix(true);
mix(false);
