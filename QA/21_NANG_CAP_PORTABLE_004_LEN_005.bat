@echo off
rem QA 0.0.5: nang cap tai cho ban portable 0.0.4 cu (Output\QA\portable-x64, co Data + 11 extension da cai) bang exe 0.0.5 -> kiem tra extension cu duoc giu
set O=%~dp0..\Output
set P=%O%\QA\portable-x64
taskkill /IM YomiGameModLauncher.exe /F >nul 2>&1
if not exist "%O%\QA\_unzip005b" powershell -NoProfile -Command "Expand-Archive -Force -LiteralPath '%O%\YomiGameModLauncher-0.0.5-Portable-x64.zip' -DestinationPath '%O%\QA\_unzip005b'"
xcopy /e /y /q "%O%\QA\_unzip005b\YomiGameModLauncher-0.0.5-x64\*" "%P%\" >nul
dir /b "%P%\Data\Extensions"
start "" "%P%\YomiGameModLauncher.exe"
