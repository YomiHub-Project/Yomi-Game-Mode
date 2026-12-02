@echo off
rem QA 0.0.9: thay exe trong Output\QA\portable-009-x64 bang ban moi nhat trong Portable zip (giu Data) roi chay lai
set O=%~dp0..\Output
set P=%O%\QA\portable-009-x64
taskkill /IM YomiGameModLauncher.exe /F >nul 2>&1
timeout /t 2 >nul
if exist "%O%\QA\_unzip009b" rd /s /q "%O%\QA\_unzip009b"
powershell -NoProfile -Command "Expand-Archive -Force -LiteralPath (Join-Path '%O%' 'YomiGameModLauncher-0.0.9-Portable-x64.zip') -DestinationPath '%O%\QA\_unzip009b'"
for /d %%D in ("%O%\QA\_unzip009b\*") do copy /y "%%D\YomiGameModLauncher.exe" "%P%\YomiGameModLauncher.exe" >nul
rd /s /q "%O%\QA\_unzip009b"
start "" "%P%\YomiGameModLauncher.exe"
