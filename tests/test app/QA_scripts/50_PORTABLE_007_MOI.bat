@echo off
rem QA 0.0.7: giai nen Portable x64 0.0.7 vao Output\QA\portable-007-x64 (thu muc MOI, xoa Data cu) roi chay
set O=%~dp0..\Output
set P=%O%\QA\portable-007-x64
taskkill /IM YomiGameModLauncher.exe /F >nul 2>&1
timeout /t 1 >nul
if exist "%O%\QA\_unzip007" rd /s /q "%O%\QA\_unzip007"
if exist "%P%" rd /s /q "%P%"
powershell -NoProfile -Command "Expand-Archive -Force -LiteralPath (Join-Path '%O%' 'YomiGameModLauncher-0.0.7-Portable-x64.zip') -DestinationPath '%O%\QA\_unzip007'"
mkdir "%P%"
for /d %%D in ("%O%\QA\_unzip007\*") do xcopy /e /y /q "%%D\*" "%P%\" >nul
dir /b /s "%P%" > "%O%\QA\portable_007_files.txt"
start "" "%P%\YomiGameModLauncher.exe"
