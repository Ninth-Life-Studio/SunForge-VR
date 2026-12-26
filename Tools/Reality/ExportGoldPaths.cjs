// Reuse the motion-study curves. Only the one-dimensional strokes
// enter UE. No background or image is projected onto the scanned triangles.
'use strict';
const path=require('node:path'),fs=require('node:fs');
require('../../Docs/UI/Reality/GoldSpiral-v01/paths.js');
const output=path.resolve(__dirname,'../../Saved/GoldFlow');
fs.mkdirSync(output,{recursive:true});
// Retain details in the scrolls while reducing the long straight runs.
// Interpolation error is measured in design units at the original travel time.
function reduce(samples){
  const out=[samples[0]];
  function walk(a,b){
    let peak=.32,split=-1;
    const p=samples[a],q=samples[b];
    for(let i=a+1;i<b;i++){
      const v=samples[i],u=(i-a)/(b-a);
      const diff=j=>v[j]-p[j]-(q[j]-p[j])*u;
      const error=Math.hypot(diff(0),diff(1),diff(3)*2.5);
      if(error>peak){peak=error;split=i;}
    }
    if(split>=0){walk(a,split);walk(split,b)}
    else out.push(samples[b]);
  }
  walk(0,samples.length-1);return out;
}
for(const [key,name] of ['DA_CloudScroll','DA_SolarPlumes'].entries()){
  const strokes=ForgePaths(key).filter(s=>!s.style.beads).map(s=>{
    const core=s.k===0;
    const angle=core?3.15:key?.17:0;
    const c=Math.cos(angle),d=Math.sin(angle);
    const knots=reduce(s.pts.map((p,j)=>[p.x*c-p.y*d,p.x*d+p.y*c,j/(s.pts.length-1),p.r]));
    return {knots,start:s.start,duration:s.duration,light:s.lum*(s.style.silkLine?.66:1),
      retreat:(core?5.12:key?5.16:5.08)+.24*(s.start-.25)-.08*Math.sin(s.seed),retreat_duration:core?1.06:1.44};
  });
  fs.writeFileSync(path.join(output,name+'.json'),JSON.stringify(strokes));
  console.log(name,strokes.length,strokes.reduce((a,s)=>a+s.knots.length,0),'points');
}
