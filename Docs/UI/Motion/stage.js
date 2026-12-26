'use strict';
// Review plate. Only the transparent object painter in motion.js is used in the game composition.
window.createMotionStage=async function(canvas){
  const [atlas,forge,spring]=await Promise.all([
    getArt('../Approved/Items-v1/rewards.png'),getArt('../reference/forge.jpg'),getArt('../reference/spring.jpg')
  ]);
  await Promise.all(['600 30px "Noto Serif SC"','700 71px "Noto Serif SC"'].map(f=>document.fonts.load(f,'天宫人间获得悬炉器样九点火种').catch(()=>{})));
  const ctx=canvas.getContext('2d',{alpha:false}),render=itemMotion.makePainter(atlas);
  const backdrop=texture(2000,1142),bg=backdrop.getContext('2d',{alpha:false});
  for(const cold of [false,true]){
    bg.save();bg.translate(0,cold?571:0);
    const grad=bg.createRadialGradient(1000,304,68,1000,280,1135);
    const colors=cold?['#1b3952','#10273c','#081725']:['#805a36','#523826','#291f1e'];
    colors.forEach((s,i)=>grad.addColorStop(i*.5,s));
    bg.fillStyle=grad;bg.fillRect(0,0,2000,571);
    const color=cold?'#b1d9ef':'#efd3a2';
    bg.fillStyle=color;bg.font='600 30px "Noto Serif SC",SimSun,serif';
    bg.textBaseline='middle';bg.fillText(cold?'人间   ·   霜花凝结':'天宫   ·   白金卷云',78,65);
    const rule=bg.createLinearGradient(352,0,515,0);
    rule.addColorStop(0,color+'99');rule.addColorStop(1,color+'00');
    bg.fillStyle=rule;bg.fillRect(349,65,175,1.4);star(bg,344,65,5,color,.85);
    bg.restore();
  }
  function draw(mode,t){
    ctx.save();ctx.scale(canvas.width/2000,canvas.height/1142);
    if(mode==='pair'){
      ctx.drawImage(backdrop,0,0);
      for(const cold of [false,true]){
        const y=cold?571:0;
        ctx.save();ctx.beginPath();ctx.rect(0,y,2000,571);ctx.clip();
        ctx.translate(1000,y+(cold?288:303));ctx.scale(1.28,1.28);
        render(ctx,cold?'spring':'forge',t,true);ctx.restore();
      }
    }else{
      ctx.drawImage(mode==='spring'?spring:forge,0,0,2000,1142);
      render(ctx,mode,t);
    }
    ctx.restore();
  }
  return {draw};
};
