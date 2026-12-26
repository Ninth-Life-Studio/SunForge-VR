// 悬炉铸日 · 手势引导演示。局部 +Z 为手背，Y 沿中指。左右手共享网格。
// 不读取追踪输入，不占用动画时钟，由预览器逐帧传入动作和相位。
(function () {
  'use strict';
  const { sin, cos, sqrt, abs, min, max, PI } = Math;
  const clamp = x => max(0, min(1, x));
  const ease = (a,b,x) => { let t=clamp((x-a)/(b-a)); return t*t*(3-2*t); };

  // Metacarpal head, proximal and distal joints, terminal pad. Fourth component = radius.
  const digits = [
    [[-45,-46,-13,30],[-85,-8,-26,24],[-113,22,-41,19],[-139,49,-57,17]],
    [[-54,61,1,20],[-65,122,2,17],[-72,168,0,14.8],[-76,200,-2,14.2]],
    [[-16,66,4,20],[-19,137,6,17.5],[-20,189,4,15.7],[-21,221,1,14.7]],
    [[ 22,62,3,19.5],[27,126,4,16.5],[31,172,1,14.5],[33,204,-3,13.9]],
    [[ 56,46,-2,17],[70,96,-4,14.5],[78,129,-8,12.8],[83,156,-13,12.2]]
  ];
  // y, width, depth, lateral centre, dorsal centre.
  const palm = [
    [-338,84,60,10,3],[-265,72,51,6,1],[-170,58,39,1,0],[-113,51,33,0,0],
    [-90,53,30,0,1],[-68,60,28,-2,1],[-37,68,27,-4,2],[-8,73,25,-4,2],
    [20,77,24,-3,2],[46,76,24,-3,2],[62,69,22,-8,2],[77,56,14,-12,1],[83,36,5,-17,0]
  ];

  // Build the skin once as the zero surface of a smooth union. There are no
  // interpenetrating translucent knuckle meshes or back layers visible through it.
  function makeSkin(T) {
    const step=2.9, nx=106, ny=208, nz=63, stride=nx*ny, fields=new Float32Array(stride*nz);
    const x0=-163, y0=-352, z0=-100;
    fields.fill(32);
    const blend=(a,b,k)=>min(a,b)-0.25*k*Math.pow(max(0,1-abs(a-b)/k),2);
    for(let j=0;j<ny;j++){
      const y=y0+j*step;
      if(y>100) break;
      let n=1;
      while(n<palm.length-1 && y>palm[n][0]) n++;
      const a=palm[n-1], b=palm[n], t=clamp((y-a[0])/(b[0]-a[0]));
      const sample=c=>a[c]+t*(b[c]-a[c]);
      let w=sample(1), d=sample(2), cx=sample(3), cz=sample(4);
      for(let k=0;k<nz;k++) {
        let z=z0+k*step;
        for(let i=0;i<nx;i++) {
          const x=x0+i*step, dx=(x-cx)/w, dz=(z-cz)/d;
          const ellipse=(sqrt(dx*dx+dz*dz)-1) * d;
          // Subtly flatten the palm and leave more volume on the thenar side.
          const flat=(sqrt(sqrt(dx*dx*dx*dx+dz*dz*dz*dz))-1)*d;
          const s=ellipse + (flat-ellipse)*.53*ease(-108,-10,y);
          fields[i+j*nx+k*stride] = max(y-83,-336-y,s);
        }
      }
    }
    function envelope(a,b,softness) {
      const dx=b[0]-a[0],dy=b[1]-a[1],dz=b[2]-a[2],dd=dx*dx+dy*dy+dz*dz;
      const margin=max(a[3],b[3])+softness+step*2;
      const bounds=(c,o,cap)=>[max(0,Math.floor((min(a[c],b[c])-margin-o)/step)),
        min(cap,Math.ceil((max(a[c],b[c])+margin-o)/step))];
      const [l,r]=bounds(0,x0,nx),[lo,hi]=bounds(1,y0,ny),[back,front]=bounds(2,z0,nz);
      for(let k=back;k<front;k++) for(let j=lo;j<hi;j++) for(let i=l;i<r;i++) {
        const x=x0+i*step-a[0],y=y0+j*step-a[1],z=z0+k*step-a[2];
        const u=clamp((x*dx+y*dy+z*dz)/dd);
        const X=x-u*dx, Y=y-u*dy, Z=z-u*dz;
        const radius=a[3]+u*(b[3]-a[3]);
        const p=i+j*nx+k*stride;
        fields[p]=blend(fields[p],sqrt(X*X+Y*Y+Z*Z)-radius,softness);
      }
    }
    envelope([-38,-41,-16,24],[-32,-5,-17,20],16); // thenar
    envelope([31,-51,-6,21],[51,13,-10,19],15);
    envelope([-77,1,-15,17],[-56,41,-8,16],21); // web of thumb
    for(const [n,d] of digits.entries()){
      for(let a=0;a<3;a++) envelope(d[a],d[a+1],a===0?(n===0?15:9):3.4);
      if(n) envelope([d[0][0]*.78,5,15,10],[d[0][0],d[0][1],13,13],9);
    }

    const positions=[], triangles=[], cells=new Int32Array(fields.length);
    const offsets=[0,1,nx,nx+1,stride,stride+1,stride+nx,stride+nx+1];
    const delta=[1,nx,stride], iso=new Float32Array(8);
    for(let k=0;k<nz-1;k++) for(let j=0;j<ny-1;j++) for(let i=0;i<nx-1;i++) {
      const q=i+nx*j+stride*k;
      if(abs(fields[q])>step*2.6) continue;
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
    const flex=new Float32Array(base.length), detail=new Float32Array(base.length);
    for(let i=0;i<base.length;i+=3){
      const x=base[i],y=base[i+1],z=base[i+2];
      let best=Infinity, which=-1;
      for(let f=0;f<5;f++) {
        const digit=digits[f];
        for(let j=0;j<3;j++) {
          const a=digit[j], b=digit[j+1];
          const dx=b[0]-a[0],dy=b[1]-a[1],dz=b[2]-a[2];
          const t=clamp(((x-a[0])*dx+(y-a[1])*dy+(z-a[2])*dz)/(dx*dx+dy*dy+dz*dz));
          const sq=(x-a[0]-dx*t)**2+(y-a[1]-dy*t)**2+(z-a[2]-dz*t)**2;
          if(sq<best){best=sq;which=f;}
        }
      }
      const digit=digits[which],tip=digit[3],thumb=which===0;
      let X=x,Y=y,Z=z;
      const weight=thumb?ease(67,98,-x-z*.37):ease(digit[0][1]-9,digit[0][1]+32,y);
      // Rotate distal bones first, carrying them with the proximal bones.
      for(let j=2;j>=0;j--){
        const a=digit[j];
        const dist=thumb?((a[0]-x)*.51+(y-a[1])*.79+(a[2]-z)*.32):y-a[1];
        const t=ease(-13,14,dist);
        const angle= -t * (thumb?[.09,.18,.15][j]:[.23,.43,.22][j]*[1,.85,1,1.16,1.35][which]);
        const v=Y-a[1],w=Z-a[2];
        Y=a[1]+v*cos(angle)-w*sin(angle);
        Z=a[2]+v*sin(angle)+w*cos(angle);
      }
      const fan=thumb?-.24:[0,-.09,-.02,.043,.133][which];
      let rx=X-digit[0][0],ry=Y-digit[0][1];
      X=digit[0][0]+rx*cos(fan)-ry*sin(fan);
      Y=digit[0][1]+rx*sin(fan)+ry*cos(fan);
      flex[i]=x+(X-x)*weight;
      flex[i+1]=y+(Y-y)*weight;
      flex[i+2]=z+(Z-z)*weight;
      const a=digit[2],tx=tip[0]-a[0],ty=tip[1]-a[1],len=sqrt(tx*tx+ty*ty),u=(x-tip[0])*ty/len-(y-tip[1])*tx/len;
      const v=((x-tip[0])*tx+(y-tip[1])*ty)/len;
      // Rounded nail plates and two soft creases per finger, fixed to the skin.
      const nr=tip[3], nail=Math.pow(abs(u/(nr*.63)),2.7)+Math.pow(abs((v+nr*.21)/(nr*.92)),2.7);
      detail[i]=(1-ease(.70,1.27,nail))*ease(.22,.75,(z-tip[2])/nr);
      detail[i+1]=(1-ease(0,3.4,min(abs(y-a[1]+u*u*.017),abs(y-digit[1][1]+u*u*.012))))*weight*ease(4,12,abs(z-a[2]));
      detail[i+2]=ease(-28,12,v)*weight;
    }
    const target=new T.BufferGeometry();
    target.setIndex(geo.index);
    target.setAttribute('position',new T.BufferAttribute(flex,3));
    target.computeVertexNormals();
    geo.setAttribute('flex',target.getAttribute('position'));
    geo.setAttribute('flexNormal',target.getAttribute('normal'));
    geo.setAttribute('detail',new T.BufferAttribute(detail,3));
    return geo;
  }

  const vertexShader=`
    attribute vec3 flex, flexNormal, detail;
    uniform float curl, expand, wrist;
    varying vec3 vn,vp,skin,marks;
    void main(){
      vec3 p=mix(position,flex,curl);
      vec3 n=normalize(mix(normal,flexNormal,curl));
      float t=wrist*smoothstep(68.,145.,-p.y);
      mat2 joint=mat2(cos(t),sin(t),-sin(t),cos(t));
      p.yz=joint*(p.yz+vec2(93.,0.))-vec2(93.,0.);
      n.yz=joint*n.yz;
      skin=position;
      marks=detail;
      vec4 view=modelViewMatrix*vec4(p+n*expand,1.);
      vn=normalMatrix*n;
      vp=-view.xyz;
      gl_Position=projectionMatrix*view;
    }`;
  const fragmentShader=`
    uniform float alpha, expand, spark, guide, frost;
    varying vec3 vn,vp,skin,marks;
    void main(){
      float visibility=smoothstep(-315.,-100.,skin.y)*alpha;
      vec3 rimColor=mix(vec3(1.,.907,.617),vec3(.735,.951,1.),frost);
      if(guide>.5) visibility*=smoothstep(-175.,-62.,skin.y);
      if(expand>0.){
        gl_FragColor=guide>.5 ? vec4(rimColor,visibility*.99) : vec4(1.,.875,.58,visibility*.95);
        return;
      }
      vec3 n=normalize(vn), eye=normalize(vp);
      float fresnel=pow(1.-abs(dot(n,eye)),1.62);
      vec3 light=normalize(vec3(-.22,.94,.45));
      float fill=smoothstep(-.75,.93,dot(n,light));
      float gleam=pow(max(0.,dot(n,normalize(light+eye))),18.);
      vec3 c=mix(vec3(.125,.245,.265),vec3(.553,.79,.735),fill);
      c+=gleam*.24+marks.x*.17+marks.z*vec3(.17,.108,.035);
      c-=marks.y*.132;
      // Palm creases taper off towards their ends. Keep the dorsal side clear.
      float x=skin.x, y=skin.y;
      float heart=abs(y-(42.-x*.20+x*x*.003)) + max(0.,abs(x-15.)-45.);
      float head=abs(y-(15.-x*.30+x*x*.0011)) + max(0.,abs(x+9.)-48.);
      float life=abs(x+15.+(y+32.)*(y+32.)*.009) + max(0.,abs(y+19.)-47.);
      float crease=min(heart,min(head,life));
      c*=1.-.17*(1.-smoothstep(0.,2.8,crease))*smoothstep(7.,18.,-skin.z);
      c=mix(c,vec3(.7,1.,.96),fresnel*.87);
      c=mix(c,vec3(1.,.913,.642),smoothstep(.64,1.,fresnel));
      float cuff=abs(skin.y+129.-.0027*skin.x*skin.x);
      float inlay=max(1.-smoothstep(1.,2.,cuff),1.-smoothstep(.4,1.5,abs(cuff-7.)));
      float gem=abs(x)*.83+cuff;
      inlay=max(inlay,1.-smoothstep(1.,2.2,abs(gem-12.)));
      float line=abs(skin.y-spark);
      c+=vec3(.20,.24,.13)*exp(-line*.044);
      c=mix(c,vec3(1.,.89,.60),inlay*.92);
      if(guide>.5) {
        float trace=(1.-smoothstep(0.,2.6,crease))*smoothstep(6.,22.,-skin.z);
        float band=exp(-abs(skin.y-spark)*.075);
        float edge=smoothstep(.03,.99,fresnel);
        float fine=trace*.50+marks.z*.1+band*.23;
        vec3 glass=mix(vec3(.055,.24,.24),vec3(.10,.32,.45),frost);
        vec3 shade=mix(glass,rimColor,clamp(.07+edge*1.65+fine+gleam*.34,0.,1.));
        gl_FragColor=vec4(shade,visibility*clamp(.31+edge*.98+fine+gleam*.26,0.,1.));
        return;
      }
      gl_FragColor=vec4(c,visibility*min(1.,.685+.30*fresnel+.17*inlay+.11*gleam));
    }`;

  window.makeGuideHands = function makeGuideHands(canvas) {
    const T=window.THREE;
    const renderer = new T.WebGLRenderer({canvas,alpha:true,antialias:true,preserveDrawingBuffer:true});
    renderer.setClearColor(0,0);
    const scene=new T.Scene();
    const depth=1780;
    const camera=new T.PerspectiveCamera(360/PI*Math.atan(571/depth),2000/1142,20,4200);
    camera.position.z=depth;
    const geometry=makeSkin(T);
    const props={alpha:{value:1},curl:{value:0},spark:{value:0},wrist:{value:0},guide:{value:0},frost:{value:0}};
    const materials=[0,1,2].map(i=>new T.ShaderMaterial({
      vertexShader,fragmentShader,uniforms:{...props,expand:{value:i===1?1.9:0}},
      transparent:i!==0, depthWrite:i===0,colorWrite:i!==0,
      side:i===1?T.BackSide:T.FrontSide
    }));
    const hands=[-1,1].map(side=>{
      const hand=new T.Group();
      hand.userData.side=side;
      materials.forEach((m,i)=>{
        const obj=new T.Mesh(geometry,m);obj.frustumCulled=false;obj.renderOrder=i;
        hand.add(obj);
      });
      scene.add(hand);
      return hand;
    });
    function draw(name,phase,mode='original'){
      const t=clamp(phase);
      const push=name==='push',catching=name==='spring';
      const revised=mode!=='original',single=mode==='single';
      props.guide.value=revised?1:0;
      props.frost.value=catching?1:0;
      materials[1].uniforms.expand.value=revised?3.15:1.9;
      const rise=ease(0,.30,t), act=ease(.235,.60,t), hold=ease(.60,.83,t), leave=ease(.85,1,t);
      const fade=ease(.01,.24,t)*(1-leave);
      if(fade<=.001){renderer.clear();return;}
      props.alpha.value=fade;
      props.curl.value=push ? .49*(1-act)+.10 : .69-.58*act+(catching ? .27*ease(.46,.70,t) : 0);
      props.wrist.value=push ? -.77 : -.59;
      props.spark.value=-310+650*ease(.24,.80,t);
      hands[0].visible=!push&&!single;
      for(const hand of hands){
        const side=hand.userData.side;
        const x=push?1350+124*(1-act):1000+side*((single?335:catching?430:513)+90*(1-act)+25*(1-rise));
        const y=(push?660:(single?801:catching?815:895))+245*(1-rise)+(push?164:106)*(1-act)+50*leave-(catching?0:4*hold);
        const z=push?270-330*act:68-68*act;
        const k=1-z/depth;
        hand.position.set((x-1000)*k,(571-y)*k,z);
        const pitch=push ? -.22+.28*act : -1.34+.023*act+(catching ? .07 : 0);
        const roll=push ? .28-.152*act : .46+.02*act;
        const turn=push ? -.29+.23*act : PI-.089-.86*(1-ease(.12,.545,t));
        hand.rotation.set(pitch,side*turn,side*roll,'ZXY');
        const size=push?1.065:single?1.14:revised?.97:1.16;
        hand.scale.set(side*size,size,size);
      }
      renderer.render(scene,camera);
    }
    return {draw,dispose(){geometry.dispose(); materials.forEach(m=>m.dispose());renderer.dispose();}};
  };
})();

