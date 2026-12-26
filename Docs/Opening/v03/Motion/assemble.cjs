'use strict';

const path = require('node:path');
const {execFileSync} = require('node:child_process');
const {black,credits,duration,lead,fps} = require('./timing.cjs');
const musicLength = duration - lead/fps;
const work = process.env.SUNFORGE_WORK;
if (!work) throw new Error('Set SUNFORGE_WORK to the directory containing credits.mp4');

const here = path.resolve(__dirname, '..');
const v01 = path.resolve(here, '../v01');
const music = path.resolve(here, '../../UI/Reality/v01/Audio/A-Window.wav');
const output = path.join(here, 'SunForge-Credits-Review.mp4');

// At 60 fps the music starts on frame 468 and the first credit on frame 558.
const filters = [
  '[0:v]trim=end_frame=180,setpts=PTS-STARTPTS,setsar=1[studio]',
  '[1:v]trim=start_frame=12:end_frame=300,setpts=PTS-STARTPTS,setsar=1[logo]',
  `color=black:s=1920x1080:r=60,trim=end_frame=${black},format=yuv420p,setsar=1[black]`,
  `[2:v]trim=end_frame=${credits},setpts=PTS-STARTPTS,setsar=1[credits]`,
  '[studio][logo][black][credits]concat=n=4:v=1:a=0,settb=1/60,setpts=N[v]',
  '[0:a]atrim=end=7.8,asetpts=PTS-STARTPTS,afade=t=out:st=7.3:d=0.5[sfx]',
  `[3:a]atrim=end=${musicLength},asetpts=PTS-STARTPTS,volume=-4dB,afade=t=out:st=${musicLength-1}:d=1[window]`,
  '[sfx][window]concat=n=2:v=0:a=1[a]'
];

execFileSync(process.env.SUNFORGE_FFMPEG || 'ffmpeg', [
  '-hide_banner', '-v', 'error', '-y',
  '-i', path.join(v01, 'SunForge-Opening.mp4'),
  '-i', path.join(v01, 'SunForge-Logo.mp4'),
  '-i', path.join(work, 'credits.mp4'), '-i', music,
  '-filter_complex', filters.join(';'), '-map', '[v]', '-map', '[a]',
  '-fps_mode', 'passthrough', '-enc_time_base:v', '1:60',
  '-c:v', 'libx264', '-preset', 'fast', '-crf', '13', '-g', '60', '-threads:v', '9',
  '-pix_fmt', 'yuv420p', '-colorspace', 'bt709', '-color_primaries', 'bt709', '-color_trc', 'bt709',
  '-c:a', 'aac', '-ar', '48000', '-b:a', '256k', '-movflags', '+faststart', output
], {stdio: 'inherit', windowsHide: true});
