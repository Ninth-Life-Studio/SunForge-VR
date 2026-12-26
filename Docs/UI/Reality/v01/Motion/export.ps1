# Offline review export. Keeps the game movie untouched.
[CmdletBinding()]
param([string]$FFmpeg = 'ffmpeg', [string]$Output, [ValidateSet('even','soft')][string]$Fade = 'even',
      [ValidateSet('A-Window','B-Echo','C-Halo')][string]$Music='A-Window',[switch]$AfterCredits)
$ErrorActionPreference='Stop'
$dir=Split-Path -Parent $PSScriptRoot
if(!$Output){ $Output=Join-Path $dir 'Reality-v01.mp4' }
$work=Join-Path $env:TEMP ('SF-MR-'+[guid]::NewGuid().ToString('N'))
$intro=Join-Path $dir '..\..\..\Opening\v01\SunForge-Opening.mp4'
$previous=$env:SUNFORGE_FFMPEG
try{
  $env:SUNFORGE_FFMPEG=$FFmpeg
  & node "$PSScriptRoot/render.cjs" $work $Fade video
  if($LASTEXITCODE -ne 0){ throw 'Scene render failed' }
  $delay=if($AfterCredits){11500}else{7100}
  $mix="[0:v][1:v]concat=n=2:v=1:a=0[v];[2:a]volume=-4dB,adelay=${delay}:all=1,afade=t=out:st=18.65:d=1.85[m];[0:a][m]amix=inputs=2:normalize=0,atrim=end=20.5[a]"
  & $FFmpeg -v error -n -i $intro -i "$work/$Fade.mp4" -i "$dir/Audio/$Music.wav" -filter_complex $mix -map '[v]' -map '[a]' -t 20.5 -r 60 -colorspace bt709 -c:v libx264 -preset fast -crf 15 -pix_fmt yuv420p -threads 8 -c:a aac -b:a 256k -movflags +faststart $Output
  if($LASTEXITCODE -ne 0){ throw 'Review export failed' }
} finally {
  $env:SUNFORGE_FFMPEG=$previous
}

