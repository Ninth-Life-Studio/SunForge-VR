// Build a linear shader field from the two project seals in Bake-Bronze.cjs.
// RG stores the slope of a rounded die, B is metal coverage, A is recess AO.
'use strict';
const fs=require('node:fs'), path=require('node:path');
const src=path.resolve(__dirname,'../../Content/SunForgeVR/Scenes/Reality/VFX');
const dst=path.resolve(__dirname,'../../../ArtDelivery/Scenes/Reality/Art/Textures');
const n=512, page=n*n, stride=n*2;
const data=Buffer.alloc(18+page*8);
data[2]=2;
data.writeUInt16LE(stride,12);
data.writeUInt16LE(n,14);
data[16]=32;
data[17]=40;
const clamp=x=>Math.min(1,Math.max(0,x));
const byte=x=>Math.round(255*clamp(x));
const id=(x,y)=>(x&511)+n*(y&511);
for(const [tile,name] of ['SunSeal','Thunder'].entries()) {
    const source=fs.readFileSync(path.join(src,name+'.r8'));
    if(source.length!==page) throw Error('Unexpected source size');
    const coverage=Float32Array.from(source,v=>v/255);
    let field=coverage;
    // Diffuse in the plane of the die and measure the gradient before the
    // wider occlusion pass. Wrap each tile independently, never across tiles.
    for(let i=0;i<14;++i) {
        const smooth=new Float32Array(page);
        for(let y=0;y<n;++y) for(let x=0;x<n;++x)
            smooth[id(x,y)]=.4*field[id(x,y)]+.15*(field[id(x+1,y)]+field[id(x-1,y)]+field[id(x,y-1)]+field[id(x,y+1)]);
        field=smooth;
        if(i===3) {
            for(let y=0;y<n;++y) for(let x=0;x<n;++x) {
                const dest=18+4*(x+tile*n+y*stride);
                data[dest]=byte(coverage[id(x,y)]);
                data[dest+1]=byte(.5+.65*(field[id(x,y+1)]-field[id(x,y-1)]));
                data[dest+2]=byte(.5+.65*(field[id(x+1,y)]-field[id(x-1,y)]));
            }
        }
    }
    for(let y=0;y<n;++y) for(let x=0;x<n;++x)
        data[18+4*(x+tile*n+y*stride)+3]=byte(1.-1.34*Math.max(0,field[id(x,y)]-coverage[id(x,y)]));
}
fs.mkdirSync(dst,{recursive:true});
fs.writeFileSync(path.join(dst,'T_GateChasing.tga'),data);
