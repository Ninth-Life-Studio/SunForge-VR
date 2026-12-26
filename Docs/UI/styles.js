// 候选方案。仅用于界面选型，无 UE 运行时依赖。
const design = {
  selected: null,
  metrics: {
    referenceWidth: 2000, referenceHeight: 1142,
    cueAngleBelowHorizon: 15, idleSeconds: 4, demoSeconds: 8,
    system: { face: '"Source Han Sans CN","Microsoft YaHei",sans-serif', size: 46, color: '#FFFFFF' },
    dragon: { face: '"Noto Serif SC","Songti SC",SimSun,serif', size: 48, color: '#FFDF99' },
    captionOutline: '#10191F', outlineWidth: 4
  },
  options: {
    A: {
      name:'青玉嵌金', font:'"Noto Serif SC","Songti SC",SimSun,serif', type:'宋体', weight:700, size:54, spacing:4,
      surface:'#113B3B', edge:'#EBC582', text:'#FFF1CC', active:'#91F4DA',
      words:'玉简、云纹、金边', note:'让提示条看起来像悬炉上的一块玉饰。手到位时，掌印外圈的金线逐渐合拢。'
    },
    B: {
      name:'纸墨朱印', font:'KaiTi,"Kaiti SC","Noto Serif SC",serif', type:'楷体', weight:600, size:57, spacing:3,
      surface:'#F3E7C7', edge:'#B5442F', text:'#252C2A', active:'#276557',
      words:'宣纸、墨线、朱印', note:'一笔纸白托住墨字，末端盖一枚日印。手到位时，淡墨沿掌印外侧慢慢洇开。'
    },
    C: {
      name:'玄磁光轨', font:'"Source Han Sans CN","Microsoft YaHei",sans-serif', type:'黑体', weight:600, size:52, spacing:3,
      surface:'#0A2330', edge:'#70E2E1', text:'#F1FDFF', active:'#FFDB91',
      words:'磁力线、光弧、留白', note:'只在字下留一层薄雾，两侧的光丝连接掌印。手到位时，弧线沿着掌印亮起。'
    }
  }
};
const shots = {
  forge: {
    name:'00　抬掌', place:'天宫 · 铸日台', image:'forge', cue:'抬起手，手心朝上',
    line:'哎，你来啦！欢迎来到天宫。', speech:'你把手抬起来，手心朝上。',
    duration:0.8, finish:'悬炉 · 器样', rule:'单手或双手掌心向上，保持 0.8 秒。'
  },
  spring: {
    name:'01　接火', place:'人间 · 寒渊洞', image:'spring', cue:'手摊开，接住火种',
    line:'“手伸过来。就剩这九颗火种了。”', speech:'你把手放在火种下面，等它落下来。',
    duration:0.8, finish:'', rule:'手放在火种下方，保持 0.8 秒。单手也能接。'
  },
  push: {
    name:'04　扶火', place:'天宫 · 铸日台', image:'forge', cue:'对准暗处，推到金线',
    line:'“右边暗下去那块儿，看见了吗？”', speech:'“对着右边那块暗的地方，慢慢往前推。”',
    duration:2, finish:'', rule:'右掌前送，停稳 2 秒。手抖时暂停计时，进度保留。'
  }
};
const phases = [
  ['clean','原画'], ['talk','对白'], ['hint','4 秒提示'], ['demo','8 秒演示'],
  ['hold','保持中'], ['done','完成'], ['lost','追踪中断']
];
