'use strict';

// The review movie contains the retired music. Retain only its approved
// video bitstream. UE starts the separate score from the film clock.
const path = require('node:path');
const fs = require('node:fs');
const {execFileSync} = require('node:child_process');
const {duration} = require('./timing.cjs');
const base = path.resolve(__dirname, '..');
const dest = path.resolve(base, '../../../Content/Movies/SunForgeVR/Opening.mp4');
const temp = path.resolve(base, '../../../Saved/Opening-Credits-Game.mp4');
fs.mkdirSync(path.dirname(temp), {recursive:true});
fs.mkdirSync(path.dirname(dest), {recursive:true});
execFileSync(process.env.SUNFORGE_FFMPEG || 'ffmpeg', [
  '-nostdin','-hide_banner','-loglevel','error','-y',
  '-i',path.join(base,'SunForge-Credits-Review.mp4'),
  '-i',path.resolve(base,'../v01/SunForge-Opening.mp4'),
  '-filter_complex',`[1:a]atrim=end=7.8,asetpts=PTS-STARTPTS,afade=t=out:st=7.3:d=0.5,apad=whole_dur=${duration}[sfx]`,
  '-map','0:v:0','-map','[sfx]','-map_metadata','-1',
  '-c:v','copy','-c:a','aac','-ar','48000','-b:a','256k','-movflags','+faststart',temp
], {stdio:'inherit',windowsHide:true});
fs.renameSync(temp, dest);
console.log('Updated ' + dest);
