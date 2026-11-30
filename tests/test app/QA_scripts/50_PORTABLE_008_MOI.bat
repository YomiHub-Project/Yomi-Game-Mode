@echo off
rem QA 0.0.8: giai nen Portable x64 0.0.8 vao Output\QA\portable-008-x64 (thu muc MOI, xoa Data cu) roi chay
set O=%~dp0..\Output
set P=%O%\QA\portable-008-x64
taskkill /IM YomiGameModLauncher.exe /F >nul 2>&1
timeout /t 1 >nul
if exist "%O%\QA\_unzip008" rd /s /q "%O%\QA\_unzip008"
if exist "%P%" rd /s /q "%P%"
powershell -NoProfile -Command "Expand-Archive -Force -LiteralPath (Join-Path '%O%' 'YomiGameModLauncher-0.0.8-Portable-x64.zip') -DestinationPath '%O%\QA\_unzip008'"
mkdir "%P%"
for /d %%D in ("%O%\QA\_unzip008\*") do xcopy /e /y /q "%%D\*" "%P%\" >nul
dir /b /s "%P%" > "%O%\QA\portable_008_files.txt"
start "" "%P%\YomiGameModLauncher.exe"
