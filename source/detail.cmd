@echo off
setlocal
rem Native-pixel detail of the whale during the pullback, with film sound.
cd /d "%~dp0.."
ffmpeg -v error -xerror -y -ss 17 -i Beiming-VII-4K.mp4 -t 7 -vf "crop=1408:792:80:600" -c:v libx264 -preset medium -crf 13 -pix_fmt yuv420p -c:a aac -b:a 256k -movflags +faststart work\Whale-Detail.mp4
if errorlevel 1 exit /b 1
