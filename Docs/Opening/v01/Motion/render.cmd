@echo off
setlocal
rem Use a VS x64 Developer Command Prompt with cl, Node.js, @napi-rs/canvas and FFmpeg available.
pushd "%~dp0.."
if not defined SUNFORGE_WORK set "SUNFORGE_WORK=%TEMP%\SunForge-Opening-v01"
if not defined SUNFORGE_FFMPEG set "SUNFORGE_FFMPEG=ffmpeg"
if not exist "%SUNFORGE_WORK%" mkdir "%SUNFORGE_WORK%"
node Motion\layout.cjs || goto fail
cl.exe /EHsc /O2 /fp:fast /arch:AVX2 /std:c++17 /utf-8 /nologo /Fe:"%SUNFORGE_WORK%\forge.exe" /Fo:"%SUNFORGE_WORK%\forge.obj" "Motion\title.cpp" || goto fail
node Motion\encode.cjs || goto fail
node Motion\mix.cjs || goto fail
set "DEST=%CD%"
pushd "%SUNFORGE_WORK%"
forge.exe mark 115 | "%SUNFORGE_FFMPEG%" -v error -y -f rawvideo -pix_fmt rgb24 -s 1920x1080 -framerate 60 -i - -frames:v 1 "%DEST%\SunForge-Key.png"
if errorlevel 1 (popd & goto fail)
"%SUNFORGE_FFMPEG%" -hide_banner -v error -y -i "mark.mp4" -vf "fps=24,scale=864:486:flags=lanczos" -c:v libwebp_anim -quality 79 -compression_level 4 -loop 0 -an "%DEST%\SunForge-Logo.webp"
if errorlevel 1 (popd & goto fail)
popd
popd
exit /b 0
:fail
popd
exit /b 1
