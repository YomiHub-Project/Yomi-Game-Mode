@echo off
rem Dung quay video
taskkill /IM ffmpeg.exe >nul 2>&1
timeout /t 3 >nul
tasklist | find /I "ffmpeg.exe" >nul && taskkill /F /IM ffmpeg.exe
