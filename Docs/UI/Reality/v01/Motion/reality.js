// Render in a fixed 1920 by 1080 reference frame. No moving camera or reprojection.
(function (root) {
  const clip = x => Math.max(0,Math.min(1,x));
  function smooth(a,b,x){const u=clip((x-a)/(b-a));return u*u*(3-2*u)}
  const sq=x=>x*x;
  const heat=x=>Math.exp(-sq(x));
  function hash(x,y){
    let z=Math.imul(x,1207267)^Math.imul(y,703991);
    z=Math.imul(z^(z>>>15),-1640531527);return ((z^(z>>>11))>>>0)/4294967296;
  }
  function noise(x,y){
    const i=Math.floor(x),j=Math.floor(y);
    const a=smooth(0,1,x-i),b=smooth(0,1,y-j);
    return (1-b)*((1-a)*hash(i,j)+a*hash(i+1,j))+b*((1-a)*hash(i,j+1)+a*hash(i+1,j+1));
  }
  function makeScene(createCanvas,room,mask){
    const w=mask.width,h=mask.height,x0=960-w/2,y0=344;
    const stamp=createCanvas(w,h), pen=stamp.getContext('2d',{willReadFrequently:true});
    pen.drawImage(mask,0,0);
    const ink=pen.getImageData(0,0,w,h).data;
    const pixels=pen.createImageData(w,h),data=pixels.data;
    const field=[],sparks=[];
    let seed=12034;
    function random(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
    for(let i=0; i<ink.length; i+=4){
      if(ink[i+3]===0) continue;
      const x=(i/4)%w,y=Math.floor(i/4/w),dx=x-w/2;
      const mark=y<93, roll=dx/380+.5;
      const wav=.57*(noise(x/29,y/23)-.5)+.26*(noise(x/10,y/13)-.5)+.17*(noise(x/4,y/3)-.5);
      const arrive=mark ? .055+roll*.55+.115*wav : .24+roll*.69+.19*wav;
      const leave=2.59+.82*roll+.26*wav+.052*(random()-.5)-.0007*(y-107);
      const tone=(mark?0.82:0.18)+.09*wav+.075*Math.sin(x*.033+y*.057);
      const alpha=ink[i+3]/255;
      field.push({i,alpha,arrive,leave,tone,mark});
      if(alpha<.16)continue;
      function add(exit){
        const wind=random(),depth=Math.pow(random(),2.6);
        const life=(exit?.42:.24)+(exit?.59:.30)*random();
        sparks.push({exit,x:x0+x+random()-.5,y:y0+y+random()-.5,
          birth:exit ? leave+.015*random() : arrive-.025,
          life,size:.45+1.50*depth,depth,heat:random(),phase:random()*6.28,
          vx:(exit?68:44)+(exit?156:72)*wind,vy:-(exit?24:7)-random()*(exit?94:34),
          turn:random()*5+3, side:(random()-.5)*54,alpha});
      }
      if(random()<.225)add(true);
      if(random()<.054)add(false);
    }
    const halo=createCanvas(64,64),hc=halo.getContext('2d'),grad=hc.createRadialGradient(32,32,0,32,32,32);
    grad.addColorStop(0,'#ffe1a8');grad.addColorStop(.14,'rgba(255,172,77,.57)');
    grad.addColorStop(.41,'rgba(255,121,33,.17)');grad.addColorStop(1,'rgba(255,107,34,0)');
    hc.fillStyle=grad;hc.fillRect(0,0,64,64);
    function glow(g,x,y,a,rx,ry=rx){g.globalAlpha=clip(a);g.drawImage(halo,x-rx,y-ry,rx*2,ry*2)}
    function strokes(g,t){
      for(const p of field){
        const d=t-p.arrive, e=t-p.leave;
        const fade=smooth(-.075,.205,d)*(1-smooth(-.044,.043,e));
        const hot=(d<.4?heat((d-.037)/.084):0)+(e>-.26?heat((e+.025)/.066):0);
        const i=p.i;
        data[i]=255; data[i+1]=252-31*p.tone-70*hot;
        data[i+2]=241-89*p.tone-111*hot;
        data[i+3]=255*p.alpha*fade;
      }
      pen.putImageData(pixels,0,0);
      g.save();
      // A narrow shadow preserves fine strokes without a rectangular backplate.
      g.shadowColor='rgba(12,8,6,0.93)';g.shadowBlur=6;g.shadowOffsetY=1.5;
      g.drawImage(stamp,x0,y0);
      g.restore();
    }
    function drift(g,t){
      g.save();g.globalCompositeOperation='lighter';g.lineCap='round';
      for(const p of sparks){
        const dt=t-p.birth; if(dt<=0||dt>=p.life)continue;
        const u=dt/p.life,h=p.phase+p.turn*dt;
        const x=p.x+dt*(p.vx+dt*45+Math.sin(h)*p.side);
        const y=p.y+dt*(p.vy-61*dt+23*Math.cos(h)+13*Math.sin(p.phase+dt*11));
        const twinkle=.79+.18*Math.cos(2*h)+.10*Math.sin(3.31*h);
        const a=p.alpha*smooth(0,.036,dt)*(1-smooth(.12,1,u))*twinkle*(.45+.55*p.depth)*(p.exit?1:.74);
        if(a<.024)continue;
        const size=(1-.56*u)*p.size;
        const hot=p.heat*(1-u);
        if(p.depth>.47&&p.heat>.27)glow(g,x,y,a*.56,size*5);
        g.globalAlpha=clip(a);
        g.strokeStyle=hot>.68?'#fff2c8':hot>.36?'#ffae56':hot>.14?'#fa6b20':'#8e5431';
        g.lineWidth=1.46*size;g.beginPath();g.moveTo(x,y);g.lineTo(x-.008*p.vx,y-.008*(p.vy-115*dt));g.stroke();
      }
      if(t>=0 && t<.78){
        const u=clip((t-.055)/.55), x=770+380*u, y=y0+66;
        const a=smooth(0,.12,t)*(1-smooth(.49,.675,t));
        glow(g,x,y,a*.68,50,9);glow(g,x,y,a*.89,11,14);
      }
      // One last glint on the point of the sun at rest.
      const a=heat((t-.685)/.21);
      if(a>.003){glow(g,960,y0+29,.58*a,18,21);glow(g,960,y0+29,.42*a,48,4)}
      g.restore();
    }
    function location(g,t){
      if(t<-.04||t>4.6)return;
      g.save();
      g.translate(960,472);g.scale(452,175);
      const shade=g.createRadialGradient(0,0,0,0,0,1);
      shade.addColorStop(0,'rgba(15,11,8,.33)');shade.addColorStop(.47,'rgba(21,14,10,.21)');shade.addColorStop(1,'rgba(22,15,9,0)');
      g.fillStyle=shade;g.globalAlpha=smooth(-.04,.58,t)*(1-smooth(2.49,3.61,t));g.fillRect(-1,-1,2,2);g.restore();
      if(t<3.6)strokes(g,t);
      if(t<1.62||t>2.46)drift(g,t);
    }
    // Uniform opening or a soft, delayed falloff at the periphery. Both end on the same frame.
    function draw(g,time,kind='soft',duration=2.6){
      g.save();g.fillStyle='black';g.fillRect(0,0,1920,1080);
      if(time>0){
        g.drawImage(room,0,0,1920,1080);
        if(time<duration){
          const u=time/duration;
          if(kind==='even'){g.fillStyle='rgba(0,0,0,'+(1-smooth(0,1,u))+')'}
          else {
            const veil=g.createRadialGradient(960,515,0,960,515,1130);
            for(let k=0;k<=36;k++){
              const r=k/36, lag=.42*smooth(.025,1,r);
              veil.addColorStop(r,'rgba(0,0,0,'+(1-smooth(lag,.58+lag,u))+')');
            }
            g.fillStyle=veil;
          }
          g.fillRect(0,0,1920,1080);
        }
        location(g,time-duration-.35);
      }
      g.restore();
    }
    return {draw,location};
  }
  root.makeSunForgeScene=makeScene;
})(globalThis);

