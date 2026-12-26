'use strict';
// Loft cross-sections in a wrist-aligned frame. Units are converted to metres
// only at export. +X = radial (thumb), +Y = distal, +Z = palmar.
// Section values: station, transverse centre, half width, depth centre,
// half thickness. The UV portrait is attached only after the volume is built.
const fs=require('fs'), path=require('path');
const T=require('../../vendor/three.min.js'),encode=require('./glb.cjs');
const out=path.resolve(__dirname,'..');
const {abs,sqrt,pow,exp,min,max,round,cos,sin,PI}=Math;
const clamp=a=>max(0,min(1,a)),ease=(a,b,x)=>{const q=clamp((x-a)/(b-a));return q*q*(3-2*q)};
const scale=.00019;
// Sculpted palm, webbing and forearm. The smooth cross-section varies from
// an elliptical wrist to a compressed, subtly concave metacarpal fan.
const centre=[
 [-466,6,187,-44,137],[-320,1,175,-33,128],[-221,-12,161,-20,115],
 [-133,-7,150,-7,103],[-61,-4,144,1,95],[0,3,147,1,94],
 [59,9,157,-11,97],[130,9,181,-30,98],[215,4,209,-57,90],
 [285,-14,220,-82,81],[348,-46,215,-104,77],[405,-61,221,-112,76],
 [428,-50,200,-109,68],[444,-14,156,-109,60],[456,-14,154,-109,55],[473,-36,114,-106,44],
 [495,-67,71,-106,25],[507,-81,3,-104,3]
];
const thumb=[
 [-32,113,16,7,21],[9,127,48,17,43],[43,151,64,22,66],[90,166,89,29,89],[146,185,98,37,100],
 [208,200,104,48,91],[241,219,91,60,78],[264,238,73,73,68],[287,249,62,83,62],
 [309,264,51,94,55],[343,273,50,108,53],[380,283,51,129,52],
 [410,285,48,151,49],[430,282,46,167,51],[454,281,43,188,44],
 [481,287,41,203,46],[510,300,34,216,42],[523,305,27,218,36],
 [532,307,16,218,25],[538,307,1,218,1]
];
const index=[
 [316,92,29,-90,42],[376,94,66,-107,66],[421,99,57,-106,61],
 [468,96,55,-107,57],[508,99,51,-116,51],[555,104,49,-131,47],
 [596,103,48,-140,47],[622,106,47,-140,49],[648,111,41,-137,43],
 [688,116,36,-119,38],[723,120,37,-100,38],[748,125,34,-82,34],
 [780,129,32,-57,37],[800,127,29,-46,33],[819,124,22,-41,26],[829,122,14,-40,16],[835,122,1,-40,1]
];
const middle=[
 [350,-25,42,-106,51],[418,-27,73,-126,66],[472,-30,59,-132,61],
 [521,-31,49,-143,54],[570,-33,50,-154,50],[631,-35,46,-163,48],
 [656,-34,45,-164,46],[680,-30,42,-162,41],[711,-23,41,-155,41],
 [765,-12,38,-130,39],[792,-5,39,-115,42],[810,-1,35,-97,34],
 [851,3,33,-73,37],[880,0,30,-60,34],[896,-1,24,-57,26],
 [905,-1,15,-56,16],[910,0,1,-56,1]
];
const ring=[
 [356,-136,30,-96,41],[409,-134,63,-113,64],[465,-130,53,-122,59],
 [520,-134,48,-132,52],[556,-139,47,-143,49],[611,-149,44,-152,45],
 [641,-148,44,-150,46],[665,-144,41,-142,42],[699,-136,36,-128,38],
 [744,-128,38,-108,39],[769,-121,39,-89,38],[793,-115,36,-65,35],
 [820,-112,33,-49,37],[849,-116,30,-35,34],[865,-119,22,-33,25],
 [873,-120,13,-32,15],[877,-121,1,-32,1]
];
const little=[
 [276,-188,20,-76,31],[327,-193,55,-86,58],[375,-217,53,-83,56],
 [418,-238,55,-78,51],[452,-256,55,-79,50],[490,-278,50,-83,44],
 [526,-298,45,-94,44],[560,-312,43,-98,43],[581,-319,43,-96,46],
 [603,-319,39,-89,39],[640,-323,38,-75,38],[667,-329,36,-59,38],
 [691,-339,35,-44,36],[716,-353,34,-34,34],[732,-361,28,-30,28],
 [742,-367,16,-29,18],[748,-368,1,-29,1]
];
// Cubic Hermite interpolation with slope limiting at joint maxima.
function section(profile,v){
 let i=0;while(i<profile.length-2 && v>profile[i+1][0])i++;
 const b=profile[i],c=profile[i+1],a=profile[max(i-1,0)],d=profile[min(i+2,profile.length-1)];
 const h=c[0]-b[0],f=clamp((v-b[0])/h);
 return [1,2,3,4].map(n=>{
   const m=(c[n]-a[n])/(c[0]-a[0]),k=(d[n]-b[n])/(d[0]-b[0]);
   return b[n]+(c[n]-b[n])*ease(0,1,f)+h*f*(1-f)*(m*(1-f)-k*f);
 });
}
const step=10, nx=81, ny=143, nz=56, plane=nx*ny;
const starts=[-424,-489,-265];
const fields=new Float32Array(plane*nz);fields.fill(140);
function gauss(x,y,cx,cy,rx,ry){
 const a=(x-cx)/rx,b=(y-cy)/ry;return exp(-a*a-b*b);
}
const lofts=[centre,thumb,index,middle,ring,little];
for(let j=0;j<ny;j++){
 const v=starts[1]+step*j;
 for(let n=0;n<lofts.length;n++){
   const profile=lofts[n];
   if(v<profile[0][0]||v>profile.at(-1)[0])continue;
   const [x,r,zc,rz]=section(profile,v);
   for(let i=0;i<nx;i++){
     const u=starts[0]+i*step,ds=(u-x)/r;
     if(abs(ds)>1.65)continue;
     let z=zc,extra=0,bottom=0,heel=0,soft=n===1?48:21;
     if(n===0){
       const hollow=gauss(u,v,-32,278,122,137);
       const pads=gauss(u,v,109,173,110,151)*48 + gauss(u,v,-151,185,64,161)*36;
       const ball=(gauss(u,v,80,393,57,75)+gauss(u,v,-35,408,52,79)+gauss(u,v,-147,397,53,68)+gauss(u,v,-237,373,49,72))*18;
       extra=pads+ball-28*hollow;
       bottom=gauss(u,v,-17,278,136,180)*18;
       for(let f of [-181,-96,-21,69]) bottom+=gauss(u,v,f*(.45+v*.00145),293,16,182)*6;
       z+=ds*ds*ease(32,138,v)*19;
       heel=ease(-75,110,v)*.64;
     }else if(n===1){soft=24+33*(1-ease(227,310,v));}
     for(let k=0;k<nz;k++){
       const Z=starts[2]+k*step-z, dn=Z/(rz+(Z>0?extra:bottom));
       const rr=sqrt(ds*ds+dn*dn);
       const lens=heel?sqrt(sqrt(ds**4+dn**4)):rr;
       let val=(rr*(1-heel)+lens*heel-1)*min(r,rz);
       if(n===0)val=max(val,-459-v);
       const at=i+nx*j+plane*k,old=fields[at];
       const blend=soft*max(0,1-abs(val-old)/soft)**2*.25;
       fields[at]=min(old,val)-blend;
     }
   }
 }
}

// Extract a closed surface with one vertex per sign-changing cell.
const stride=plane,[x0,y0,z0]=starts;
const positions=[], triangles=[], cells=new Int32Array(fields.length);
const offsets=[0,1,nx,nx+1,stride,stride+1,stride+nx,stride+nx+1];
const delta=[1,nx,stride], iso=new Float32Array(8);
for(let k=0;k<nz-1;k++) for(let j=0;j<ny-1;j++) for(let i=0;i<nx-1;i++) {
  const q=i+nx*j+stride*k;

  let mask=0;
  for(let s=0;s<8;s++) {const v=iso[s]=fields[q+offsets[s]]; if(v<0)mask|=1<<s;}
  if(mask===0||mask===255) continue;
  let x=0,y=0,z=0,count=0;
  for(let c=0;c<8;c++)for(let axis=1;axis<8;axis*=2){
    if(c&axis) continue;
    const a=iso[c], b=iso[c+axis];
    if((a<0)===(b<0))continue;
    const t=a/(a-b);
    x+=(c&1)+(axis===1?t:0); y+=((c>>1)&1)+(axis===2?t:0); z+=((c>>2)&1)+(axis===4?t:0);
    count++;
  }
  const id=cells[q]=positions.length/3;
  positions.push(x0+(i+x/count)*step,y0+(j+y/count)*step,z0+(k+z/count)*step);
  for(let d=0;d<3;d++){
    if((iso[0]<0)===(iso[1<<d]<0))continue;
    const u=delta[(d+1)%3],v=delta[(d+2)%3];
    const b=cells[q-u], c=cells[q-u-v], f=cells[q-v];
    if(iso[0]<0) triangles.push(id,b,c,id,c,f); else triangles.push(id,f,c,id,c,b);
  }
}
const base=new Float32Array(positions), acc=new Float32Array(base.length), connections=new Uint16Array(base.length/3);
for(let pass=0;pass<3;pass++) {
  acc.fill(0); connections.fill(0);
  for(let i=0;i<triangles.length;i+=3) for(let e=0;e<3;e++){
    const a=triangles[i+e], b=triangles[i+(e+1)%3]; connections[a]++;
    for(let d=0;d<3;d++) acc[a*3+d]+=base[b*3+d];
  }
  for(let j=0;j<base.length;j++) base[j]=base[j]*.42+.58*acc[j]/max(1,connections[Math.floor(j/3)]);
}
const geo=new T.BufferGeometry();
geo.setIndex(triangles);
geo.setAttribute('position',new T.BufferAttribute(base,3));
geo.computeVertexNormals();

// Opposition, MCP and IP for the thumb. MCP, PIP and DIP for other digits.
const bones=[{name:'wrist_r',parent:-1,origin:[0,0,0]},{name:'palm_r',parent:0,origin:[0,40*scale,0]}];
const digits=[
 ['thumb',143,300,430],['index',421,622,748],['middle',453,655,792],
 ['ring',435,641,769],['pinky',398,580,677]
];
digits.forEach(([name,...stations],digit)=>{
 stations.forEach((v,i)=>{
   const [x,,z]=section(lofts[digit+1],v);
   bones.push({name:name+'_0'+(i+1)+'_r',parent:i?bones.length-1:1,origin:[x*scale,v*scale,z*scale]});
 });
});
const uv=[],joints=[],weights=[];
for (let i=0;i<base.length;i+=3){
 const x=base[i],v=base[i+1],z=base[i+2];
 const a=.728,b=.68555;
 uv.push(clamp((855+a*x-b*v)/1254),clamp((812-b*x-a*v)/1254));
 let hand=ease(-62,65,v);
 const w=[1-hand,0], influences=[];
 let total=0;
 for(let d=0;d<5;d++){
   const profile=lofts[d+1],[name,start,pip,dip]=digits[d];
   if(v<start-70||v>profile.at(-1)[0]+5)continue;
   const [cx,r,cz,h]=section(profile,v);
   const rad=Math.hypot((x-cx)/max(26,r),(z-cz)/max(26,h));
   const blend=ease(1.7,1.04,rad);
   if(!blend)continue;
   const f=d?ease(start-42,start+63,v):ease(start-60,start+143,v)*ease(76,155,x);
   const a=ease(pip-46,pip+46,v),b=ease(dip-32,dip+32,v);
   const weight=blend*f;
   total+=weight;
   influences.push([2+3*d,weight*(1-a)],[3+3*d,weight*(a-b)],[4+3*d,weight*b]);
 }
 w[1]=hand*(1-min(1,total));
 const best=[[0,w[0]],[1,w[1]],...influences].sort((a,b)=>b[1]-a[1]).slice(0,4);
 for(let j=0;j<4;j++){const [bone,mass]=best[j]||[0,0];joints.push(bone);weights.push(mass);}
}
const adj=Array.from({length:base.length/3},()=>new Set());
for(let i=0;i<triangles.length;i+=3){
 for(let k=0;k<3;k++)adj[triangles[i+k]].add(triangles[i+(k+1)%3]);
}

// Average across actual mesh neighbours, never across empty space between fingers.
// Restrict to the two web regions. Keep the distal joint weights intact.
function relaxWeights() {
 const ids=joints.slice(),mass=weights.slice();
 for(let i=0;i<adj.length;i++){
   const v=base[3*i+1]*scale,u=base[3*i]*scale;
   if(!((v>.015&&v<.062&&u>.009)||(v>.066&&v<.105)))continue;
   const local=new Float32Array(17);
   for(const j of adj[i]) for(let k=j*4;k<j*4+4;k++)local[ids[k]]+=mass[k]*.75/adj[i].size;
   for(let k=i*4;k<i*4+4;k++)local[ids[k]]+=mass[k]*.25;
   const selected=Array.from(local.keys()).sort((a,b)=>local[b]-local[a]).slice(0,4);
   const sum=selected.reduce((s,k)=>s+local[k],0);
   for(let k=0;k<4;k++){
     const bone=selected[k];joints[4*i+k]=bone;weights[4*i+k]=local[bone]/sum;
   }
 }
}
for(let pass=0;pass<4;pass++)relaxWeights();
const times=[0,.25,.48,.69,.87,1.04,1.22,1.4,1.61,1.89,2.19,2.56];
const rotations=bones.map((bone,i)=>{
 const d=Math.floor((i-2)/3),j=(i-2)%3;
 return times.flatMap(time=>{
   const delay=d<0?0:[.11,.01,0,.06,.135][d];
   const t=time-delay, curl=1-ease(.14,1.41,t),settle=.022*ease(1.48,2.48,t);
   let x=0,y=0,z=0;
   if(i===0){x=-.14*curl;y=-.08*curl;}
   else if(i===1){x=.052*curl;z=.052*curl;}
   else {
     x=[[.10,.18,.147],[.218,.305,.105],[.23,.327,.129],[.259,.34,.154],[.265,.354,.153]][d][j]*(curl+settle);
     if(j===0)z=[.213,.087,.019,-.062,-.19][d]*curl;
     if(!d)y=[-.17,-.093,-.06][j]*curl;
   }
   return new T.Quaternion().setFromEuler(new T.Euler(x,y,z,'ZXY')).toArray();
 });
});
const glb=encode({positions:base.map(x=>x*scale),normals:geo.attributes.normal.array,
 uv,joints,weights,indices:triangles,bones,animation:{times,rotations}},fs.readFileSync(path.join(out,'palm-reference.png')));
fs.writeFileSync(path.join(out,'SunForge-JadeHand-R.glb'),glb);
// Identical bytes for a standalone file:// viewer, without fetch or a server.
fs.writeFileSync(path.join(out,'hand-data.js'),"window.SunForgeJade='"+glb.toString('base64')+"';\n");
console.log({vertices:base.length/3,triangles:triangles.length/3,bones:bones.length,bytes:glb.length});
