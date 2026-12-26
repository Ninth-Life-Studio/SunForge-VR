'use strict';
/* Offline viewer for the specific skinned, indexed GLB exported by tools/sculpt.cjs.
   A single copy of the mesh and skeletal pose is shared by both hands. */
window.makeJadeHands=async function(canvas) {
 const T=window.THREE, renderer=new T.WebGLRenderer({canvas,alpha:true,antialias:true,preserveDrawingBuffer:true});
 renderer.setClearColor(0,0);
 const bytes=Uint8Array.from(atob(window.SunForgeJade),c=>c.charCodeAt(0)).buffer;
 const size=new DataView(bytes).getUint32(12,true), start=28+size;
 const data=JSON.parse(new TextDecoder().decode(new Uint8Array(bytes,20,size)));
 const array=(index)=>{
   const a=data.accessors[index],v=data.bufferViews[a.bufferView];
   const Type={5126:Float32Array,5125:Uint32Array,5123:Uint16Array,5121:Uint8Array}[a.componentType];
   return new Type(bytes,start+v.byteOffset,v.byteLength/Type.BYTES_PER_ELEMENT);
 };
 const geom=new T.BufferGeometry(),prim=data.meshes[0].primitives[0];
 for(const [name,prop,width] of [['position','POSITION',3],['normal','NORMAL',3],['uv','TEXCOORD_0',2],['joints','JOINTS_0',4],['weights','WEIGHTS_0',4]]){
   geom.setAttribute(name,new T.BufferAttribute(array(prim.attributes[prop]),width));
 }
 // Both material batches share the same vertex pool in this hand asset.
 const chunks=data.meshes[0].primitives.map(p=>array(p.indices));
 const merged=new chunks[0].constructor(chunks.reduce((n,chunk)=>n+chunk.length,0));
 let cursor=0;
 for(const chunk of chunks){merged.set(chunk,cursor);cursor+=chunk.length}
 geom.setIndex(new T.BufferAttribute(merged,1));
 const view=data.bufferViews[data.images[0].bufferView],img=new Image();
 img.src=URL.createObjectURL(new Blob([new Uint8Array(bytes,start+view.byteOffset,view.byteLength)],{type:'image/png'}));
 try{await img.decode();}finally{URL.revokeObjectURL(img.src)}
 const map=new T.Texture(img);map.flipY=false;map.needsUpdate=true;
 map.anisotropy=Math.min(4,renderer.capabilities.getMaxAnisotropy());
 const skin=data.skins[0],anim=data.animations[0],times=array(anim.samplers[0].input);
 const parents=[],world=[],local=[],rest=[],palette=[],tracks=[],pos=[];
 skin.joints.forEach((id,i)=>{
   const node=data.nodes[id];
   for(const c of node.children||[])parents[c]=i;
   pos[i]=new T.Vector3(...node.translation);
   tracks[i]=array(anim.samplers[i].output);
   world[i]=new T.Matrix4();local[i]=new T.Matrix4();
   rest[i]=new T.Matrix4().fromArray(array(skin.inverseBindMatrices),16*i);
   palette[i]=new T.Matrix4();
 });
 const q=new T.Quaternion(),end=new T.Quaternion(),unit=new T.Vector3(1,1,1);
 function pose(t){
   let k=0;while(k<times.length-2&&t>times[k+1])k++;
   const f=T.MathUtils.clamp((t-times[k])/(times[k+1]-times[k]),0,1);
   for(let i=0;i<palette.length;i++){
     q.fromArray(tracks[i],4*k).slerp(end.fromArray(tracks[i],4*k+4),f);
     local[i].compose(pos[i],q,unit);
     if(i)world[i].multiplyMatrices(world[parents[i]],local[i]);
     else world[i].copy(local[i]);
     palette[i].multiplyMatrices(world[i],rest[i]);
   }
 }
 const material=new T.ShaderMaterial({
   uniforms:{portrait:{value:map},jmat:{value:palette}},
   vertexShader:`
    uniform mat4 jmat[17];
    attribute vec4 joints,weights;
    varying vec2 st;
    varying vec3 N,baseN,p;
    void main(){
      mat4 m=jmat[int(joints.x)]*weights.x+jmat[int(joints.y)]*weights.y
            +jmat[int(joints.z)]*weights.z+jmat[int(joints.w)]*weights.w;
      st=uv; p=position; baseN=normal;
      N=normalMatrix*mat3(m)*normal;
      gl_Position=projectionMatrix*modelViewMatrix*m*vec4(position,1.);
    }`,
   fragmentShader:`
    uniform sampler2D portrait;
    varying vec2 st;
    varying vec3 N,baseN,p;
    void main(){
      vec3 n=normalize(N);
      vec4 ink=texture2D(portrait,st);
      float incidence=clamp(n.z,0.,1.);
      float mask=smoothstep(-.09,.51,baseN.z)*smoothstep(.24,.97,ink.a);
      // Turn the baked edge light away as the live edge rotates into view.
      mask*=1.-.83*smoothstep(.14,.83,incidence-baseN.z)*(1.-smoothstep(.08,.49,baseN.z));
      vec3 key=normalize(vec3(-.42,.66,.61));
      float glow=dot(key,n);
      float rim=1.-incidence;
      float dorsal=1.-smoothstep(-.55,.17,baseN.z);
      float motion=glow-dot(key,normalize(baseN));
      vec3 core=mix(vec3(.14,.294,.28),vec3(.34,.465,.411),.50+.5*glow);
      core+=vec3(.004,.065,.065)*(1.-smoothstep(-.06,.03,p.y));
      // The pads face the lens during flexion. Warm the exposed cap without
      // wrapping the bright paint from the edge around it as a closed ring.
      float distal=smoothstep(.114,.135,p.y);
      float thumb=smoothstep(.073,.094,p.y)*smoothstep(.039,.049,p.x);
      float cap=max(distal,thumb)*smoothstep(-.55,.61,baseN.y);
      float tip=cap*smoothstep(.06,.67,incidence-baseN.z);
      core=mix(core,vec3(.65,.579,.396)*(.76+.29*glow),tip);
      vec3 diffuse=mix(core,ink.rgb,mask*(1.-.86*tip));
      diffuse*=1.+.06*motion;
      float wrist=1.-smoothstep(-.024,.027,p.y);
      vec3 silk=mix(vec3(1.,.856,.559),vec3(.55,.94,.87),wrist);
      float edge=pow(rim,2.6);
      diffuse=mix(diffuse,silk,clamp((.88-.59*mask)*edge+.14*rim,0.,1.));
      diffuse+=silk*(pow(rim,8.)*.34+pow(max(0.,dot(n,normalize(key+vec3(0.,0.,1.)))),24.)*(.032+.053*dorsal));
      float opacity=smoothstep(-.079,-.016,p.y);
      gl_FragColor=vec4(diffuse*opacity,opacity);
    }`
 });
 const scene=new T.Scene(),width=2000,height=width*canvas.height/canvas.width;
 const camera=new T.OrthographicCamera(-width/2,width/2,height/2,-height/2,1,6000);
 camera.position.z=2500;
 const instances=[1,-1].map(side=>{
   const group=new T.Group(),tilt=new T.Group(),mesh=new T.Mesh(geom,material);
   mesh.frustumCulled=false;
   mesh.position.set(0,-.051,.012);
   scene.add(group);group.add(tilt);tilt.add(mesh);
   return {group,tilt,side};
 });
 function draw({time=1.62,x=1000,y=height/2,zoom=.9,roll=.755,turn=0,pitch=0,both=false}={}){
   pose(time);
   for(const {group,tilt,side} of instances){
     group.visible=side===1||both;
     group.position.set(side*(x-width/2),height/2-y,0);
     const size=zoom/.00019;
     group.scale.set(size*side,size,size);
     tilt.rotation.set(pitch,turn,roll,'ZXY');
   }
   renderer.render(scene,camera);
 }
 function dispose(){map.dispose();geom.dispose();material.dispose();renderer.dispose()}
 return {draw,dispose};
};
