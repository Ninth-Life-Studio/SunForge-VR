// Original sun-crow seal & cloud-thunder field, for the Reality shader.
// node Tools/Reality/Bake-Bronze.cjs  (requires @napi-rs/canvas 0.1.100).
// Output: one 512 x 512 UNORM8 channel. Preview is written to the OS temp folder.
'use strict';
const {createCanvas, Path2D} = require('@napi-rs/canvas');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const dest = path.resolve(__dirname, '../../Content/SunForgeVR/Scenes/Reality/VFX');
const S=512, aa=4, tau=2*Math.PI;
const plate=createCanvas(S*aa,S*aa), g=plate.getContext('2d');
const tone = n => 'rgb('+[n,n,n].join(',')+')';
function transform(x,y,rad,paint,sx=1,sy=1){
    g.save();g.translate(x,y);g.rotate(rad);g.scale(sx,sy);paint();g.restore();
}
function mirror(paint){ for(const side of [1,-1])transform(0,0,0,paint,side,1); }
function cast(d,v=255){g.fillStyle=tone(v);g.fill(typeof d==='string' ? new Path2D(d) : d)}
function engrave(d,w=6,v=240){
    g.lineWidth=w;g.strokeStyle=tone(v);g.lineJoin='miter';g.lineCap='butt';
    g.stroke(typeof d==='string' ? new Path2D(d) : d);
}
function circle(x,y,r,w=0,v=255){
    const p=new Path2D();p.arc(x,y,r,0,tau);
    if(w)engrave(p,w,v);else cast(p,v);
}
function lozenge(x,y,w,h,v=255){
    cast('M'+x+' '+(y-h)+'l'+w+' '+h+' -'+w+' '+h+' -'+w+' -'+h+'Z',v);
}
// Bend a stepped bronze key into an annulus. Distances along the motif are in pixels.
function border(points,w,v){
    const p=new Path2D(),R=199;
    for(let i=0;i<points.length;i++){
        const [a,b]=points[Math.max(0,i-1)], [c,d]=points[i];
        const count=Math.max(1,Math.ceil(Math.abs(c-a)/4));
        for(let j=1;j<=count;j++){
            const az=(a+(c-a)*j/count)/R, r=b+(d-b)*j/count;
            const x=r*Math.sin(az), y=-r*Math.cos(az);
            if(i===0)p.moveTo(x,y);else p.lineTo(x,y);
        }
    }
    engrave(p,w,v);
}
function seal(){
    circle(0,0,239,8,250);
    circle(0,0,227,4,169);
    circle(0,0,170,6,239);
    for(let i=0;i<8;i++)transform(0,0,i*tau/8,()=>{
        mirror(()=>{
            border([[0,179],[64,179],[64,219],[21,219],[21,192],[50,192],[50,206],[34,206]],7,242);
            border([[0,219],[9,219],[9,194]],4,178);
        });
        lozenge(0,-201,4,9,220);
        transform(0,0,tau/16,()=>{
            lozenge(0,-199,11,22,248);lozenge(0,-199,4.5,9.5,0);
            cast('M-10 -243H10L0 -231Z',0);
            lozenge(0,-232,5,7,235);
        });
    });
    // Crested crow. Both wings carry incised copper scrolls and split pinions.
    mirror(()=>{
        cast('M11 0 Q12 -19 37 -26 C73 -37 86 -68 100 -114 Q114 -73 82 -38 Q117 -53 134 -80 Q133 -39 92 -18 Q124 -23 154 -46 Q147 -4 95 3 Q126 11 156 0 Q135 35 85 22 Q105 43 136 49 Q114 64 81 48 Q57 37 49 18 L38 21 L25 40 L11 33Z',243);
        cast('M18 0 C43 -2 76 -25 93 -63 Q80 -24 45 -8 L50 -3 Q97 -16 119 -51 Q106 -18 65 -2 Q80 1 99 -2 Q64 13 37 5Z',0);
        cast('M57 9 Q93 28 130 15 Q107 30 80 22 L96 39 Q76 35 57 9Z',0);
        cast('M50 26 Q76 71 123 75 Q90 88 67 70 Q53 59 50 26Z',229);
        cast('M71 59 Q85 72 109 75 Q88 77 71 59Z',0);
        // Lower flames turn into the legs without touching the inner rim.
        cast('M-3 129 Q-60 139 -91 95 C-80 120 -61 135 -41 139 Q-84 137 -116 97 Q-85 155 -13 155 L0 147 L0 129Z',226);
    });
    // Three legs with hooked talons.
    for(let i=-1;i<=1;i++)transform(0,14,i*0.565,()=>{
        cast('M-8 12 L-5 46 L-16 60 L-8 83 Q-20 86 -19 102 Q-13 94 -5 95 L6 105 L3 95 L14 96 Q20 97 23 104 Q24 84 9 85 L2 61 L10 46 L8 12Z');
        cast('M-5 54 L-11 61 L-2 76 L-6 62Z',0);
    });
    // The head faces east. The crest flows westward, opposite the beak.
    cast('M-15 -36 C-20 -57 -35 -69 -63 -65 Q-39 -84 -18 -75 Q-28 -89 -54 -94 Q-32 -104 -4 -91 Q-10 -104 -30 -111 Q-9 -112 9 -101 C39 -100 38 -80 53 -79 Q68 -76 74 -60 Q57 -63 31 -56 L49 -51 Q37 -43 23 -45 Q15 -39 26 -16 C43 13 28 51 -3 64 Q-46 43 -32 -4 C-28 -14 -15 -23 -15 -36Z');
    cast('M-22 -72 C-7 -82 6 -66 24 -74 Q40 -78 58 -72 Q51 -65 34 -65 Q9 -45 -1 -61 Q-10 -71 -22 -72Z',0);
    cast('M1 -69 Q9 -62 27 -71 Q10 -51 1 -69Z');
    circle(12,-65,3,0,0);
    cast('M-7 -83 Q-20 -93 -37 -94 Q-21 -104 4 -84Z',0);
    cast('M-6 -52 C9 -47 10 -37 6 -22 Q25 -2 18 20 Q9 -3 -8 -9Z',0);
    cast('M-14 -12 Q-27 17 -3 43 Q18 31 25 9 Q27 36 -3 56 Q-44 24 -14 -12Z',0);
    lozenge(-2,14,11,19,0);lozenge(-2,14,4,7);
    // Triple-tongued flame above the bird.
    cast('M-18 -117 C-53 -137 -62 -111 -88 -126 Q-59 -126 -58 -140 Q-27 -142 -18 -117Z',229);
    cast('M-3 -115 C-29 -142 10 -141 10 -162 C28 -141 -4 -135 20 -118 L5 -125Z');
    cast('M24 -111 C38 -142 64 -126 79 -141 C76 -128 67 -121 50 -120 Q46 -105 24 -111Z',240);
    lozenge(0,143,10,12,0);lozenge(0,143,4,6);
}
// Each scroll has an inner return stroke and a stepped corner under the next cloud.
function cloud(){
    engrave('M-54 37H39V-28H-31V21H22V-11H-14V5H5',7);
    engrave('M-54 -17V-45H-17V-36 M-54 3V21H-43 M1 -45H56V-14H75',5,167);
    lozenge(-54,-7,5,6,222);
    engrave('M56 8V50H91V36H74V22H85',6,220);
    engrave('M-13 51H38',4,159);
}
function eye(){
    circle(0,0,34,6,234);
    circle(0,0,9,0,255);
    for(let s=0;s<4;s++)transform(0,0,s*tau/4,()=>{
        engrave('M-46 -27V-48H-14',6,186);
        engrave('M-21 -10L-9 -22H11',4,223);
        lozenge(0,-47,9,5,245);
    });
}
function sunRune(){
    circle(0,0,30,7);
    circle(0,0,9,0,237);
    mirror(()=>{
        engrave('M-21 -40L-33 -54H-45 M-21 40L-33 54H-45',5,170);
        lozenge(0,-46,6,11,248);lozenge(0,46,6,11,248);
        engrave('M-87 -55H-72V-28H-50V26H-67V6H-83V42H-36V20',7,244);
        engrave('M-86 -13H-66',5,174);
        lozenge(-40,-15,6,11,198);
    });
}
function thunderRow(){
    transform(0,0,0,sunRune);
    transform(155,0,0,cloud);
    transform(357,0,Math.PI,cloud);
    transform(256,0,0,()=>{
        engrave('M-17 -7L0 -21L17 -7V7L0 21L-17 7Z',6);
        lozenge(0,0,6,9,198);
    });
}
function coil(){
    engrave('M-68 -44H46V27H-32V-26H28V9H-14V-9H10',8,244);
    engrave('M-68 8H-50V-26 M-57 29V45H65V-25H56',5,183);
    lozenge(-57,19,5,6,244);
    engrave('M-33 45H-2',5,245);
}
function branch(){
    transform(0,0,0,coil);
    transform(128,-1,0,eye,.88,.88);
    transform(256,0,Math.PI,coil);
    transform(384,0,0,()=>{
        engrave('M-32 -6H-22V-43H22V-6H32 M0 -27V40 M-11 -14H11 M-36 33H-22V12H22V33H36',6,229);
        lozenge(0,46,7,8);
        engrave('M-52 -25H-41V14H-52 M52 -25H41V14H52',5,181);
    });
}
function field(){
    // Duplicate geometry across the wrap. Lighting and scale can be varied in the shader.
    for(let y=-512;y<=512;y+=512)for(let x=-512;x<=512;x+=512){
        transform(x,y,0,thunderRow);
        transform(x+96,y+128,0,branch);
        transform(x+256,y+256,0,thunderRow,-1,1);
        transform(x+352,y+384,0,branch,1,-1);
    }
}
function bake(name,paint){
    g.save();g.fillStyle='black';g.fillRect(0,0,aa*S,aa*S);
    g.scale(aa,aa);paint();g.restore();
    const src=g.getImageData(0,0,aa*S,aa*S).data,bytes=Buffer.alloc(S*S);
    for(let j=0;j<S;j++)for(let i=0;i<S;i++){
        let sum=0;
        for(let y=0;y<aa;y++)for(let x=0;x<aa;x++)sum+=src[4*((j*aa+y)*aa*S+i*aa+x)];
        bytes[j*S+i]=Math.round(sum/(aa*aa));
    }
    fs.writeFileSync(path.join(dest,name+'.r8'),bytes);
    return bytes;
}
fs.mkdirSync(dest,{recursive:true});
const sun=bake('SunSeal',()=>transform(S/2,S/2,0,seal));
const thunder=bake('Thunder',()=>transform(-90,-162,0,field));
const preview=createCanvas(1280,768),p=preview.getContext('2d');
p.fillStyle='#070707';p.fillRect(0,0,1280,768);
function swatch(bytes,x0,y0,w,h,scale){
    const result=p.createImageData(w,h);
    for(let y=0;y<h;y++)for(let x=0;x<w;x++){
        let v=0;
        for(let b=0;b<scale;b++)for(let a=0;a<scale;a++)
            v+=bytes[((y*scale+b)%S)*S+(x*scale+a)%S]/(scale*scale*255);
        const n=(y*w+x)*4;
        result.data[n]=7+248*v;result.data[n+1]=7+229*v;result.data[n+2]=7+180*v;result.data[n+3]=255;
    }
    p.putImageData(result,x0,y0);
}
swatch(sun,30,30,512,512,1);swatch(sun,72,585,128,128,4);
swatch(thunder,258,585,256,128,4);swatch(thunder,577,44,672,672,1);
const png=path.join(os.tmpdir(),'SunForge-Bronze-v01.png');
fs.writeFileSync(png,preview.toBuffer('image/png'));
console.log(png);

