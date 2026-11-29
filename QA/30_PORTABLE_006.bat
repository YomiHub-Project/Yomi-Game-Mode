@echo off
rem QA 0.0.6: giai nen Portable x64 0.0.6 vao Output\QA\portable-006-x64 (GIU Data neu da co), roi chay
set O=%~dp0..\Output
set P=%O%\QA\portable-006-x64
taskkill /IM YomiGameModLauncher.exe /F >nul 2>&1
timeout /t 1 >nul
if exist "%O%\QA\_unzip006" rd /s /q "%O%\QA\_unzip006"
powershell -NoProfile -Command "Expand-Archive -Force -LiteralPath (Join-Path '%O%' 'YomiGameModLauncher-0.0.6-Portable-x64.zip') -DestinationPath '%O%\QA\_unzip006'"
if not exist "%P%" mkdir "%P%"
for /d %%D in ("%O%\QA\_unzip006\*") do xcopy /e /y /q "%%D\*" "%P%\" >nul
if not exist "%P%\portable.txt" echo portable> "%P%\portable.txt"
dir /b "%P%"
start "" "%P%\YomiGameModLauncher.exe"
