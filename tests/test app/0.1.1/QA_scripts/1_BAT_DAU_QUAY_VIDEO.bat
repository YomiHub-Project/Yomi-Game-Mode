@echo off
rem Bat dau quay video toan man hinh (ffmpeg gdigrab) - Yomi QA
set OUT=%~dp0..\Output\QA\video
if not exist "%OUT%" mkdir "%OUT%"
start "YomiQA-REC" /min "%~dp0..\tools\ffmpeg.exe" -y -f gdigrab -framerate 12 -draw_mouse 1 -i desktop -t 5400 -c:v libx264 -preset veryfast -crf 30 -pix_fmt yuv420p "%OUT%\yomi_qa_011_%RANDOM%.mkv"
