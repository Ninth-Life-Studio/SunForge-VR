// All geometry is in the 2000 x 1142 reference plane. Each instance has its own SVG definitions.
function renderOverlay(skin, scene, phase, id, play = false) {
  const m = design.metrics, t=design.options[skin], s=shots[scene];
  const {surface, edge, active} = t;
  const jade=skin==='A', paper=skin==='B', light=skin==='C';
  const cold=scene==='spring', push=scene==='push', hold=phase==='hold', demo=phase==='demo', done=phase==='done';
  const cue=['hint','demo','hold'].includes(phase);
  const color=hold?active:edge, ink=paper?t.text:t.text;
  const stops=(colors)=>colors.map((c,i)=>`<stop offset="${i/(colors.length-1)}" stop-color="${c}"/>`).join('');
  const defs=`<defs>
    <linearGradient id="brass" x2="0" y2="1">${stops(['#fff2bc','#bf8241','#ffe4a6','#f0be76','#8d5b32','#ffe9ae'])}</linearGradient>
    <linearGradient id="stone" x2="0.1" y2="1">${stops(['#376458','#164746',surface,'#0d272b','#174841'])}</linearGradient>
    <linearGradient id="wash" x2="0.2" y2="1">${stops(['#e2cdab','#f7edd6','#f0e1c1','#e1c9a5'])}</linearGradient>
    <linearGradient id="mist"><stop stop-color="${surface}" stop-opacity="0"/><stop offset=".22" stop-color="${surface}" stop-opacity=".9"/><stop offset=".5" stop-color="${surface}"/><stop offset=".78" stop-color="${surface}" stop-opacity=".9"/><stop offset="1" stop-color="${surface}" stop-opacity="0"/></linearGradient>
    <radialGradient id="bg"><stop stop-color="#03101b" stop-opacity=".93"/><stop offset=".58" stop-color="#06121b" stop-opacity=".6"/><stop offset="1" stop-color="#05121e" stop-opacity="0"/></radialGradient>
    <radialGradient id="gleam"><stop stop-color="${color}" stop-opacity=".65"/><stop offset="1" stop-color="${color}" stop-opacity="0"/></radialGradient>
    <filter id="down" x="-50%" y="-75%" width="200%" height="260%"><feDropShadow dx="0" dy="5" stdDeviation="6" flood-color="#021112" flood-opacity=".78"/></filter>
    <filter id="glow" x="-100%" y="-100%" width="300%" height="300%"><feGaussianBlur stdDeviation="5" result="g"/><feMerge><feMergeNode in="g"/><feMergeNode in="g"/><feMergeNode in="SourceGraphic"/></feMerge></filter>
    <filter id="rough" x="-15%" y="-25%" width="130%" height="150%"><feTurbulence type="fractalNoise" baseFrequency=".067 .18" numOctaves="3" seed="4" result="noise"/><feDisplacementMap in="SourceGraphic" in2="noise" scale="13" xChannelSelector="R" yChannelSelector="G"/></filter>
    <filter id="grain"><feTurbulence type="fractalNoise" baseFrequency=".31" numOctaves="3" stitchTiles="stitch"/><feColorMatrix type="saturate" values="0"/></filter>
  </defs>`;
  const mirror=(part)=>part+`<g transform="scale(-1 1)">${part}</g>`;
  const star=(x,y,r,fill)=>`<path transform="translate(${x} ${y}) scale(${r/10})" fill="${fill}" stroke="none" d="M-11 0Q-1 -1 0 -14Q1 -1 11 0Q1 1 0 14Q-1 1 -11 0"/>`;
  const gold='url(#brass)';
  const disc=(x,y,r,fill,stroke='none',w=2)=>`<circle cx="${x}" cy="${y}" r="${r}" fill="${fill}" stroke="${stroke}" stroke-width="${w}"/>`;
  function panel() {
    const w=push?356:318;
    if(jade) {
      // A bronze clasp at each end. The pattern repeats the scrolls on the furnace.
      const frame=`M${-w+46} -58 H${w-46} l11 11 h25 q1 22 23 25 v44 q-22 3 -23 25 h-25 l-11 11 H${-w+46} l-11 -11 h-25 q-1 -22 -23 -25 v-44 q22 -3 23 -25 h25 Z`;
      const end=`<g transform="translate(${w-18} 0)">
        <path d="M-50 -46 h14 q9 14 19 14 h13 q2 13 15 16 v32 q-13 3 -15 16 h-13 q-10 0 -19 14 h-14" stroke="${gold}" stroke-width="2.5" fill="none"/>
        <path d="M-17 0 C-24 -28 -49 -28 -52 -13 C-55 2 -35 4 -36 -8 C-37 -13 -44 -14 -45 -8 M-17 0 C-24 28 -49 28 -52 13 C-55 -2 -35 -4 -36 8 C-37 13 -44 14 -45 8" stroke="${gold}" stroke-width="2.8" fill="none"/>
        <rect x="-15" y="-8" width="16" height="16" transform="rotate(45 -7 0)" fill="#4b6049" stroke="${gold}" stroke-width="3"/>
        ${disc(-7,0,4,'#a7f7d7')}
      </g>`;
      return `<g filter="url(#down)"><path d="${frame}" fill="#0a1f21" stroke="#553414" stroke-width="9"/><path d="${frame}" fill="url(#stone)" stroke="${gold}" stroke-width="4"/>
        <path d="${frame}" fill="none" stroke="#d8ca8a" stroke-width="1.6" transform="scale(.974 .86)" opacity=".74"/>
        <rect x="${-w+49}" y="-38" width="${w*2-98}" height="76" filter="url(#grain)" opacity=".085" style="mix-blend-mode:screen"/>
        ${mirror(end)}${mirror(`<path d="M 10 -59 h${w-59} l7 7 H15 Z" fill="${gold}" opacity=".45"/>`)}
        <path d="M-35 -58 Q-14 -59 -7 -66 L0 -73 L7 -66 Q14 -59 35 -58 Q17 -56 0 -45 Q-17 -56 -35 -58Z" fill="#153e3c" stroke="${gold}" stroke-width="2.5"/>
        ${star(0,-59,7,'#ffedaf')}${star(0,58,6,'#ffe0a3')}</g>`;
    }
    if(paper){
      const bar=`M-375 -31 l46 -9 -31 -8 68 -3 127 2 95 -5 128 4 158 -4 105 2 53 6 -18 7 35 6 -43 13 10 5 -4 11 30 7 -25 13 -9 13 21 6 -67 5 14 6 -84 6 -95 -3 -178 5 -150 -5 -98 3 -78 -4 30 -5 -49 -10 38 -3 -13 -8 9 -10 -32 -7 39 -12 -11 -13 Z`;
      return `<g transform="scale(${push?1.09:1} 1)">
      <g filter="url(#down)"><path d="${bar}" fill="url(#wash)" filter="url(#rough)"/></g>
      <path d="M-381 -51 Q-254 -63 -47 -56 Q-303 -56 -381 -51 M-202 56 Q180 63 334 48 Q214 66 -202 56" fill="#f5e3be"/>
      <rect x="-280" y="-35" width="560" height="70" filter="url(#grain)" opacity=".28" style="mix-blend-mode:multiply"/>
      <g transform="translate(259 0) rotate(5)"><rect x="-20" y="-26" width="40" height="52" rx="6" fill="#a43622"/><path d="M-15 -21 H15 V21 H-15Z M-9 -14 V14 H9 V-14Z M-9 -1 H3" fill="none" stroke="#f7dfb1" stroke-width="3"/></g>
      <g fill="#58432a"><circle cx="-305" cy="-14" r="4"/><circle cx="-292" cy="-13" r="2"/><circle cx="-281" cy="15" r="3"/></g></g>`;
    }
    return `<g>
      <ellipse rx="515" ry="87" fill="url(#bg)"/><rect x="-438" y="-51" width="876" height="102" fill="url(#mist)"/>
      ${mirror(`<g stroke="${edge}" fill="none">
        <path d="M12 49 C180 51 295 49 395 17 M264 -44 Q351 -41 397 -3" opacity=".76" stroke-width="2.4"/>
        <path d="M100 56 C229 62 340 22 410 22 M310 -51 L345 -49" opacity=".65" stroke-width="1.6"/>
        <path d="M307 -9 l9 9 -9 9" stroke-width="3"/>
        <path d="M333 -9 l9 9 -9 9" stroke-width="3" opacity=".5"/>
      </g>`)}
      ${star(0,49,8,'#d8ffff')}<path d="M-353 -38 Q0 -65 353 -38" stroke="${edge}" opacity=".56" stroke-width="1.8" fill="none"/></g>`;
  }

  function hand(x,y,flip) {
    const goldLine=jade?gold:color;
    const palm=push ?
      'M-24 54 Q-25 42 -31 30 L-55 -6 Q-60 -18 -50 -19 Q-45 -20 -39 -12 L-27 1 L-29 -41 Q-28 -55 -16 -51 L-11 -17 L-12 -62 Q-10 -73 1 -69 Q5 -67 6 -62 L7 -20 L11 -54 Q12 -65 21 -62 Q28 -60 27 -51 L26 -14 L32 -37 Q36 -45 42 -43 Q48 -42 47 -33 L44 10 Q43 28 31 43 L30 54Z' :
      'M-74 10 Q-49 7 -36 -10 Q-20 -27 -5 -26 L30 -25 Q42 -24 37 -14 Q35 -9 24 -8 L10 -5 Q34 0 42 -3 L72 -18 Q82 -20 83 -12 Q83 -9 80 -6 L49 20 Q44 24 30 27 L-14 32 L-39 48 L-69 44 Z';
    const detail=push?'M-26 1 Q-4 9 0 30 M-16 -5 Q3 -9 26 -3 M26 4 Q7 9 3 24' :
       'M-9 4 Q24 11 42 6 L73 -10 M-61 8 L-34 40 M-41 -2 Q-26 -5 -17 4';
    const handInk=paper?'#2b302b':t.text;
    const R=85;
    const arc=hold?`<circle r="${R}" transform="rotate(-90)" stroke="${active}" stroke-width="7" stroke-linecap="round" fill="none" pathLength="100" stroke-dasharray="100" stroke-dashoffset="38" filter="url(#glow)">${play?`<animate attributeName="stroke-dashoffset" from="100" to="0" dur="${s.duration}s" fill="freeze"/>`:''}</circle>`:'';
    const particles=jade ?`${star(-76,-28,5,'#ffdf9a')}${star(65,41,5,'#ffeab3')}${star(-63,48,3,'#f9d78e')}`:'';
    const shell=jade?`${disc(0,0,82,'#0e3538',gold,3)}${disc(0,0,74,'#164441','#bb9f60',1.4)}
     <g stroke="${gold}" stroke-width="3" fill="none"><path d="M-89 2A89 89 0 0 1 -26 -85 M89 2A89 89 0 0 0 26 -85 M-59 67Q0 113 59 67"/></g>
     ${star(0,82,6,'#ffdf96')}`:paper?`<path d="M27 -77 Q-33 -102 -71 -48 C-117 22 -45 117 38 76 Q100 44 80 -33 Q65 -67 30 -81Z" fill="url(#wash)" filter="url(#rough)"/>
     <path d="M-14 -81 A81 81 0 1 0 40 -70 A85 85 0 1 1 -14 -81 M-77 42 Q-49 98 15 84Q-37 91 -77 42" fill="#201b17"/>
     <circle cx="76" cy="48" r="6" fill="${edge}"/>`:
      `<circle r="85" fill="url(#bg)"/><ellipse rx="100" ry="55" stroke="${edge}" stroke-width="1.9" opacity=".66" transform="rotate(-30)" fill="none"/>
       <circle r="81" fill="#0a2935" fill-opacity=".69" stroke="${edge}" stroke-dasharray="98 15 6 8" stroke-width="3.5"/>${star(72,-39,7,t.text)}`;
    const move=demo?`<animateTransform attributeName="transform" type="translate" values="0 8;0 -10;0 -10;0 8" dur="1.65s" repeatCount="indefinite"/>`:'';
    const glyph=`<g transform="translate(0 ${push?5:12}) scale(${push?.74:.78})">
      ${!push?`<path d="M8 -2L52 -21 Q71 -36 75 -15 M28 -2L57 -23 Q69 -34 74 -16" fill="${paper?'#f7ead2':surface}" stroke="${handInk}" stroke-width="4"/>`:''}
      <path d="${palm}" stroke="${handInk}" stroke-width="4.5" fill="${paper?'#eee2c6':surface}"/>
      <path d="${detail}" stroke="${handInk}" stroke-width="3" fill="none"/>
      </g>`;
    return `<g transform="translate(${x} ${y}) scale(${flip?-1:1} 1)" stroke-linejoin="round" stroke-linecap="round"><g filter="url(#down)">${shell}</g>
     <g>${move}${glyph}
      ${!push?`<path d="M0 -17V-55 M-13 -41L0 -55L13 -41" stroke="${goldLine}" stroke-width="5.2" fill="none"/>`:''}
     </g>${particles}${arc}</g>`;
  }
  const cueY=cold?1041:1018, subY=cold?813:899;
  const font=(f,w,sz)=>`style='font-family:${f};font-weight:${w};font-size:${sz}px'`;
  const cueWidth=push?510:470;
  let action='', subtitle='', object='';
  if(cue){
    const label = hold ? (push?'稳住，别动':'先别动') : s.cue;
    action=`<g transform="translate(1000 ${cueY})">
      ${panel()}
      <text text-anchor="middle" x="${paper?-18:0}" y="${paper?18:17}" letter-spacing="${t.spacing}" fill="${ink}" ${font(t.font,t.weight,t.size)}>${label}</text>
      ${push?'':hand(-cueWidth,0,false)}${hand(cueWidth,0,!push)}
    </g>`;
  }
  const line=phase==='talk'?s.line:demo?s.speech:phase==='lost'?'我看不见你的手了，你把手往前伸一点儿。':'';
  if(line){
    const npc=line.startsWith('“'), fmt=npc?m.dragon:m.system;
    subtitle=`<g transform="translate(1000 ${subY})"><ellipse rx="${line.length*27+118}" ry="64" fill="url(#bg)" opacity=".89"/>
     <text text-anchor="middle" y="16" ${font(fmt.face,npc?700:600,fmt.size)} fill="${fmt.color}" stroke="${m.captionOutline}" stroke-width="${m.outlineWidth*2}" paint-order="stroke" stroke-linejoin="round" letter-spacing="1">${line}</text></g>`;
  }
  if(push && phase!=='clean' && phase!=='lost'){
    const complete=done?'#ffffde':'#fff5d0';
    object=`<g transform="translate(1008 609)" fill="none">
       <ellipse rx="149" ry="164" stroke="#a0fff8" stroke-width="13" opacity=".36" filter="url(#glow)"/>
       <ellipse rx="148" ry="164" stroke="${complete}" stroke-width="7" stroke-dasharray="${done?'none':'791 200'}" transform="rotate(24)" filter="url(#glow)"/>
       <ellipse rx="144" ry="161" stroke="${complete}" stroke-width="3" stroke-dasharray="${done?'none':'760 210'}" transform="rotate(31)"/>
       ${!done?`<path d="M127 -79 Q175 -5 131 73" stroke="#ffcd6a" stroke-width="${cue?9:4}" filter="url(#glow)"/>
       ${cue?`<path stroke="#ffdd87" stroke-width="6" d="M 351 23 Q275 46 181 -3 M202 -12 L181 -3 L193 16" stroke-linejoin="round" stroke-linecap="round" filter="url(#down)"/>`:''}`:''}</g>`;
  }
  if(scene==='forge' && (phase==='talk'||done)){
    object=`<g transform="translate(1009 605)">
      <ellipse rx="198" ry="100" fill="url(#bg)"/>
      <path d="M-95 -40H95 M-95 40H95" stroke="${paper?'#f9de9a':edge}" stroke-width="2"/>
      ${star(0,40,5,'#ffffdc')}${star(0,-40,5,'#ffffdc')}
      <text ${font(t.font,t.weight,38)} text-anchor="middle" y="13" fill="#fff4d8">${done?s.finish:'第 20000 号'}</text></g>`;
  }
  if(done && cold) object=`<ellipse cx="996" cy="961" rx="350" ry="95" fill="url(#gleam)" opacity=".55"/>`;
  const ui=`<svg viewBox="0 0 2000 1142" xmlns="http://www.w3.org/2000/svg" role="img" aria-label="${s.place}，${t.name}，${phases.find(x=>x[0]===phase)[1]}">${defs}${object}${subtitle}${action}</svg>`;
  return ui.replaceAll('id="','id="'+id+'-').replaceAll('url(#','url(#'+id+'-');
}
