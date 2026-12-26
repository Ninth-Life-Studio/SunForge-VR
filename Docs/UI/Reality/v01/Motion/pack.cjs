// Create an offline review page without depending on an installed font or project folders.
const path=require('node:path'),fs=require('node:fs');
const dir=path.dirname(__dirname);
function read(name){return fs.readFileSync(path.join(dir,name),'utf-8')}
function inline(name,mime){return 'data:'+mime+';base64,'+fs.readFileSync(path.join(dir,name)).toString('base64')}
const music=['A-Window','B-Echo','C-Halo'].map(n=>inline('Audio/'+n+'.mp3','audio/mpeg'));
let js=read('Motion/review.js')
 .replace("new Audio('Audio/'+file+'.mp3')","new Audio(embeddedMusic[i])")
 .replace("load('Room.png')",()=> 'load("'+inline('Room.png','image/png')+'")')
 .replace('确认整个预览目录已保留，或打开下方的 MP4','尝试使用桌面浏览器打开本地文件');
const one=read('index.html')
 .replace('<link rel="stylesheet" href="Motion/review.css">',()=>'<style>'+read('Motion/review.css')+'</style>')
 .replace('../../../Opening/v01/SunForge-Opening.mp4',()=>inline('../../../Opening/v01/SunForge-Opening.mp4','video/mp4'))
 .replace(/<a class="export".*?<\/a>/,'<div class="export">悬炉铸日<span>离线试听版 &nbsp; 01</span></div>')
 .replace(/<script src="Motion\/([^"]+)"><\/script>/g,(_,f)=>'<script>'+(f==='review.js'?'const embeddedMusic='+JSON.stringify(music)+';\n'+js:read('Motion/'+f))+'</script>');
fs.writeFileSync(process.argv[2],one,{flag:'wx'});

